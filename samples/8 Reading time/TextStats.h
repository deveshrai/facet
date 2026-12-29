#pragma once

#include <QObject>
#include <QVariant>
#include <qqmlregistration.h>

// Counts what is in a text
class TextStats : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(int words READ words NOTIFY textChanged)
    Q_PROPERTY(int sentences READ sentences NOTIFY textChanged)
    Q_PROPERTY(double minutes READ minutes NOTIFY textChanged)
    Q_PROPERTY(QVariantList often READ often NOTIFY textChanged)

public:
    using QObject::QObject;

    QString text() const { return m_text; }
    void setText(const QString &text);

    int words() const { return m_words; }
    int sentences() const { return m_sentences; }
    double minutes() const { return m_words / 200.0; }
    QVariantList often() const { return m_often; }

    Q_INVOKABLE QString tidied() const;

signals:
    void textChanged();

private:
    QString m_text;
    int m_words = 0;
    int m_sentences = 0;
    QVariantList m_often;
};
