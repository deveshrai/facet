#pragma once

#include <QObject>
#include <qqmlregistration.h>

// An object that a page makes, as many as it likes. In a page:
//     NAME { id: thing; value: 20; onTooLarge: console.log("Too large") }
//     Text { text: thing.value + ", half of it: " + thing.half }
//     Button { text: "More"; onClicked: thing.add(5) }
class NAME : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int value READ value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(double half READ half NOTIFY valueChanged)

public:
    explicit NAME(QObject *parent = nullptr);

    int value() const { return m_value; }
    void setValue(int value);
    double half() const { return m_value / 2.0; }

    Q_INVOKABLE void add(int amount);

signals:
    void valueChanged();
    void tooLarge();

private:
    int m_value = 0;
};
