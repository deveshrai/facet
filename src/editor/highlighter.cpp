// SPDX-License-Identifier: GPL-3.0-or-later
#include "highlighter.h"

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextDocument>

void Highlighter::setWrongLine(int line)
{
    const int was = std::exchange(m_wrong, line);
    for (int n : {was, line})
        if (const QTextBlock b = document()->findBlockByNumber(n - 1); n != 0 && b.isValid() && was != line)
            rehighlightBlock(b);
}

void Highlighter::highlightBlock(const QString &text)
{
    static const QRegularExpression qml(
        R"((?<comment>//.*$|/\*.*?(?:\*/|$))|(?<string>"(?:\\.|[^"\\])*"?|'(?:\\.|[^'\\])*'?))"
        R"(|(?<name>\b[a-z][\w.]*(?=\s*:))|(?<word>\b(?:import|pragma|as|property|readonly|required|default|alias|signal|function|component|enum|on|id|var|let|const|if|else|for|while|do|return|switch|case|break|continue|new|typeof|in|of|true|false|null|undefined|this|int|real|double|bool|string|color|url|list)\b))"
        R"(|(?<type>\b[A-Z]\w*)|(?<number>\b\d+(?:\.\d+)?\b))");
    static const QRegularExpression cpp(
        R"x((?<comment>//.*$|/\*.*?(?:\*/|$))|(?<string>(?:u8|[uUL])?R"\(.*?(?:\)"|$)|(?:u8|[uUL])?"(?:\\.|[^"\\])*"?(?:_\w+)?|(?:u8|[uUL])?(?<!\d)'(?:\\.|[^'\\])*'?))x"
        R"x(|(?<name>^\s*#\s*\w+(?:\s*<[^>]*>)?|\b(?:Q_[A-Z_]+|QML_[A-Z_]+)\b))x"
        R"x(|(?<word>\b(?:alignas|auto|bool|break|case|catch|char|class|const|constexpr|const_cast|continue|co_await|co_return|co_yield|decltype|default|delete|do|double|dynamic_cast|else|emit|enum|explicit|extern|false|final|float|for|friend|if|inline|int|long|mutable|namespace|new|noexcept|nullptr|operator|override|private|protected|public|reinterpret_cast|return|short|signals|signed|sizeof|slots|static|static_cast|struct|switch|template|this|throw|true|try|typedef|typename|union|unsigned|using|virtual|void|volatile|while|READ|WRITE|NOTIFY|CONSTANT|MEMBER|RESET|FINAL|REQUIRED)\b))x"
        R"x(|(?<type>\b(?:[A-Z]\w*|q?u?int\d*|qreal|u(?:int|char|short|long)|size_t|qsizetype)\b)|(?<number>\b(?:0[xX][0-9a-fA-F']+|\d[\d']*(?:\.\d+)?)\w*))x");
    const QRegularExpression &part = m_cpp ? cpp : qml;
    static const std::pair<const char *, QColor> colors[] = {
        {"comment", "#6b7785"}, {"string", "#9ad29a"}, {"word", "#c792ea"},
        {"type", "#4fd1c5"}, {"name", "#82aaff"}, {"number", "#f2b36b"}};
    qsizetype from = 0;
    setCurrentBlockState(0);
    if (previousBlockState() == 1) { // in a /* comment
        const qsizetype end = text.indexOf("*/");
        setFormat(0, end < 0 ? text.size() : end + 2, colors[0].second);
        if (end < 0) {
            setCurrentBlockState(1);
            return;
        }
        from = end + 2;
    }
    const bool wrong = currentBlock().blockNumber() + 1 == m_wrong;
    for (auto it = part.globalMatch(text, from); it.hasNext();) {
        const auto m = it.next();
        for (const auto &[name, color] : colors)
            if (m.capturedStart(name) >= 0)
                setFormat(m.capturedStart(name), m.capturedLength(name), color);
        if (const QString c = m.captured("comment"); c.startsWith("/*") && !c.endsWith("*/"))
            setCurrentBlockState(1);
    }
    for (qsizetype i = text.size() - text.trimmed().size(); wrong && i < text.size(); ++i) {
        QTextCharFormat f = format(int(i));
        f.setUnderlineStyle(QTextCharFormat::WaveUnderline);
        f.setUnderlineColor("#ff8a80");
        setFormat(int(i), 1, f);
    }
}
