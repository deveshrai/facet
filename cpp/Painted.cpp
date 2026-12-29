#include "NAME.h"

#include <QPainter>

NAME::NAME(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setImplicitSize(120, 120);
}

void NAME::setValue(double value)
{
    value = qBound(0.0, value, 1.0);
    if (qFuzzyCompare(value + 1, m_value + 1))
        return;
    m_value = value;
    emit valueChanged();
    update(); // paint it again
}

void NAME::setColor(const QColor &color)
{
    if (color == m_color)
        return;
    m_color = color;
    emit colorChanged();
    update();
}

// A ring that is filled as far as the value says
void NAME::paint(QPainter *painter)
{
    const double thick = qMin(width(), height()) / 8;
    const QRectF ring = boundingRect().adjusted(thick, thick, -thick, -thick);
    QColor faint = m_color;
    faint.setAlphaF(0.2);
    painter->setPen(QPen(faint, thick, Qt::SolidLine, Qt::RoundCap));
    painter->drawEllipse(ring);
    painter->setPen(QPen(m_color, thick, Qt::SolidLine, Qt::RoundCap));
    painter->drawArc(ring, 90 * 16, int(-360 * 16 * m_value));
}
