// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "completer.h"

#include <QObject>
#include <QProcessEnvironment>

class Native;
class QProcess;

// What could follow at a place in a C++ file. The compiler says that: it knows the classes of Qt and
// those of the folder, what is in them, and what a function takes. It needs a moment, so the answer
// comes later; until then, and where there's no compiler, there are the words of the file.
class Hints : public QObject
{
    Q_OBJECT
public:
    explicit Hints(Native *native, QObject *parent = nullptr);
    ~Hints() override;

    struct Result
    {
        int from = 0;
        QList<Offer> offers;
        bool sure = true;
        bool open = false; // it may show without a letter: after a dot, or in the brackets of a call
    };
    void warm(const QString &path, const QString &text); // someone is about to write there
    Result at(const QString &path, const QString &text, int position, bool asked);

    // Reads one line of clang's answer; false if there is nothing in it to offer
    static bool read(const QString &line, Offer *o);

signals:
    void ready(); // ask again

private:
    void ask(const QString &path, const QString &text, int position); // -1: only what's before it
    void complete();
    void ended();
    QProcess *start(const QStringList &arguments, const QProcessEnvironment &e, const QString &folder);
    static void drop(QProcess *&p);

    Native *const m_native;
    QByteArray m_key, m_wanted; // of the place that m_all is for, and of the one it's being asked for
    QList<Offer> m_all;
    QByteArray m_base; // of what was read before: the file's #include lines, already compiled
    QByteArray m_reading; // of the one that is being read right now
    QString m_compiler, m_folder;
    QStringList m_complete; // the arguments
    QProcessEnvironment m_environment;
    QProcess *m_first = nullptr, *m_second = nullptr;
};
