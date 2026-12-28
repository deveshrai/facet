// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.h"
#include "previewlink.h"
#include "starter.h"

#include <private/qqmljsengine_p.h>
#include <private/qqmljslexer_p.h>
#include <private/qqmljsparser_p.h>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

using namespace Qt::StringLiterals;

// Half-typed text never reaches the preview: that goes on with the last text that could be read.
static QString syntaxError(const QString &path, const QString &text)
{
    if (!path.endsWith(".qml"_L1))
        return {};
    QQmlJS::Engine engine;
    QQmlJS::Lexer lexer(&engine);
    lexer.setCode(text, 1, true);
    QQmlJS::Parser parser(&engine);
    if (parser.parse())
        return {};
    return u"%1:%2: %3"_s.arg(QUrl::fromLocalFile(path).toString())
        .arg(parser.errorLineNumber()).arg(parser.errorMessage());
}

Session::Session(const QString &program, QObject *parent)
    : QObject(parent), m_starter(std::make_unique<Starter>(program))
{
    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    connect(&m_server, &QLocalServer::newConnection, this, [this] {
        QLocalSocket *s = m_server.nextPendingConnection();
        connect(s, &QLocalSocket::disconnected, s, &QObject::deleteLater);
        connect(s, &QLocalSocket::readyRead, this, [this, s] {
            while (s->canReadLine()) {
                const QJsonObject o = QJsonDocument::fromJson(s->readLine()).object();
                if (o["run"_L1].toInt() != m_run)
                    continue; // one that's on its way out
                m_viewer = s;
                fromViewer(o);
            }
        });
        connect(s, &QLocalSocket::disconnected, this, [this, s] {
            if (s == m_viewer && m_state == Running)
                setState(Stopped); // closed by hand, or it crashed
        });
    });
    connect(m_starter.get(), &Starter::ended, this, [this](bool crashed) {
        if (m_state == Stopped && !crashed)
            return;
        setState(Stopped);
        if (!crashed)
            return; // it was closed
        if (m_since.elapsed() > 10000)
            m_crashes = 0; // it had been well
        if (++m_crashes < 3) {
            if (m_crashes == 2)
                m_kept = {}; // perhaps that's what it can't take
            m_lastWords = true;
            m_restart.start(); // where it was, and hopefully for longer
            emit crashedAndBack();
        } else {
            m_fromViewer = tr("The preview crashes. It starts again with the next change.");
            check();
        }
    });
    m_answer.setSingleShot(true);
    m_answer.setInterval(3000);
    connect(&m_answer, &QTimer::timeout, this, &Session::restart);
    m_restart.setSingleShot(true);
    m_restart.setInterval(0);
    connect(&m_restart, &QTimer::timeout, this, &Session::restart);
}

Session::~Session() { stop(); }

void Session::setState(State s)
{
    if (m_state == s)
        return;
    m_state = s;
    m_hidden = false;
    emit stateChanged();
}

void Session::setProblem(const QString &message)
{
    static const QRegularExpression place(R"(^((?:qrc|file):[^\n]*?):(\d+)(?::\d+)?:\s*)"_L1);
    // "Main.qml: Type Part unavailable", then "Part.qml: ...", which is the reason: the last one.
    QString said = message;
    for (const QString &line : message.split('\n', Qt::SkipEmptyParts))
        if (place.match(line).hasMatch())
            said = line;
    const auto m = place.match(said);
    const QString text = m.hasMatch() ? said.mid(m.capturedEnd()).section('\n', 0, 0) : said.section('\n', 0, 0);
    const int line = m.hasMatch() ? m.captured(2).toInt() : 0;
    const QString where = m.hasMatch() ? QUrl(m.captured(1)).toLocalFile() : QString();
    if (text == m_problem && line == m_line && where == m_where)
        return;
    m_problem = text;
    m_line = line;
    m_where = where;
    emit problemChanged();
}

void Session::show(const QString &file, const QRect &geometry, bool again)
{
    m_file = file;
    m_geometry = geometry;
    m_kept = {};
    m_crashes = 0;
    m_lastWords = false;
    emit silent();
    if (m_state != Running || !m_viewer || !m_link || !m_link->isConnected() || again) {
        restart();
        return;
    }
    // The viewer that runs can show this one, too. If it hangs, a new one.
    m_loaded = false;
    m_fromViewer.clear();
    setState(Starting);
    check();
    refresh(false);
    m_link->send(m_base + 's', QByteArray::number(++m_stamp));
    tell({{"do"_L1, "open"_L1}, {"file"_L1, QString::fromLatin1(QUrl::fromLocalFile(m_file).toEncoded())},
          {"stamp"_L1, QString(m_base + 's')}, {"number"_L1, m_stamp}});
    m_answer.start();
}

