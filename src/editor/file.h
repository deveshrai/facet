// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QTextDocument>
#include <QTimer>
#include <qqmlregistration.h>

class Highlighter;
struct Draft;

// One open file: its text with its own undo history, and where the cursor was.
class File : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Workspace opens them")
    Q_PROPERTY(QString path READ path NOTIFY pathChanged)
    Q_PROPERTY(QString name READ name NOTIFY pathChanged)
    Q_PROPERTY(bool modified READ modified NOTIFY modifiedChanged)
    // TextArea has these too, but doesn't say when they change once it's given another document.
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY undoChanged)
public:
    explicit File(const QString &path, QObject *parent = nullptr);

    bool load();
    // Not over what another program has saved since, unless asked a second time.
    bool save();
    Draft draft() const;
    // The changes of last time, on top of what the file holds now, if there still is one. False if
    // it holds the same.
    bool restore(const Draft &d);
    void lookAtDisk(); // something happened to the file
    QString error() const { return m_error; }

    QString path() const { return m_path; }
    QString name() const;
    bool modified() const { return m_text.isModified(); }
    bool isCode() const; // C++, not QML
    bool canUndo() const { return m_text.isUndoAvailable(); }
    bool canRedo() const { return m_text.isRedoAvailable(); }
    QString plain() const;
    QByteArray bytes() const; // as it would be saved
    bool saveCopy(const QString &path) const; // over what is there
    void setPath(const QString &path);
    void saved(); // what's in the file now is what's here
    QTextDocument *text() { return &m_text; }
    const QTextDocument *text() const { return &m_text; }
    void setWrongLine(int line);
    Q_INVOKABLE int cursorAt() const { return cursor; }

    int cursor = 0;

signals:
    void pathChanged();
    void modifiedChanged();
    void undoChanged();
    void changed(); // a moment after the typing pauses
    void edited(); // at once

private:
    QString m_path;
    mutable QString m_error;
    static bool read(const QString &path, QByteArray *bytes, QString *error);

    QByteArray m_disk; // what the file held when it was last read or written
    bool m_windows = false, m_mark = false; // how it ends lines, and begins
    bool m_warned = false;
    QTextDocument m_text;
    Highlighter *m_highlighter;
    QTimer m_pause;
    bool m_loading = false;
};
