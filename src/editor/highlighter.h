// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QSyntaxHighlighter>

// Colors for QML and C++. Only until Qt's language server tells the editor what each word is.
class Highlighter : public QSyntaxHighlighter
{
public:
    Highlighter(QTextDocument *d, bool cpp) : QSyntaxHighlighter(d), m_cpp(cpp) {}
    void setWrongLine(int line); // 0: none

protected:
    void highlightBlock(const QString &text) override;

private:
    const bool m_cpp;
    int m_wrong = 0;
};
