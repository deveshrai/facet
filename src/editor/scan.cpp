// SPDX-License-Identifier: GPL-3.0-or-later
#include "scan.h"

using namespace Qt::StringLiterals;

Scan::Scan(const QString &t, Language l) : text(t), language(l)
{
    read();
    nest();
    if (language == Cpp)
        return;
    for (int i = 0; i < blocks.size(); ++i)
        declare(i);
}

static bool letter(QChar c) { return c.isLetterOrNumber() || c == '_' || c == '$'; }

// Of C++'s R"x(text)x"; the quotation mark is the one before the x.
int Scan::rawEnd(int quote) const
{
    const qsizetype open = text.indexOf('('_L1, quote);
    if (open < 0 || open - quote > 17)
        return quote + 1;
    const qsizetype e = text.indexOf(')'_L1 + text.sliced(quote + 1, open - quote - 1) + '"'_L1, open);
    return e < 0 ? int(text.size()) : int(e + open - quote + 1);
}

void Scan::read()
{
    const int n = int(text.size());
    bool newLine = true;
    for (int i = 0; i < n;) {
        const QChar c = text[i];
        if (c == '\n') {
            newLine = true;
            ++i;
        } else if (c.isSpace()) {
            ++i;
        } else if (c == '/' && i + 1 < n && text[i + 1] == '/') {
            qsizetype e = text.indexOf('\n', i);
            m_comments << std::pair(i, e < 0 ? n + 1 : int(e) + 1); // the end of the line is in it too
            i = e < 0 ? n : int(e);
        } else if (c == '/' && i + 1 < n && text[i + 1] == '*') {
            const qsizetype e = text.indexOf("*/"_L1, i + 2);
            m_comments << std::pair(i, e < 0 ? n + 1 : int(e) + 2);
            i = e < 0 ? n : int(e) + 2;
        } else if (c == '#' && language == Cpp && newLine) {
            int e = i;
            while (e < n && (text[e] != '\n' || (e > 0 && text[e - 1] == '\\')))
                ++e;
            directives << std::pair(i, e);
            i = e;
        } else {
            Token t{Token::Sign, i, i + 1, std::exchange(newLine, false)};
            if (c == '"' || c == '\'' || (c == '`' && language == Qml)) {
                t.kind = Token::String;
                int e = i + 1;
                while (e < n && text[e] != c && (text[e] != '\n' || c == '`'))
                    e += text[e] == '\\' && e + 1 < n && text[e + 1] != '\n' ? 2 : 1;
                t.to = e < n && text[e] == c ? e + 1 : qMin(e, n);
            } else if (c.isDigit()) {
                t.kind = Token::Number;
                while (t.to < n && (letter(text[t.to]) || (t.to + 1 < n && text[t.to + 1].isLetterOrNumber()
                                                           && ((text[t.to] == '.' && text[t.to + 1].isDigit()) || (text[t.to] == '\'' && language == Cpp)))))
                    ++t.to;
            } else if (letter(c)) {
                t.kind = Token::Word;
                while (t.to < n && letter(text[t.to]))
                    ++t.to;
                // u"text", LR"(text)"
                if (language == Cpp && t.to < n && text[t.to] == '"' && t.to - t.from <= 3)
                    if (const QStringView w = QStringView(text).sliced(i, t.to - i); w == "u"_L1 || w == "U"_L1 || w == "L"_L1 || w == "u8"_L1 || w.endsWith('R'_L1)) {
                        t.kind = Token::String;
                        if (w.endsWith('R'_L1)) {
                            t.to = rawEnd(t.to);
                        } else {
                            int e = t.to + 1;
                            while (e < n && text[e] != '"' && text[e] != '\n')
                                e += text[e] == '\\' && e + 1 < n && text[e + 1] != '\n' ? 2 : 1;
                            t.to = e < n && text[e] == '"' ? e + 1 : qMin(e, n);
                        }
                    }
            }
            i = t.to;
            tokens << t;
        }
    }
}

static bool upper(QStringView s) { return !s.isEmpty() && s[0].isUpper(); }

// Whether a line that ends or begins with this goes on with the statement before it.
static bool joins(QStringView s, bool atEnd)
{
    if (s == "else"_L1 || s == "in"_L1 || s == "instanceof"_L1)
        return true;
    return s.size() == 1 && QStringView(atEnd ? u":,.+-*/%?&|=<>(![" : u".+*/%?:&|=<>,)]").contains(s[0]);
}

