#pragma once

#include <QObject>
#include <QTimer>
#include <qqmlregistration.h>

// One object that all pages share. In a page:
//     Text { text: NAME.status }
//     Button { text: "Start"; onClicked: NAME.start(5) }
//     Connections { target: NAME; function onFinished(result) { console.log(result) } }
class NAME : public QObject
{
    Q_OBJECT
    QML_ELEMENT   // pages know it by its name
    QML_SINGLETON // and there is only one
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit NAME(QObject *parent = nullptr);

    QString status() const { return m_status; }
    bool busy() const { return m_timer.isActive(); }

    // Functions that pages call need Q_INVOKABLE
    Q_INVOKABLE void start(int seconds);
    Q_INVOKABLE int sum(int a, int b) const;

signals:
    void statusChanged(); // whatever shows the status in a page follows
    void busyChanged();
    void finished(const QString &result);

private:
    void step();
    void setStatus(const QString &status);

    QString m_status = "Ready";
    QTimer m_timer;
    int m_left = 0;
};
