// SPDX-License-Identifier: GPL-3.0-or-later
// Not a test to pass, a search for trouble: makes many random edits to a copy of a folder's QML
// files, as someone typing would, and compares what hot reload made of them with a fresh start.
//
//   soak <folder> [edits] [seed]
#include "session.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QImage>
#include <QProcess>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTextStream>

using namespace Qt::StringLiterals;

static QTextStream out(stdout);

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    const QStringList a = app.arguments();
    const int edits = a.value(2, "200"_L1).toInt();
    QRandomGenerator random(a.value(3, "1"_L1).toUInt());
    QTemporaryDir dir;
    QMap<QString, QString> good; // the last text of each file that worked
    const QDir from(a.value(1));
    for (const QFileInfo &f : from.entryInfoList({"*.qml"_L1, "*.js"_L1}, QDir::Files)) {
        QFile::copy(f.filePath(), dir.filePath(f.fileName()));
        QFile t(f.filePath());
        if (t.open(QIODevice::ReadOnly) && f.suffix() == "qml"_L1)
            good.insert(dir.filePath(f.fileName()), QString::fromUtf8(t.readAll()));
    }
    const QString main = dir.filePath("Main.qml"_L1);
    Session s(qEnvironmentVariable("FACET_VIEWER", QStringLiteral(FACET_PROGRAM)));
    s.testing = true;
    int crashes = 0, again = 0, held = 0, wrong = 0, stuck = 0, slowest = 0, lastRun = 0;
    QObject::connect(&s, &Session::crashedAndBack, [&] { ++again; });
    const auto ask = [&](const QString &e) {
        QSignalSpy spy(&s, &Session::answered);
        s.ask(e);
        return spy.wait(4000) ? spy.first().first().toJsonValue() : QJsonValue();
    };
    QTemporaryDir pictures; // not in the app's folder: the preview can't write there
    const auto picture = [&](const QString &name) {
        const QString p = pictures.filePath(name);
        QFile::remove(p);
        QSignalSpy spy(&s, &Session::answered);
        s.picture(p);
        while ((spy.isEmpty() || !spy.takeFirst().first().toJsonValue().isBool()) && spy.wait(8000)) {} // answers to other questions may come first
        return QImage(p).convertToFormat(QImage::Format_RGB32);
    };
    const auto start = [&] {
        s.show(main, {}, true);
        return QTest::qWaitFor([&] { return s.state() == Session::Running; }, 15000);
    };
    const auto settle = [&] { // two answers with nothing new in between
        for (int n = 0; n < 2 && s.state() == Session::Running; ++n) {
            QTest::qWait(25);
            ask("1"_L1);
        }
    };
    s.setLook({500, 800}, Session::Dark);
    start();
    if (!s.problem().isEmpty())
        out << "it doesn't start: " << s.problem() << Qt::endl;
    static const QRegularExpression number(R"((?<=[:\s(*/+-])\d+(\.\d+)?(?=[\s;,)*/+}-]|$))"_L1), color(R"("#[0-9a-fA-F]{6}")"_L1),
        text(R"(text: "[^"\n]*")"_L1), line(R"(^ {8,}[a-z][\w.]*: [^{}\n]*\n)"_L1, QRegularExpression::MultilineOption),
        item(R"(^( {4,})(Rectangle|Text|Item|Label|Row|Column) \{)"_L1, QRegularExpression::MultilineOption);
    for (int i = 1; i <= edits; ++i) {
        const QString file = good.keys().at(random.bounded(good.size()));
        QString t = good.value(file);
        const QRegularExpression *kinds[] = {&number, &color, &text, &line, &item, &number, &color, &item};
        const int kind = random.bounded(8);
        QList<QRegularExpressionMatch> all;
        for (auto it = kinds[kind]->globalMatch(t); it.hasNext();)
            all << it.next();
        if (all.isEmpty())
            continue;
        const auto m = all.at(random.bounded(all.size()));
        QString by;
        const char *what = "";
        switch (kind) {
        case 0: case 5: by = QString::number(random.bounded(60)); what = "number"; break;
        case 1: case 6: by = u"\"#%1\""_s.arg(random.bounded(0x1000000), 6, 16, QChar('0')); what = "color"; break;
        case 2: by = u"text: \"T%1\""_s.arg(i); what = "text"; break;
        case 3: by.clear(); what = "line taken out"; break;
        case 7: by = m.captured(1) + u"component New%1: Rectangle { width: 8; height: 8; color: \"blue\" }\n"_s.arg(i) + m.captured(1) + u"New%1 {}\n"_s.arg(i) + m.captured(); what = "new component"; break;
        case 4: by = m.captured(1) + u"Rectangle { width: 7; height: 7; color: \"red\" }\n"_s + m.captured(); what = "new item"; break;
        }
        t.replace(m.capturedStart(), m.capturedLength(), by);
        const QString where = QFileInfo(file).fileName() + ':' + QString::number(t.left(m.capturedStart()).count('\n') + 1);
        QElapsedTimer time;
        time.start();
        s.setText(file, t);
        if (random.bounded(4) == 0) { // the next comes before this one is done
            s.setText(file, QString(t).replace("import QtQuick\n"_L1, "import QtQuick\n// more\n"_L1));
            QTest::qWait(random.bounded(12));
            s.setText(file, t);
        }
        settle();
        slowest = qMax(slowest, int(time.elapsed()));
        if (static int seen = 0; again != seen) {
            seen = again;
            ++crashes;
            out << i << ": crash after " << what << " in " << where << " (" << i - lastRun << " edits after a start)" << Qt::endl;
            start();
            lastRun = i;
            settle();
            if (s.problem().isEmpty()) {
                good[file] = t;
            } else {
                s.setText(file, good.value(file));
                start();
            }
            continue;
        }
        if (!s.problem().isEmpty()) {
            const QString problem = s.problem();
            s.setText(file, good.value(file));
            settle();
            if (!s.problem().isEmpty()) {
                ++stuck;
                out << i << ": doesn't recover from " << what << " in " << where << ": " << problem << " -> " << s.problem() << Qt::endl;
                start();
                lastRun = i;
                continue;
            }
            // Was it right to complain? A fresh start knows.
            if (random.bounded(5) == 0) {
                s.setText(file, t);
                start();
                settle();
                if (s.problem().isEmpty()) {
                    ++stuck;
                    out << i << ": refused, though a fresh start takes it: " << what << " in " << where << ": " << problem << Qt::endl;
                }
                s.setText(file, good.value(file));
                start();
                lastRun = i;
            }
            ++held;
            continue;
        }
        good[file] = t;
        if (i % 10 == 0) {
            QTest::qWait(500);
            const QImage hot = picture("hot.png"_L1);
            start();
            lastRun = i;
            QTest::qWait(500);
            const QImage fresh = picture("fresh.png"_L1);
            const auto apart = [](const QImage &p, const QImage &q) {
                int differ = 0;
                for (int y = 0; p.size() == q.size() && y < p.height(); y += 2)
                    for (int x = 0; x < p.width(); x += 2) {
                        const QColor c = p.pixelColor(x, y), d = q.pixelColor(x, y);
                        differ += qAbs(c.red() - d.red()) + qAbs(c.green() - d.green()) + qAbs(c.blue() - d.blue()) > 40;
                    }
                return p.size() == q.size() ? 400.0 * differ / qMax(1, p.width() * p.height()) : 100;
            };
            double share = apart(hot, fresh);
            if (share > 0.3) { // does it always look the same when it's fresh?
                for (int n = 0; n < 3 && share > 0.3; ++n) {
                    start();
                    QTest::qWait(400 + 300 * n);
                    const QImage other = picture("fresh.png"_L1);
                    share = qMin(share, qMin(apart(hot, other), apart(fresh, other) > 0.3 ? 0.0 : share));
                }
            }
            if (share > 0.3) {
                ++wrong;
                out << i << ": differs from a fresh start in " << share << "% (last: " << what << ' ' << where << ')';
                if (hot.size() != fresh.size())
                    out << " size " << hot.width() << 'x' << hot.height() << " and " << fresh.width() << 'x' << fresh.height();
                out << Qt::endl;
                if (const QString to = qEnvironmentVariable("FACET_PICTURES"); !to.isEmpty()) {
                    hot.save(to + u"/soak-%1-hot.png"_s.arg(i));
                    fresh.save(to + u"/soak-%1-fresh.png"_s.arg(i));
                }
            }
        }
    }
    out << from.dirName() << ": " << edits << " edits, " << crashes << " crashes, " << again << " came back, " << held
        << " not valid, " << wrong << " of " << edits / 10 << " comparisons differ, " << stuck << " stuck, slowest answer " << slowest << " ms" << Qt::endl;
    return crashes || wrong || stuck;
}
