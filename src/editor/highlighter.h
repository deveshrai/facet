// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QSyntaxHighlighter>

// Colors for QML. Only until Qt's language server tells the editor what each word is.
class Highlighter : public QSyntaxHighlighter
{
public:
    using QSyntaxHighlighter::QSyntaxHighlighter;
    void setWrongLine(int line); // 0: none

protected:
    void highlightBlock(const QString &text) override;

private:
    int m_wrong = 0;
};
