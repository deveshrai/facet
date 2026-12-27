// SPDX-License-Identifier: GPL-3.0-or-later
#include "file.h"
#include "highlighter.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

File::File(const QString &path, QObject *parent)
    : QObject(parent), m_path(path), m_highlighter(new Highlighter(&m_text))
{
    m_text.setDocumentMargin(0); // like the documents Qt Quick makes itself
    m_pause.setSingleShot(true);
    m_pause.setInterval(80);
    connect(&m_pause, &QTimer::timeout, this, &File::changed);
    connect(&m_text, &QTextDocument::contentsChange, this, [this](int, int removed, int added) {
        if (!m_loading && (removed || added)) // colors change nothing
            m_pause.start();
    });
    connect(&m_text, &QTextDocument::modificationChanged, this, &File::modifiedChanged);
}

QString File::name() const { return QFileInfo(m_path).fileName(); }

bool File::load()
{
    QFile f(m_path);
    if (!f.open(QIODevice::ReadOnly)) {
        m_error = f.errorString();
        return false;
    }
    m_loading = true;
    m_text.setPlainText(QString::fromUtf8(f.readAll()));
    m_text.setModified(false);
    m_loading = false;
    return true;
}

bool File::save()
{
    QSaveFile f(m_path);
    const QByteArray t = plain().toUtf8();
    if (!f.open(QIODevice::WriteOnly) || f.write(t) != t.size() || !f.commit()) {
        m_error = f.errorString();
        return false;
    }
    m_text.setModified(false);
    return true;
}

void File::setWrongLine(int line) { m_highlighter->setWrongLine(line); }
