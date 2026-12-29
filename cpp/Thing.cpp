#include "NAME.h"

NAME::NAME(QObject *parent) : QObject(parent) {}

void NAME::setValue(int value)
{
    if (value > 100) {
        emit tooLarge();
        value = 100;
    }
    if (value == m_value)
        return; // nothing to tell
    m_value = value;
    emit valueChanged();
}

void NAME::add(int amount)
{
    setValue(m_value + amount);
}
