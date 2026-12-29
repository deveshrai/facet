#pragma once

#include <QColor>
#include <QQuickPaintedItem>

// Something to see that is painted in C++. In a page:
//     NAME { width: 120; height: 120; value: 0.7; color: "teal" }
class NAME : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(double value READ value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY colorChanged)

public:
    explicit NAME(QQuickItem *parent = nullptr);

    double value() const { return m_value; }
    void setValue(double value);
    QColor color() const { return m_color; }
    void setColor(const QColor &color);

    void paint(QPainter *painter) override;

signals:
    void valueChanged();
    void colorChanged();

private:
    double m_value = 0.5; // 0 to 1
    QColor m_color = "teal";
};
