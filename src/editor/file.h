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
    bool save();
    QString error() const { return m_error; }

    QString path() const { return m_path; }
    QString name() const;
    bool modified() const { return m_text.isModified(); }
    QString plain() const { return m_text.toPlainText(); }
    QTextDocument *text() { return &m_text; }
    void setWrongLine(int line);

    int cursor = 0;

signals:
    void modifiedChanged();
    void changed(); // a moment after the typing pauses

private:
    const QString m_path;
    QString m_error;
    QTextDocument m_text;
    Highlighter *m_highlighter;
    QTimer m_pause;
    bool m_loading = false;
};
