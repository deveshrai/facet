// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "types.h"

#include <QList>
#include <QString>

// Reads QML the way an editor needs it: text that is being written, so often not right. It finds the
// objects and what they declare, and says what is at a place.
class Scan
{
public:
    struct Token
    {
        enum Kind { Word, Number, String, Sign } kind;
        int from, to;
        bool newLine; // it's the first on its line
    };
    struct Block
    {
        enum Kind { File, Object, Group, List, Script, Paren, Other } kind;
        QString name; // the object's type or the group's property
        int parent = -1;
        int token = -1, end = -1; // the bracket that opens it, and the one that closes it if there is one
        QString id, component; // `id:`, and the name after `component`
        QString property; // the one it's the value of
        TypeInfo own; // what it declares
        QStringList set; // the properties it gives a value to
    };
    struct Import
    {
        QString module, as;
        int end;
    };

    enum Language { Qml, Cpp }; // C++ only for its words, texts and brackets
    explicit Scan(const QString &text, Language language = Qml);

    const QString text;
    const Language language;
    QList<std::pair<int, int>> directives; // lines that begin with #, and those they go on with
    QList<Token> tokens;
    QList<Block> blocks; // the first is the file
    QList<Import> imports;

    QStringView word(int token) const { return QStringView(text).sliced(tokens[token].from, tokens[token].to - tokens[token].from); }
    int blockAt(int position) const; // the innermost one
    int in(int token) const { return m_in[token]; } // the block it's in; a bracket is in the one around it
    int objectOf(int block) const; // the object it's in, or itself; -1 if in none
    int root() const; // the first object, or -1
    bool quiet(int position) const; // in a comment
    int tokenBefore(int position) const; // the last that ends there or before; -1 if there is none
    // Where the statement begins that the token is part of, inside a block.
    int statement(int token, int block) const;

private:
    void read();
    int rawEnd(int quote) const;
    void nest();
    void declare(int block);
    QList<std::pair<int, int>> m_comments;
    QList<int> m_in; // each token's block
};