int Scan::statement(int token, int block) const
{
    const int first = blocks[block].token + 1;
    int begin = token;
    for (int i = token; i >= first; --i) {
        if (m_in[i] != block) // something in brackets, one step at a time
            continue;
        const QStringView w = word(i);
        // What closes a child ends a statement. Its opening bracket is the child's.
        if (i != token && (w == ";"_L1 || w == "}"_L1))
            break;
        begin = i;
        if (!tokens[i].newLine || i == first)
            continue;
        const int before = i - 1;
        if (m_in[before] == block && !joins(w, false) && !(tokens[before].kind == Token::Sign && joins(word(before), true)) && word(before) != "else"_L1)
            break;
        if (m_in[before] != block)
            break;
    }
    return begin;
}

void Scan::nest()
{
    blocks << Block{Block::File, {}, -1, -1, -1, {}, {}, {}, {}, {}};
    QList<int> open{0};
    for (int i = 0; i < tokens.size(); ++i) {
        const int in = open.last();
        const QStringView w = word(i);
        const bool sign = tokens[i].kind == Token::Sign;
        if (sign && (w == "}"_L1 || w == "]"_L1 || w == ")"_L1)) {
            // Close the nearest of its kind. One that was never closed inside it ends with it.
            for (qsizetype o = open.size() - 1; o > 0; --o) {
                const QStringView opening = word(blocks[open[o]].token);
                if ((w == "}"_L1 && opening == "{"_L1) || (w == "]"_L1 && opening == "["_L1) || (w == ")"_L1 && opening == "("_L1)) {
                    for (qsizetype k = o; k < open.size(); ++k)
                        blocks[open[k]].end = i;
                    open.resize(o);
                    break;
                }
            }
            m_in << open.last();
            continue;
        }
        m_in << in;
        if (!sign || (w != "{"_L1 && w != "["_L1 && w != "("_L1))
            continue;
        Block b{Block::Script, {}, in, i, -1, {}, {}, {}, {}, {}};
        const Block::Kind around = blocks[in].kind;
        const bool declares = around == Block::File || around == Block::Object || around == Block::Group || around == Block::List;
        const int before = i - 1;
        if (w == "("_L1) {
            b.kind = Block::Paren;
        } else if (language == Cpp) {
            // nothing more to know
        } else if (w == "["_L1) {
            b.kind = declares && before >= 0 && word(before) == ":"_L1 ? Block::List : Block::Script;
        } else if (declares && before >= 0 && tokens[before].kind == Token::Word && m_in[before] == in) {
            // The words right before the bracket: Text, T.Button, anchors, or NumberAnimation on x
            int from = before;
            while (from >= 2 && word(from - 1) == "."_L1 && tokens[from - 2].kind == Token::Word)
                from -= 2;
            if (from >= 2 && word(from - 1) == "on"_L1 && m_in[from - 1] == in) {
                b.kind = Block::Object;
                b.property = text.sliced(tokens[from].from, tokens[before].to - tokens[from].from);
                b.name = word(from - 2).toString();
            } else if (upper(word(before))) {
                b.kind = Block::Object;
                b.name = text.sliced(tokens[from].from, tokens[before].to - tokens[from].from);
                if (from >= 3 && word(from - 1) == ":"_L1 && word(from - 3) == "component"_L1)
                    b.component = word(from - 2).toString();
            } else if (from >= 1 && word(from - 1) == "enum"_L1) {
                b.kind = Block::Other;
            } else {
                b.kind = Block::Group;
                b.name = text.sliced(tokens[from].from, tokens[before].to - tokens[from].from);
            }
            if (from >= 1 && upper(word(before)) && word(from - 1) == "enum"_L1)
                b.kind = Block::Other;
            if (b.kind == Block::Object && b.component.isEmpty() && b.property.isEmpty() && from >= 2 && word(from - 1) == ":"_L1)
                b.property = word(from - 2).toString();
        }
        if (b.kind == Block::List && before >= 1)
            b.property = word(before - 1).toString();
        open << int(blocks.size());
        blocks << b;
    }
    for (int i = 0; i < tokens.size() && language == Qml; ++i) {
        if (m_in[i] != 0 || word(i) != "import"_L1 || !tokens[i].newLine)
            continue;
        Import m{{}, {}, tokens[i].to};
        for (int k = i + 1; k < tokens.size() && !tokens[k].newLine && word(k) != ";"_L1; ++k) {
            if (word(k) == "as"_L1 && k + 1 < tokens.size() && !tokens[k + 1].newLine)
                m.as = word(++k).toString();
            else if (tokens[k].kind != Token::Number)
                m.module += word(k);
            m.end = tokens[k].to;
        }
        imports << m;
    }
}

