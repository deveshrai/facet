// SPDX-License-Identifier: GPL-3.0-or-later
#include "file.h"
#include "cpp.h"
#include "drafts.h"
#include "highlighter.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStringDecoder>
#include <QTextCursor>

File::File(const QString &path, QObject *parent)
    : QObject(parent), m_path(path), m_highlighter(new Highlighter(&m_text, isCpp(path)))
{
    m_text.setDocumentMargin(0); // like the documents Qt Quick makes itself
    m_pause.setSingleShot(true);
    m_pause.setInterval(80);
    connect(&m_pause, &QTimer::timeout, this, &File::changed);
    connect(&m_text, &QTextDocument::contentsChange, this, [this](int, int removed, int added) {
        if (!m_loading && (removed || added)) { // colors change nothing
            m_pause.start();
            emit edited();
        }
    });
    connect(&m_text, &QTextDocument::modificationChanged, this, &File::modifiedChanged);
    connect(&m_text, &QTextDocument::undoAvailable, this, &File::undoChanged);
    connect(&m_text, &QTextDocument::redoAvailable, this, &File::undoChanged);
}

bool File::isCode() const { return isCpp(m_path); }

QString File::name() const { return QFileInfo(m_path).fileName(); }

bool File::read(const QString &path, QByteArray *bytes, QString *error)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        *error = f.errorString();
        return false;
    }
    *bytes = f.readAll();
    return true;
}

// Not toPlainText(): that turns hard spaces into plain ones, and U+2028 into new lines.
QString File::plain() const
{
    QString t = m_text.toRawText();
    t.replace(QChar::ParagraphSeparator, '\n');
    return t;
}

QByteArray File::bytes() const
{
    QString t = plain();
    if (m_windows)
        t.replace('\n', "\r\n");
    return (m_mark ? "\xef\xbb\xbf" : "") + t.toUtf8();
}

bool File::load()
{
    QByteArray b;
    if (!read(m_path, &b, &m_error))
        return false;
    QStringDecoder utf8(QStringDecoder::Utf8, QStringDecoder::Flag::ConvertInitialBom);
    QString t = utf8.decode(b);
    if (utf8.hasError() || t.contains(QChar::Null) || t.contains(QChar::ParagraphSeparator)) {
        m_error = tr("it isn't UTF-8 text");
        return false;
    }
    m_mark = t.startsWith(QChar::ByteOrderMark);
    if (m_mark)
        t.remove(0, 1);
    m_windows = t.contains("\r\n");
    m_disk = b;
    m_warned = false;
    m_loading = true;
    m_text.setPlainText(t);
    m_text.setModified(false);
    m_loading = false;
    return true;
}

bool File::saveCopy(const QString &path) const
{
    QSaveFile f(path);
    const QByteArray b = bytes();
    if (f.open(QIODevice::WriteOnly) && f.write(b) == b.size() && f.commit())
        return true;
    m_error = f.errorString();
    return false;
}

void File::setPath(const QString &path)
{
    m_path = path;
    emit pathChanged();
}

void File::saved()
{
    m_disk = bytes();
    m_warned = false;
    m_text.setModified(false);
}

bool File::save()
{
    QByteArray now;
    QString ignored;
    if (!m_warned && read(m_path, &now, &ignored) && now != m_disk) {
        m_warned = true;
        m_error = tr("another program has changed it. Save again to replace that");
        return false;
    }
    if (!saveCopy(m_path))
        return false;
    saved();
    return true;
}

static QByteArray hash(const QByteArray &b) { return QCryptographicHash::hash(b, QCryptographicHash::Sha256).toHex(); }

Draft File::draft() const { return {m_path, plain(), hash(m_disk), cursor, m_windows, m_mark}; }

bool File::restore(const Draft &d)
{
    if (load()) {
        if (plain() == d.text)
            return false;
        if (hash(m_disk) != d.base)
            m_disk.clear(); // another program has changed it since. save() finds that out, and says so
    } else {
        m_windows = d.windows;
        m_mark = d.mark;
    }
    // As one step, so that Undo leads back to what the file holds, and only where it differs, so that
    // it doesn't lead to the end of the text.
    const QString now = plain();
    const qsizetype most = qMin(now.size(), d.text.size());
    qsizetype same = 0, end = 0;
    while (same < most && now[same] == d.text[same])
        ++same;
    while (end < most - same && now[now.size() - 1 - end] == d.text[d.text.size() - 1 - end])
        ++end;
    QTextCursor c(&m_text);
    c.setPosition(int(same));
    c.setPosition(int(now.size() - end), QTextCursor::KeepAnchor);
    c.insertText(d.text.sliced(same, d.text.size() - end - same));
    m_text.setModified(true);
    cursor = qBound(0, d.cursor, int(d.text.size()));
    return true;
}

void File::lookAtDisk()
{
    QByteArray now;
    QString ignored;
    if (!read(m_path, &now, &ignored)) {
        m_text.setModified(true); // deleted: it's only here now
    } else if (now != m_disk && !modified() && load()) {
        emit changed();
    }
}

void File::setWrongLine(int line) { m_highlighter->setWrongLine(line); }
