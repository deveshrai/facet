// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QTextDocument>
#include <QTimer>
#include <qqmlregistration.h>

class Highlighter;

// One open file: its text with its own undo history, and where the cursor was.
class File : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Workspace opens them")
    Q_PROPERTY(QString path READ path CONSTANT)
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(bool modified READ modified NOTIFY modifiedChanged)
public:
    explicit File(const QString &path, QObject *parent = nullptr);

    bool load();
    // Not over what another program has saved since, unless asked a second time.
    bool save();
    void lookAtDisk(); // something happened to the file
    QString error() const { return m_error; }

    QString path() const { return m_path; }
    QString name() const;
    bool modified() const { return m_text.isModified(); }
    QString plain() const;
    QTextDocument *text() { return &m_text; }
    void setWrongLine(int line);

    int cursor = 0;

signals:
    void modifiedChanged();
    void changed(); // a moment after the typing pauses

private:
    const QString m_path;
    QString m_error;
    static bool read(const QString &path, QByteArray *bytes, QString *error);
    QByteArray bytes() const;

    QByteArray m_disk; // what the file held when it was last read or written
    bool m_windows = false, m_mark = false; // how it ends lines, and begins
    bool m_warned = false;
    QTextDocument m_text;
    Highlighter *m_highlighter;
    QTimer m_pause;
    bool m_loading = false;
};