void Scan::declare(int n)
{
    if (blocks[n].kind != Block::Object && blocks[n].kind != Block::Group)
        return;
    Block &b = blocks[n];
    const int last = b.end < 0 ? int(tokens.size()) : b.end;
    const auto is = [&](int i, QLatin1StringView w) { return i < last && word(i) == w; };
    const auto isWord = [&](int i) { return i < last && tokens[i].kind == Token::Word && m_in[i] == n; };
    for (int i = b.token + 1; i < last; ++i) {
        if (!isWord(i) || statement(i, n) != i)
            continue;
        while (isWord(i + 1) && (is(i, "default"_L1) || is(i, "required"_L1) || is(i, "readonly"_L1) || is(i, "final"_L1)))
            ++i;
        const bool readOnly = i > 0 && word(i - 1) == "readonly"_L1;
        if (is(i, "id"_L1) && is(i + 1, ":"_L1) && isWord(i + 2)) {
            b.id = word(i + 2).toString();
            b.set << u"id"_s;
        } else if (is(i, "property"_L1) && isWord(i + 1)) {
            QString type = word(i + 1).toString();
            int k = i + 2;
            for (; is(k, "."_L1) && isWord(k + 1); k += 2) // property T.Button x
                type += '.' + word(k + 1).toString();
            if (is(k, "<"_L1) && isWord(k + 1) && is(k + 2, ">"_L1)) {
                type += '<' + word(k + 1).toString() + '>';
                k += 3;
            }
            if (!isWord(k) || tokens[k].newLine)
                continue;
            if (type == "alias"_L1 && is(k + 1, ":"_L1)) { // where it leads is found out later
                type = "="_L1;
                for (int a = k + 2; a < last && !(tokens[a].newLine && a > k + 2) && word(a) != ";"_L1; ++a)
                    type += word(a);
            }
            b.own.properties[word(k).toString()] = type + (readOnly ? "!"_L1 : ""_L1);
        } else if ((is(i, "signal"_L1) || is(i, "function"_L1)) && isWord(i + 1)) {
            QStringList arguments;
            if (is(i + 2, "("_L1)) {
                bool first = true;
                for (int a = i + 3; a < last && word(a) != ")"_L1; ++a) {
                    if (word(a) == ","_L1) {
                        first = true;
                    } else if (tokens[a].kind == Token::Word) {
                        // signal sent(string text), and signal sent(text: string)
                        if (first)
                            arguments << word(a).toString();
                        else if (word(a - 1) != ":"_L1 && word(a - 1) != "="_L1)
                            arguments.last() = word(a).toString();
                        first = false;
                    }
                }
            }
            (is(i, "signal"_L1) ? b.own.signals_ : b.own.methods)[word(i + 1).toString()] = arguments;
        } else {
            int k = i;
            QString name = word(i).toString();
            for (; is(k + 1, "."_L1) && isWord(k + 2); k += 2)
                name += '.' + word(k + 2).toString();
            if (is(k + 1, ":"_L1))
                b.set << name;
        }
    }
}

int Scan::blockAt(int position) const
{
    int found = 0;
    for (int i = 1; i < blocks.size(); ++i) // later ones are further in
        if (tokens[blocks[i].token].to <= position && (blocks[i].end < 0 || tokens[blocks[i].end].from >= position))
            found = i;
    return found;
}

int Scan::objectOf(int block) const
{
    while (block >= 0 && blocks[block].kind != Block::Object)
        block = blocks[block].parent;
    return block;
}

int Scan::root() const
{
    for (int i = 1; i < blocks.size(); ++i)
        if (blocks[i].kind == Block::Object && blocks[i].parent == 0)
            return i;
    return -1;
}

bool Scan::quiet(int position) const
{
    for (const auto &[from, to] : m_comments)
        if (position > from && position < to)
            return true;
    return false;
}

int Scan::tokenBefore(int position) const
{
    int found = -1;
    for (int i = 0; i < tokens.size() && tokens[i].to <= position; ++i)
        found = i;
    return found;
}
