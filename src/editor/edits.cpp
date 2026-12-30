// SPDX-License-Identifier: GPL-3.0-or-later
#include "edits.h"
#include "toolbox.h"

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

using namespace Qt::StringLiterals;

namespace Edits {

// ---- lines

static std::pair<QTextBlock, QTextBlock> lines(const QTextDocument *d, Span s)
{
    const QTextBlock first = d->findBlock(s.from);
    QTextBlock last = d->findBlock(s.to);
    if (s.to > s.from && last != first && last.position() == s.to) // it ends before that line
        last = last.previous();
    return {first, last};
}

static int endOf(const QTextBlock &b) { return b.position() + b.length() - 1; }

Span duplicate(QTextDocument *d, Span s)
{
    const auto [first, last] = lines(d, s);
    const int from = first.position(), to = endOf(last);
    QTextCursor c(d);
    c.setPosition(from);
    c.setPosition(to, QTextCursor::KeepAnchor);
    const QString t = c.selectedText();
    c.setPosition(to);
    c.beginEditBlock();
    c.insertText('\n'_L1 + t);
    c.endEditBlock();
    const int by = to - from + 1;
    return {s.from + by, s.to + by};
}

Span remove(QTextDocument *d, Span s)
{
    const auto [first, last] = lines(d, s);
    const int column = s.from - first.position();
    QTextCursor c(d);
    int from = first.position(), to = endOf(last);
    if (last.next().isValid())
        ++to; // with the end of the line
    else if (from > 0)
        --from;
    c.setPosition(from);
    c.setPosition(to, QTextCursor::KeepAnchor);
    c.removeSelectedText();
    const QTextBlock now = d->findBlock(qMin(from, d->characterCount() - 1));
    const int at = qMin(now.position() + column, endOf(now));
    return {at, at};
}

Span move(QTextDocument *d, Span s, bool up)
{
    const auto [first, last] = lines(d, s);
    const QTextBlock other = up ? first.previous() : last.next();
    if (!other.isValid())
        return s;
    const QString t = other.text();
    const int by = up ? -other.length() : other.length();
    QTextCursor c(d);
    c.beginEditBlock();
    if (up) {
        c.setPosition(endOf(last));
        c.insertText('\n'_L1 + t);
        c.setPosition(other.position());
        c.setPosition(other.position() + other.length(), QTextCursor::KeepAnchor);
        c.removeSelectedText();
    } else {
        const int from = first.position();
        c.setPosition(other.position() - 1);
        c.setPosition(endOf(other), QTextCursor::KeepAnchor);
        c.removeSelectedText();
        c.setPosition(from);
        c.insertText(t + '\n'_L1);
    }
    c.endEditBlock();
    return {s.from + by, s.to + by};
}

// ---- tidy

static bool isOne(QStringView w, std::initializer_list<QLatin1StringView> of)
{
    return std::any_of(of.begin(), of.end(), [w](QLatin1StringView o) { return w == o; });
}

int include(QTextDocument *d, const Scan &scan, const QString &what)
{
    static const QRegularExpression line(R"x(^\s*#\s*(include|pragma\s+once)\s*(<([^>]*)>|"[^"]*")?)x"_L1);
    int at = 0, near = -1;
    bool far = false;
    for (const auto &[from, to] : scan.directives) {
        const auto m = line.matchView(QStringView(scan.text).sliced(from, to - from));
        if (!m.hasMatch())
            continue;
        if (m.captured(3) == what)
            return 0;
        if (m.captured(2).startsWith('<'_L1)) { // below the last one of its kind, or in the order of the alphabet
            if (far && m.captured(3) > what && at > 0)
                continue;
            far = true;
            at = to;
        } else if (!far) {
            at = to;
            near = m.captured(1) == "include"_L1 || near >= 0 ? to : -1;
        }
    }
    QString t = "#include <"_L1 + what + '>'_L1;
    if (at == 0 && scan.directives.isEmpty())
        t += u"\n\n"_s;
    else
        t.prepend(far ? u"\n"_s : u"\n\n"_s);
    QTextCursor c(d);
    c.setPosition(at);
    c.insertText(t);
    return int(t.size());
}

bool whole(const Scan &scan)
{
    int open = 0;
    for (int i = 0; i < scan.tokens.size(); ++i)
        if (scan.tokens[i].kind == Scan::Token::Sign)
            open += isOne(scan.word(i), {"("_L1, "["_L1, "{"_L1}) - isOne(scan.word(i), {")"_L1, "]"_L1, "}"_L1});
    return open == 0 && std::none_of(scan.blocks.cbegin() + 1, scan.blocks.cend(), [](const Scan::Block &b) { return b.end < 0; });
}

// public:, signals:, private slots:
static bool isAccess(const Scan &scan, int token)
{
    const auto is = [&](int i, QLatin1StringView w) { return i < scan.tokens.size() && scan.word(i) == w; };
    if (is(token, "signals"_L1) || is(token, "Q_SIGNALS"_L1))
        return is(token + 1, ":"_L1);
    return isOne(scan.word(token), {"public"_L1, "protected"_L1, "private"_L1})
        && (is(token + 1, ":"_L1) || ((is(token + 1, "slots"_L1) || is(token + 1, "Q_SLOTS"_L1)) && is(token + 2, ":"_L1)));
}

// Whether the bracket is the one of a namespace, or of extern "C"
static bool isNamespace(const Scan &scan, int token)
{
    int i = token - 1;
    if (i > 0 && scan.tokens[i].kind == Scan::Token::String && scan.word(i - 1) == "extern"_L1)
        return true;
    while (i >= 0 && scan.word(i) != "namespace"_L1 && (scan.tokens[i].kind == Scan::Token::Word || scan.word(i) == ":"_L1))
        --i;
    return i >= 0 && scan.word(i) == "namespace"_L1;
}

int tidy(QTextDocument *d, const QString &text, Span s, Scan::Language language)
{
    const Scan scan(text, language);
    const bool cpp = language == Scan::Cpp;
    const auto [firstBlock, lastBlock] = lines(d, s);
    const int first = firstBlock.blockNumber(), last = lastBlock.blockNumber(), count = d->blockCount();
    QList<int> starts(count), was(count, 0), now(count, 0);
    QList<bool> empty(count, false);
    {
        QTextBlock b = d->begin();
        for (int l = 0; l < count; ++l, b = b.next()) {
            starts[l] = b.position();
            const QString t = b.text();
            int column = 0;
            qsizetype i = 0;
            for (; i < t.size() && t[i].isSpace(); ++i)
                column += t[i] == '\t'_L1 ? 4 - column % 4 : 1;
            was[l] = column;
            empty[l] = i == t.size();
        }
    }
    const auto lineOf = [&starts](int position) { return int(std::upper_bound(starts.cbegin(), starts.cend(), position) - starts.cbegin()) - 1; };

    QHash<int, int> opens, closes; // token -> block
    for (int b = 1; b < scan.blocks.size(); ++b) {
        opens[scan.blocks[b].token] = b;
        // One that was never closed ends with another's bracket
        if (const int e = scan.blocks[b].end; e >= 0) {
            const QStringView o = scan.word(scan.blocks[b].token), c = scan.word(e);
            if ((o == "{"_L1 && c == "}"_L1) || (o == "["_L1 && c == "]"_L1) || (o == "("_L1 && c == ")"_L1))
                closes[e] = b;
        }
    }

    // Where the statement with this block begins, if its bracket isn't on that line: the for of a long
    // one. And how much further in the [ of a lambda is: its text may be lined up with that.
    const auto beginsAt = [&](int b) {
        int k = scan.blocks[b].token - 1;
        while (k > 0 && isOne(scan.word(k), {"const"_L1, "override"_L1, "noexcept"_L1, "mutable"_L1, "final"_L1}))
            --k;
        const int o = lineOf(scan.tokens[scan.blocks[b].token].from);
        if (k < 0 || scan.tokens[scan.blocks[b].token].newLine || !closes.contains(k) || scan.word(k) != ")"_L1)
            return std::pair(o, 0);
        k = scan.blocks[closes[k]].token;
        const int line = lineOf(scan.tokens[k].from);
        if (k > 0 && scan.word(k - 1) == "]"_L1 && closes.contains(k - 1)) {
            const int from = scan.tokens[scan.blocks[closes[k - 1]].token].from;
            return std::pair(line, from - starts[line] - was[line]);
        }
        return std::pair(line, 0);
    };

    struct State { int statement = -1, label = -1; }; // the lines where the last ones began
    QHash<int, State> states;
    QList<bool> fixed(count, false); // inside a text that goes over several lines
    for (const auto &[from, to] : scan.directives) // #define and the like stay where they are
        for (int l = lineOf(from); l < count && starts[l] < to; ++l)
            fixed[l] = true;
    int token = 0, block = 0;
    const int tokens = int(scan.tokens.size());
    int changed = 0;
    int before = -1; // the last line that isn't empty

    QTextCursor c(d);
    c.beginEditBlock();
    for (int l = 0; l < count; ++l) {
        const int end = l + 1 < count ? starts[l + 1] : int(text.size()) + 1;
        const bool inRange = l >= first && l <= last;
        const bool has = token < tokens && scan.tokens[token].from < end;
        int want = 0;
        if (fixed[l]) {
            now[l] = was[l];
        } else if (empty[l]) {
            now[l] = 0;
        } else {
            // How far in the members of the block are
            const auto inside = [&](int b) {
                if (b == 0)
                    return 0;
                const int o = lineOf(scan.tokens[scan.blocks[b].token].from);
                if (cpp && scan.word(scan.blocks[b].token) == "{"_L1) {
                    const auto [line, further] = beginsAt(b);
                    if (further > 0 && was[l] == was[line] + further + 4)
                        return now[line] + further + 4;
                    if (line != o)
                        return now[line] + 4;
                }
                if (cpp && was[l] <= was[o] && isNamespace(scan, scan.blocks[b].token))
                    return now[o]; // as most write it. Otherwise it's further in
                return now[o] + 4;
            };
            const int begin = has ? token : -1;
            const auto statementIs = [&](int i, QLatin1StringView w) { return scan.word(i) == w; };
            // The if, for or while whose brackets end right before it
            const auto ownerOf = [&](int i) {
                const int k = i > 0 && closes.contains(i - 1) ? scan.blocks[closes[i - 1]].token - 1 : -1;
                return k >= 0 && isOne(scan.word(k), {"if"_L1, "for"_L1, "while"_L1, "constexpr"_L1});
            };
            State &state = states[block];
            if (begin >= 0 && closes.contains(begin)) {
                want = now[lineOf(scan.tokens[scan.blocks[closes[begin]].token].from)];
                if (cpp && scan.word(begin) == "}"_L1) {
                    const auto [line, further] = beginsAt(closes[begin]);
                    want = now[line] + (further > 0 && was[l] == was[line] + further ? further : 0);
                }
            } else if (begin < 0) { // only a comment
                const bool inComment = scan.quiet(starts[l]) && before >= 0;
                const bool beside = before >= 0 && was[l] > was[before] + 4 && block == scan.blockAt(starts[before]);
                want = inComment || beside ? qMax(0, now[before] + was[l] - was[before]) : inside(block);
                // Before a bracket that closes, it may be about what comes after that: } else
                if (!inComment && token + 1 < tokens && closes.contains(token) && isOne(scan.word(token + 1), {"else"_L1, "catch"_L1, "finally"_L1}) && was[l] <= was[lineOf(scan.tokens[token].from)])
                    want = now[lineOf(scan.tokens[scan.blocks[closes[token]].token].from)];
                else if (!inComment && !beside && state.label >= 0)
                    want = was[l] > was[state.label] ? now[state.label] + 4 : now[state.label];
            } else {
                const QStringView w = scan.word(begin);
                const QStringView p = begin > 0 ? scan.word(begin - 1) : QStringView();
                const bool open = begin > 0 && opens.value(begin - 1, -1) == block; // the first in the block
                const Scan::Block &in = scan.blocks[block];
                bool goesOn = false;
                const int statementBefore = state.statement;
                if (!open && begin > 0) {
                    const bool twice = (p == "+"_L1 || p == "-"_L1) && begin > 1 && scan.word(begin - 2) == p && scan.tokens[begin - 2].to == scan.tokens[begin - 1].from;
                    const bool label = p == ":"_L1 && state.label >= 0 && state.label == lineOf(scan.tokens[begin - 1].from);
                    goesOn = (p.size() == 1 && u":.+-*/%?&|=<>!"_s.contains(p[0]) && scan.tokens[begin - 1].kind == Scan::Token::Sign && !twice && !label)
                        || (w.size() == 1 && u".*/%?:&|=<>,+"_s.contains(w[0]) && scan.tokens[begin].kind == Scan::Token::Sign)
                        || (!cpp && isOne(w, {"instanceof"_L1, "in"_L1}));
                    if (cpp) {
                        const bool ended = p == ";"_L1 || p == "}"_L1 || p == ")"_L1;
                        int k = begin - 1; // the word an access label begins with
                        while (k > 0 && !scan.tokens[k].newLine)
                            --k;
                        // What sets members in a constructor, and texts one below the other
                        if (p == ","_L1 && statementBefore >= 0 && was[l] > was[statementBefore])
                            goesOn = true;
                        else if (scan.tokens[begin].kind == Scan::Token::String && scan.tokens[begin - 1].kind == Scan::Token::String)
                            goesOn = true;
                        else if (p == ":"_L1 && isAccess(scan, k))
                            goesOn = false;
                        else if (p == ">"_L1 && (statementIs(k, "template"_L1) || (statementBefore >= 0 && QStringView(d->findBlockByNumber(statementBefore).text()).trimmed().startsWith("template"_L1))))
                            goesOn = false; // what it's a template of
                        else if (w == "{"_L1 && !isOne(p, {"="_L1, "("_L1, ","_L1}))
                            goesOn = false; // of a class that is made from another's template
                        else if (ended && w.size() == 1 && u"*&+"_s.contains(w[0]) && !(p == ")"_L1 && begin + 1 < tokens && isOne(scan.word(begin + 1), {"&"_L1})))
                            goesOn = p == ")"_L1 && !ownerOf(begin);
                        else if (w == "-"_L1 && begin + 1 < tokens && scan.word(begin + 1) == ">"_L1)
                            goesOn = true;
                    }
                }
                const int statement = state.statement;
                // Something follows the bracket on its line, and the others may be lined up with it
                const bool hangs = block > 0 && !open && !scan.tokens[in.token + 1].newLine;
                if (hangs && state.statement < 0 && state.label < 0)
                    state.statement = -2;
                if ((in.kind == Scan::Block::Paren && !open) || (hangs && state.statement == -2)) {
                    const int o = lineOf(scan.tokens[in.token].from);
                    want = was[l] > was[o] ? now[o] + was[l] - was[o] : now[o] + 4;
                } else if (goesOn && statement >= 0) {
                    want = was[l] > was[statement] ? now[statement] + was[l] - was[statement] : now[statement] + 4;
                } else {
                    state.statement = l;
                    want = inside(block);
                    // What belongs to an if without brackets
                    int owner = -1;
                    if (p == "else"_L1 || p == "do"_L1) {
                        owner = begin - 1;
                    } else if (p == ")"_L1 && closes.contains(begin - 1)) {
                        const int k = scan.blocks[closes[begin - 1]].token - 1;
                        if (k >= 0 && isOne(scan.word(k), {"if"_L1, "for"_L1, "while"_L1, "with"_L1, "constexpr"_L1, "foreach"_L1, "Q_FOREACH"_L1, "forever"_L1}) && w != "{"_L1)
                            owner = k;
                    }
                    const bool isCase = isOne(w, {"case"_L1, "default"_L1}) && in.kind == Scan::Block::Script;
                    if (w == "else"_L1 && owner < 0) { // below its if, which may be further in than the block
                        int found = -1;
                        for (int i = begin - 1; i > in.token && found < 0; --i)
                            if (scan.in(i) == block && scan.word(i) == "if"_L1 && was[lineOf(scan.tokens[i].from)] == was[l])
                                found = i;
                        if (found >= 0)
                            want = now[lineOf(scan.tokens[found].from)];
                        else if (state.label >= 0)
                            want = now[state.label] + 4;
                    } else if (cpp && isAccess(scan, begin)) {
                        want = block > 0 ? now[lineOf(scan.tokens[in.token].from)] : 0;
                    } else if (owner >= 0 && w != "{"_L1) {
                        want = now[lineOf(scan.tokens[owner].from)] + 4;
                    } else if (isCase) {
                        const int o = lineOf(scan.tokens[in.token].from);
                        want = was[l] <= was[o] ? now[o] : now[o] + 4;
                        state.label = l;
                    } else if (state.label >= 0) {
                        want = now[state.label] + (cpp && w == "{"_L1 && was[l] <= was[state.label] ? 0 : 4);
                    }
                }
            }
            now[l] = inRange ? want : was[l];
            before = l;
        }
        // What the line's tokens open and close
        for (; token < tokens && scan.tokens[token].from < end; ++token) {
            const int o = opens.value(token, -1);
            if (o >= 0)
                block = o;
            else if (closes.contains(token))
                block = scan.blocks[closes[token]].parent;
            for (int k = lineOf(scan.tokens[token].from) + 1; k < count && starts[k] < scan.tokens[token].to; ++k)
                fixed[k] = true;
        }
    }
    for (int l = first; l <= last; ++l) {
        const QTextBlock b = d->findBlockByNumber(l);
        const QString t = b.text();
        const bool goesOn = l + 1 < count && fixed[l + 1];
        qsizetype from = 0, to = t.size();
        while (from < t.size() && t[from].isSpace())
            ++from;
        while (!goesOn && to > from && t[to - 1].isSpace())
            --to;
        const QString space(now[l], ' '_L1);
        const bool in = !fixed[l] && QStringView(t).left(from) != space;
        if (!in && to == t.size())
            continue;
        ++changed;
        if (to < t.size()) {
            c.setPosition(b.position() + int(to));
            c.setPosition(b.position() + int(t.size()), QTextCursor::KeepAnchor);
            c.removeSelectedText();
        }
        if (in) {
            c.setPosition(b.position());
            c.setPosition(b.position() + int(from), QTextCursor::KeepAnchor);
            c.insertText(space);
        }
    }
    c.endEditBlock();
    return changed;
}

// ---- what is there

static int tokenAt(const Scan &scan, int position) // the one it's in, or that ends there
{
    int found = -1;
    for (int i = 0; i < scan.tokens.size() && scan.tokens[i].from <= position; ++i)
        if (scan.tokens[i].to >= position)
            found = i;
    // Between two: a name rather than a bracket
    if (found > 0 && scan.tokens[found].kind == Scan::Token::Sign && scan.tokens[found - 1].to == position)
        --found;
    return found;
}

// Where the object's name begins, with what is written before a dot.
static int nameOf(const Scan &scan, int block)
{
    int from = scan.blocks[block].token - 1;
    while (from >= 2 && scan.word(from - 1) == "."_L1 && scan.tokens[from - 2].kind == Scan::Token::Word)
        from -= 2;
    return from;
}

Span larger(const Scan &scan, Span s)
{
    Span best{0, int(scan.text.size())};
    const auto offer = [&](int from, int to) {
        if (from <= s.from && to >= s.to && to - from > s.to - s.from && to - from < best.to - best.from)
            best = {from, to};
    };
    const auto offerTrimmed = [&](int from, int to) {
        while (from < to && scan.text[from].isSpace())
            ++from;
        while (to > from && scan.text[to - 1].isSpace())
            --to;
        offer(from, to);
    };
    const int t = tokenAt(scan, s.from);
    if (t >= 0) {
        const Scan::Token &k = scan.tokens[t];
        if (k.kind != Scan::Token::Sign)
            offer(k.from, k.to);
        if (k.kind == Scan::Token::String && k.to - k.from >= 2)
            offer(k.from + 1, k.to - 1);
        // The statement, in each block around it
        int inner = t;
        for (int b = scan.in(t); b >= 0; b = scan.blocks[b].parent) {
            const int last = scan.blocks[b].end < 0 ? int(scan.tokens.size()) : scan.blocks[b].end;
            const int first = scan.statement(inner, b);
            int e = first;
            for (int i = first + 1; i < last; ++i) {
                if (scan.in(i) == b && !isOne(scan.word(i), {"}"_L1, "]"_L1, ")"_L1}) && scan.statement(i, b) == i)
                    break;
                e = i;
            }
            if (first < last)
                offer(scan.tokens[first].from, scan.tokens[e].to);
            inner = scan.blocks[b].token;
            if (inner < 0)
                break;
        }
    }
    for (int b = 1; b < scan.blocks.size(); ++b) {
        const Scan::Block &k = scan.blocks[b];
        if (k.end < 0)
            continue;
        const int from = scan.tokens[k.token].from, to = scan.tokens[k.end].to;
        offerTrimmed(from + 1, to - 1);
        offer(from, to);
        if (k.kind == Scan::Block::Object || k.kind == Scan::Block::Group)
            offer(scan.tokens[nameOf(scan, b)].from, to);
    }
    return best;
}

Span wordAt(const Scan &scan, int position)
{
    const int t = scan.quiet(position) ? -1 : tokenAt(scan, position);
    if (t < 0 || scan.tokens[t].kind != Scan::Token::Word)
        return {position, position};
    return {scan.tokens[t].from, scan.tokens[t].to};
}

QList<Span> uses(const Scan &scan, const QString &word)
{
    QList<Span> r;
    for (int i = 0; i < scan.tokens.size(); ++i)
        if (scan.tokens[i].kind == Scan::Token::Word && scan.word(i) == word)
            r << Span{scan.tokens[i].from, scan.tokens[i].to};
    return r;
}

void replace(QTextDocument *d, const QList<Span> &spans, const QString &with)
{
    QTextCursor c(d);
    c.beginEditBlock();
    for (qsizetype i = spans.size() - 1; i >= 0; --i) {
        c.setPosition(spans[i].from);
        c.setPosition(spans[i].to, QTextCursor::KeepAnchor);
        c.insertText(with);
    }
    c.endEditBlock();
}

// ---- into another object

int wrappable(const Scan &scan, int position)
{
    int b = scan.objectOf(scan.blockAt(position));
    // On the name of an object, that one is meant
    const int t = tokenAt(scan, position);
    if (t >= 0)
        for (int i = 1; i < scan.blocks.size(); ++i)
            if (scan.blocks[i].kind == Scan::Block::Object && t < scan.blocks[i].token && t >= nameOf(scan, i))
                b = i;
    if (b < 0 || b == scan.root() || scan.blocks[b].end < 0 || !scan.blocks[b].component.isEmpty())
        return -1;
    const int name = nameOf(scan, b);
    if (name > 0 && scan.word(name - 1) == "on"_L1 && !scan.tokens[name].newLine) // Behavior on x
        return -1;
    return b;
}

Span wrap(QTextDocument *d, const Scan &scan, int block, const QString &type, const QStringList &modules)
{
    const int from = scan.tokens[nameOf(scan, block)].from, to = scan.tokens[scan.blocks[block].end].to;
    const qsizetype line = from == 0 ? 0 : scan.text.lastIndexOf('\n'_L1, from - 1) + 1;
    qsizetype n = line;
    while (n < scan.text.size() && scan.text[n].isSpace() && scan.text[n] != '\n'_L1)
        ++n;
    const QString space = scan.text.sliced(line, n - line);
    QStringList inner = scan.text.sliced(from, to - from).split('\n'_L1);
    for (qsizetype i = 1; i < inner.size(); ++i)
        if (!inner[i].trimmed().isEmpty())
            inner[i].prepend("    "_L1);
    const QString t = type + " {\n"_L1 + space + "    "_L1 + inner.join('\n'_L1) + '\n'_L1 + space + '}'_L1;
    QTextCursor c(d);
    c.beginEditBlock();
    c.setPosition(from);
    c.setPosition(to, QTextCursor::KeepAnchor);
    c.insertText(t);
    const int more = insertImports(d, scan.text, modules);
    c.endEditBlock();
    return {from + more, from + more + int(type.size())};
}

// ---- colors

QColor colorAt(const Scan &scan, int position, Span *where)
{
    const int t = scan.quiet(position) ? -1 : tokenAt(scan, position);
    if (t < 0 || scan.tokens[t].kind != Scan::Token::String)
        return {};
    const Scan::Token &k = scan.tokens[t];
    if (k.to - k.from < 3 || scan.text[k.to - 1] != scan.text[k.from])
        return {};
    const QString s = scan.text.sliced(k.from + 1, k.to - k.from - 2);
    if (!QColor::isValidColorName(s))
        return {};
    if (where)
        *where = {k.from + 1, k.to - 1};
    return QColor::fromString(s);
}

QString colorText(const QColor &c) { return c.name(c.alpha() == 255 ? QColor::HexRgb : QColor::HexArgb); }

// ---- where names come from

int member(const Scan &scan, int block, const QString &name)
{
    if (block < 0)
        return -1;
    const Scan::Block &b = scan.blocks[block];
    const int last = b.end < 0 ? int(scan.tokens.size()) : b.end;
    for (int i = b.token + 1; i < last; ++i) {
        if (scan.in(i) != block || scan.word(i) != name || scan.tokens[i].kind != Scan::Token::Word)
            continue;
        int s = scan.statement(i, block);
        while (s < i && isOne(scan.word(s), {"default"_L1, "required"_L1, "readonly"_L1, "final"_L1}))
            ++s;
        if (s < i && isOne(scan.word(s), {"property"_L1, "function"_L1, "signal"_L1})) {
            // Not the type of a property, nor its value
            const QStringView next = i + 1 < scan.tokens.size() ? scan.word(i + 1) : QStringView();
            if (scan.word(s) != "property"_L1 || (i > s + 1 && next != "."_L1 && scan.word(i - 1) != ":"_L1 && scan.word(i - 1) != "<"_L1 && next != ">"_L1))
                return scan.tokens[i].from;
        }
    }
    return -1;
}

Definition definition(const Scan &scan, int position)
{
    Definition r;
    const int t = scan.quiet(position) ? -1 : tokenAt(scan, position);
    if (t < 0)
        return r;
    if (scan.tokens[t].kind == Scan::Token::String) {
        const Scan::Token &k = scan.tokens[t];
        if (k.to - k.from > 2 && scan.text[k.to - 1] == scan.text[k.from])
            r.file = scan.text.sliced(k.from + 1, k.to - k.from - 2);
        return r;
    }
    if (scan.tokens[t].kind != Scan::Token::Word)
        return r;
    const QString w = scan.word(t).toString();
    const auto object = [&scan](const QString &id) {
        for (int b = 1; b < scan.blocks.size(); ++b)
            if (scan.blocks[b].id == id)
                return b;
        return -1;
    };
    const auto typeName = [&scan](int b) { return scan.blocks[b].name.section('.'_L1, -1); };
    const auto component = [&](const QString &name) {
        for (int b = 1; b < scan.blocks.size(); ++b)
            if (scan.blocks[b].component == name)
                return b;
        return -1;
    };
    if (t >= 2 && scan.word(t - 1) == "."_L1) {
        if (const int b = object(scan.word(t - 2).toString()); b >= 0) {
            r.position = member(scan, b, w);
            if (r.position < 0) {
                if (const int c = component(typeName(b)); c >= 0)
                    r.position = member(scan, c, w);
                else
                    r.type = typeName(b), r.member = w;
            }
            return r;
        }
    }
    if (t >= 2 && scan.word(t - 1) == "."_L1 && scan.word(t - 2)[0].isUpper() && !w[0].isUpper()) { // Backend.start()
        r.type = scan.word(t - 2).toString(), r.member = w;
        return r;
    }
    if (w[0].isUpper()) {
        if (const int c = component(w); c >= 0)
            r.position = scan.tokens[nameOf(scan, c) - 2].from;
        else
            r.type = w;
        return r;
    }
    if (const int b = object(w); b >= 0) {
        for (int i = scan.blocks[b].token + 1; i + 2 < scan.tokens.size(); ++i)
            if (scan.in(i) == b && scan.word(i) == "id"_L1 && scan.word(i + 1) == ":"_L1) {
                r.position = scan.tokens[i + 2].from;
                return r;
            }
    }
    // Names in scripts, of the blocks around it, the nearest first
    for (int b = scan.in(t); b > 0 && scan.blocks[b].kind != Scan::Block::Object; b = scan.blocks[b].parent)
        for (int i = t - 1; i > scan.blocks[b].token; --i)
            if (scan.in(i) == b && scan.word(i) == w && isOne(scan.word(i - 1), {"let"_L1, "const"_L1, "var"_L1})) {
                r.position = scan.tokens[i].from;
                return r;
            }
    QStringList names{w};
    if (w.size() > 2 && w.startsWith("on"_L1) && w[2].isUpper()) { // onPicked: the signal; onCountChanged: the property
        QString n = w[2].toLower() + w.sliced(3);
        names << n;
        if (n.endsWith("Changed"_L1))
            names << n.chopped(7);
    }
    for (const QString &n : std::as_const(names)) {
        for (int b = scan.objectOf(scan.in(t)); b >= 0; b = scan.objectOf(scan.blocks[b].parent)) {
            r.position = member(scan, b, n);
            if (r.position >= 0)
                return r;
        }
    }
    // Set on an object of one's own type
    const int b = scan.objectOf(scan.in(t));
    if (b >= 0)
        r.type = typeName(b), r.member = names.last();
    return r;
}

QString typeAt(const Scan &scan, int position)
{
    const Span w = wordAt(scan, position);
    const QString word = scan.text.sliced(w.from, w.to - w.from);
    if (!word.isEmpty() && word[0].isUpper())
        return word;
    const int b = scan.objectOf(scan.blockAt(position));
    return b < 0 ? QString() : scan.blocks[b].name.section('.'_L1, -1);
}

}
