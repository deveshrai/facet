#include "TextStats.h"

#include <QHash>
#include <QRegularExpression>

void TextStats::setText(const QString &text)
{
    if (text == m_text)
        return; // nothing to tell
    m_text = text;
    m_words = 0;
    m_sentences = 0;
    m_often.clear();

    static const QRegularExpression word("[\\w'’]+", QRegularExpression::UseUnicodePropertiesOption);
    QHash<QString, int> times;
    for (const QRegularExpressionMatch &m : word.globalMatch(text)) {
        ++m_words;
        if (m.capturedLength() > 3) // not "the" and "and"
            ++times[m.captured().toLower()];
    }

    static const QRegularExpression end("[.!?…]+(\\s|$)");
    m_sentences = text.count(end);

    QStringList all = times.keys();
    std::sort(all.begin(), all.end(), [&](const QString &a, const QString &b) {
        return times[a] != times[b] ? times[a] > times[b] : a < b;
    });
    for (const QString &w : all.mid(0, 5))
        m_often << QVariantMap{{"word", w}, {"times", times[w]}};

    emit textChanged();
}

// One space between words, and a capital letter at the beginning of each sentence
QString TextStats::tidied() const
{
    QString r = m_text.simplified();
    bool begins = true;
    for (QChar &c : r) {
        if (begins && c.isLetter()) {
            c = c.toUpper();
            begins = false;
        } else if (c == '.' || c == '!' || c == '?') {
            begins = true;
        }
    }
    return r;
}