// Files the preview has read, which are different by now: another program has changed them.
void Session::refresh(bool apply)
{
    if (!m_link || !m_link->isConnected())
        return;
    bool any = false;
    for (auto it = m_served.begin(); it != m_served.end(); ++it) {
        QByteArray now;
        if (m_texts.contains(it.key()) || !contents(it.key(), &now) || now == *it)
            continue;
        *it = now;
        m_link->send(it.key(), now);
        any = true;
    }
    if (any && apply)
        sendChange();
    else if (!apply)
        sendFolders();
}

void Session::restart()
{
    stop();
    ++m_run;
    m_fromViewer.clear();
    check();
    m_loaded = false;
    // Local sockets have short names at most, so they go to the folder for temporary files.
    m_base = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + u"/facet-%1-%2"_s.arg(QCoreApplication::applicationPid()).arg(m_run);
    m_server.close();
    if (!m_server.listen(m_base + "c"_L1)) {
        setProblem(tr("The preview can't start: %1").arg(m_server.errorString()));
        return;
    }
    m_link = std::make_unique<PreviewLink>(m_base + "p"_L1, [this](const QString &p, QByteArray *c) {
                                               const bool there = contents(p, c);
                                               if (there && p != m_base + 's')
                                                   m_served.insert(p, *c);
                                               return there;
                                           },
                                           [this](const QString &p) { return m_folders.insert(p, entries(p)).value(); });
    connect(m_link.get(), &PreviewLink::connected, this, [this] {
        for (auto it = m_texts.cbegin(); it != m_texts.cend(); ++it)
            m_link->send(it.key(), it.value());
    });
    connect(m_link.get(), &PreviewLink::problem, this, [this](const QString &p) {
        m_fromViewer = p;
        check();
    });
    connect(m_link.get(), &PreviewLink::cannotApply, this, [this](const QString &reason) {
        qInfo().noquote() << "Facet: not in place:" << reason;
        m_kept = {};
        m_restart.start();
    });
    setState(Starting);
    QStringList a{"--viewer"_L1, QString::fromLatin1(QUrl::fromLocalFile(m_file).toEncoded()), "--control"_L1, m_server.fullServerName(), "--run"_L1, QString::number(m_run)};
    if (m_geometry.isValid())
        a << "--geometry"_L1 << u"%1,%2,%3,%4"_s.arg(m_geometry.x()).arg(m_geometry.y()).arg(m_geometry.width()).arg(m_geometry.height());
    if (testing)
        a << "--testing"_L1;
    a << m_link->argument();
    m_since.start();
    m_starter->start(a);
}

void Session::stop()
{
    m_answer.stop();
    m_served.clear();
    m_folders.clear();
    if (m_state == Stopped && !m_link)
        return;
    tell({{"do"_L1, "quit"_L1}});
    m_viewer = nullptr;
    m_starter->stop();
    m_link.reset();
    setState(Stopped);
}

// The first thing wrong: something that can't be read, or else what the viewer said.
void Session::check() { setProblem(m_unreadable.isEmpty() ? m_fromViewer : *m_unreadable.cbegin()); }

void Session::setText(const QString &file, const QString &text)
{
    const QString error = syntaxError(file, text);
    if (!error.isEmpty()) {
        m_unreadable.insert(file, error);
        check();
        return;
    }
    m_unreadable.remove(file);
    const QByteArray t = text.toUtf8();
    if (m_texts.contains(file) && m_texts.value(file) == t) {
        check(); // typed and taken back
        return;
    }
    const bool first = !m_texts.contains(file);
    m_texts.insert(file, t);
    if (first) { // opened: the preview has the same from the disk
        QFile f(file);
        if (f.open(QIODevice::ReadOnly) && f.readAll() == t) {
            check();
            return;
        }
    }
    m_fromViewer.clear();
    check();
    if (m_crashes >= 3) {
        m_crashes = 0;
        m_restart.start();
    }
    if (m_state == Stopped || !m_link || !m_link->isConnected())
        return; // it gets everything when it connects
    m_link->send(file, t);
    sendChange();
}

// The preview remembers what was in a folder. A component made since then would be unknown to it.
void Session::sendFolders()
{
    for (auto it = m_folders.begin(); it != m_folders.end(); ++it) {
        const QStringList now = entries(it.key());
        if (now == *it)
            continue;
        *it = now;
        m_link->sendFolder(it.key(), now);
        // Whether a singleton is declared can change with any file.
        if (const QString q = it.key() + "/qmldir"_L1; m_served.contains(q) || now.contains("qmldir"_L1)) {
            QByteArray c;
            if (contents(q, &c))
                m_link->send(q, c);
        }
    }
}

void Session::sendChange()
{
    sendFolders();
    m_link->send(m_base + 's', QByteArray::number(++m_stamp));
    tell({{"do"_L1, "change"_L1}, {"stamp"_L1, QString(m_base + 's')}, {"number"_L1, m_stamp}});
}

