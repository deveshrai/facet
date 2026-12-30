// SPDX-License-Identifier: GPL-3.0-or-later
#include "starter.h"

#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniObject>
#include <QTimer>
#else
#include <QProcess>
#endif

Starter::Starter(const QString &program, QObject *parent) : QObject(parent), m_program(program) {}

Starter::~Starter() { stop(); }

#ifdef Q_OS_ANDROID

void Starter::start(const QStringList &arguments)
{
    QJniObject::callStaticMethod<void>("io/github/deveshrai/facet/ViewerActivity", "start",
                                       "(Landroid/content/Context;Ljava/lang/String;)V",
                                       QNativeInterface::QAndroidApplication::context().object(),
                                       QJniObject::fromString(arguments.join('\t')).object<jstring>());
}

void Starter::stop() // Session has asked it to quit. This is for one that hangs
{
    QJniObject::callStaticMethod<void>("io/github/deveshrai/facet/ViewerActivity", "endSoon", "(Landroid/content/Context;)V",
                                       QNativeInterface::QAndroidApplication::context().object());
}

void Starter::bringToFront()
{
    QJniObject::callStaticMethod<void>("io/github/deveshrai/facet/ViewerActivity", "bringToFront", "(Landroid/content/Context;)V",
                                       QNativeInterface::QAndroidApplication::context().object());
}

void Starter::lookWhy(int pid)
{
    // Android writes the reason down a moment later
    for (int after : {300, 1000, 2500})
        QTimer::singleShot(after, this, [this, pid] {
            if (m_told == pid || !QJniObject::callStaticMethod<jboolean>("io/github/deveshrai/facet/ViewerActivity", "crashed", "(Landroid/content/Context;I)Z",
                                                                         QNativeInterface::QAndroidApplication::context().object(), jint(pid)))
                return;
            m_told = pid;
            emit ended(true);
        });
}

#else

void Starter::lookWhy(int) {}
void Starter::bringToFront() {} // the viewer can do that itself

void Starter::start(const QStringList &arguments)
{
    stop();
    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::ForwardedChannels);
    connect(m_process, &QProcess::finished, this,
            [this](int, QProcess::ExitStatus status) { emit ended(status == QProcess::CrashExit); });
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            emit ended(true);
    });
    m_process->start(m_program, arguments);
}

void Starter::stop()
{
    if (!m_process)
        return;
    m_process->disconnect(this);
    if (m_process->state() != QProcess::NotRunning) {
        m_process->terminate();
        if (!m_process->waitForFinished(500)) { // it may hang: that's why it has its own process
            m_process->kill();
            m_process->waitForFinished(500);
        }
    }
    m_process->deleteLater();
    m_process = nullptr;
}

#endif
