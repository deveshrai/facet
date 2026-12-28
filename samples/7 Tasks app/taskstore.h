#pragma once

#include <QObject>
#include <QVariant>
#include <qqmlintegration.h>

class TaskStore : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList tasks READ tasks NOTIFY tasksChanged)
public:
    QVariantList tasks() const { return m_tasks; }

    Q_INVOKABLE void add(const QString &text)
    {
        if (text.trimmed().isEmpty())
            return;
        m_tasks << QVariantMap{{"text", text.trimmed()}, {"done", false}};
        emit tasksChanged();
    }
    Q_INVOKABLE void toggle(int index)
    {
        if (index < 0 || index >= m_tasks.size())
            return;
        QVariantMap task = m_tasks[index].toMap();
        task["done"] = !task["done"].toBool();
        m_tasks[index] = task;
        emit tasksChanged();
    }
    Q_INVOKABLE void remove(int index)
    {
        if (index < 0 || index >= m_tasks.size())
            return;
        m_tasks.removeAt(index);
        emit tasksChanged();
    }

signals:
    void tasksChanged();

private:
    QVariantList m_tasks;
};