void Session::forget(const QString &file)
{
    m_unreadable.remove(file);
    const QByteArray was = m_texts.take(file);
    QFile f(file);
    if (f.open(QIODevice::ReadOnly)) {
        if (const QByteArray now = f.readAll(); now != was && m_link && m_link->isConnected()) {
            m_link->send(file, now); // changes that were thrown away
            sendChange();
        }
    }
    check();
}

void Session::moved(const QString &file)
{
    m_file = file;
    show(file, m_geometry, false);
}

void Session::setLook(const QSize &size, Scheme scheme)
{
    m_size = size;
    m_scheme = scheme;
    sendLook();
}

void Session::sendLook(bool withState)
{
    QJsonObject o{{"do"_L1, "look"_L1}, {"width"_L1, m_size.width()}, {"height"_L1, m_size.height()}, {"scheme"_L1, int(m_scheme)}};
    if (withState)
        o["state"_L1] = m_kept;
    tell(o);
}

void Session::ask(const QString &expression) { tell({{"do"_L1, "ask"_L1}, {"what"_L1, expression}}); }

void Session::picture(const QString &file) { tell({{"do"_L1, "picture"_L1}, {"file"_L1, file}}); }

void Session::closeWindow() { tell({{"do"_L1, "close"_L1}}); }

void Session::hideWindow() { tell({{"do"_L1, "hide"_L1}}); }

void Session::bringToFront()
{
    m_starter->bringToFront();
    tell({{"do"_L1, "front"_L1}});
}

void Session::crash() { tell({{"do"_L1, "crash"_L1}}); }

void Session::tell(const QJsonObject &o)
{
    if (!m_viewer)
        return;
    m_viewer->write(QJsonDocument(o).toJson(QJsonDocument::Compact) + '\n');
    m_viewer->flush();
}

void Session::fromViewer(const QJsonObject &o)
{
    if (m_state == Stopped)
        return; // last words
    const QString what = o["is"_L1].toString();
    if (what == "loaded"_L1 || what == "failed"_L1)
        m_answer.stop();
    if (what == "here"_L1) {
        sendLook(true); // before it shows anything
    } else if (what == "loaded"_L1) {
        m_loaded = true;
        if (!std::exchange(m_lastWords, false))
            emit silent();
        setState(Running);
        m_fromViewer.clear();
        check();
    } else if (what == "failed"_L1) {
        m_loaded = false;
        setState(Running);
        m_fromViewer = o["why"_L1].toString();
        check();
    } else if (what == "refused"_L1) { // what was there goes on
        m_fromViewer = o["why"_L1].toString();
        check();
    } else if (what == "hidden"_L1 || what == "shown"_L1) {
        m_hidden = what == "hidden"_L1;
        emit stateChanged();
    } else if (what == "stacked"_L1) {
        m_link->apply();
        emit silent();
    } else if (what == "said"_L1) {
        QList<Message> all;
        for (const QJsonValue &v : o["all"_L1].toArray())
            all << Message::fromJson(v.toObject());
        emit said(all);
    } else if (what == "state"_L1) {
        m_kept = o["values"_L1].toObject();
    } else if (what == "answer"_L1) {
        emit answered(o["value"_L1]);
    }
}

bool Session::contents(const QString &path, QByteArray *out) const
{
    if (path == m_base + 's') {
        *out = QByteArray::number(m_stamp);
        return true;
    }
    if (const auto it = m_texts.constFind(path); it != m_texts.cend()) {
        *out = *it;
        return true;
    }
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
        *out = f.readAll();
        return true;
    }
    if (path.endsWith("/qmldir"_L1))
        *out = qmldir(path.chopped(7));
    return !out->isEmpty();
}

// CMake writes a qmldir into the build folder, which is what makes `pragma Singleton` work. Here
// the files are used as they are, without a build, so Facet makes up the lines that matter.
QByteArray Session::qmldir(const QString &folder) const
{
    static const QRegularExpression pragma(R"(^\s*pragma\s+Singleton\b)"_L1, QRegularExpression::MultilineOption);
    QByteArray lines;
    for (const QString &name : QDir(folder).entryList({"*.qml"_L1}, QDir::Files)) {
        QByteArray text;
        if (name.at(0).isUpper() && contents(folder + '/' + name, &text) && pragma.match(QString::fromUtf8(text)).hasMatch())
            lines += "singleton " + name.chopped(4).toUtf8() + ' ' + name.toUtf8() + '\n';
    }
    return lines;
}

QStringList Session::entries(const QString &folder) const
{
    QStringList names = QDir(folder).entryList();
    if (!names.contains("qmldir"_L1) && !qmldir(folder).isEmpty())
        names << "qmldir"_L1;
    return names;
}
