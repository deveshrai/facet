#include "NAME.h"

NAME::NAME(QObject *parent) : QObject(parent)
{
    m_timer.setInterval(1000);
    connect(&m_timer, &QTimer::timeout, this, &NAME::step);
}

// Counts down. In your app, this could ask a server or read a file instead.
void NAME::start(int seconds)
{
    m_left = seconds;
    m_timer.start();
    emit busyChanged();
    setStatus(QString("%1 s to go").arg(m_left));
}

int NAME::sum(int a, int b) const
{
    return a + b;
}

void NAME::step()
{
    if (--m_left > 0) {
        setStatus(QString("%1 s to go").arg(m_left));
        return;
    }
    m_timer.stop();
    emit busyChanged();
    setStatus("Done");
    emit finished("It worked");
}

void NAME::setStatus(const QString &status)
{
    if (m_status == status)
        return;
    m_status = status;
    emit statusChanged();
}
