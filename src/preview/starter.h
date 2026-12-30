// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QStringList>

class QProcess;

// Starts the viewer as a process of its own: the same program with other arguments. On Android,
// where a program can't be started like that, it's an activity that has its own process.
class Starter : public QObject
{
    Q_OBJECT
public:
    explicit Starter(const QString &program, QObject *parent = nullptr);
    ~Starter() override;

    void start(const QStringList &arguments);
    void stop();
    void bringToFront();
    // The preview is gone without a word. On Android nobody else says why: ended() follows if it crashed.
    void lookWhy(int pid);

signals:
    void ended(bool crashed); // by itself, not through stop(). Android doesn't tell

private:
    [[maybe_unused]] int m_told = 0; // about this one
    const QString m_program;
    QProcess *m_process = nullptr;
};
