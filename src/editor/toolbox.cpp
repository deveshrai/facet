// SPDX-License-Identifier: GPL-3.0-or-later
#include "toolbox.h"
#include "scan.h"

#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QTextCursor>
#include <QTextDocument>

using namespace Qt::StringLiterals;

const QList<Tool> &Tool::all()
{
    static const QList<Tool> tools = [] {
        QList<Tool> r;
        QFile f(u":/qt/qml/Facet/toolbox.txt"_s);
        if (!f.open(QIODevice::ReadOnly))
            return r;
        QString group;
        const QStringList lines = QString::fromUtf8(f.readAll()).split('\n'_L1);
        for (const QString &l : lines) {
            if (l.startsWith("== "_L1)) {
                group = l.sliced(3);
            } else if (l.startsWith("-- "_L1)) {
                const QStringList p = l.sliced(3).split('|'_L1);
                Tool t{group, p.value(0).trimmed(), p.value(2).trimmed(), {}, {}};
                for (const QString &m : p.value(1).split(','_L1, Qt::SkipEmptyParts))
                    if (!m.trimmed().isEmpty())
                        t.modules << m.trimmed();
                r << t;
            } else if (!r.isEmpty()) {
                r.last().code += l + '\n'_L1;
            }
        }
        for (Tool &t : r)
            t.code = t.code.trimmed();
        return r;
    }();
    return tools;
}

int insertImports(QTextDocument *d, const QString &text, const QStringList &modules, bool more)
{
    const Scan scan(text);
    QString lines;
    for (const QString &m : modules) {
        const bool there = std::any_of(scan.imports.cbegin(), scan.imports.cend(), [&](const Scan::Import &i) {
            // A style of the controls is the controls too.
            return i.as.isEmpty() && (i.module == m || (m == "QtQuick.Controls"_L1 && i.module.startsWith("QtQuick.Controls."_L1)));
        });
        if (!there)
            lines += "import "_L1 + m + '\n'_L1;
    }
    if (lines.isEmpty())
        return 0;
    QTextCursor c(d);
    if (!scan.imports.isEmpty()) {
        c.setPosition(scan.imports.last().end);
        lines = '\n'_L1 + lines.chopped(1);
    } else {
        // Above the first thing that isn't a pragma
        int at = int(text.size());
        for (int i = 0; i < scan.tokens.size(); ++i) {
            if (scan.tokens[i].newLine && scan.word(i) != "pragma"_L1) {
                at = scan.tokens[i].from;
                break;
            }
        }
        const bool own = at == 0 || text[at - 1] == '\n'_L1;
        lines = (own ? ""_L1 : "\n"_L1) + lines + (more || at < text.size() ? "\n"_L1 : ""_L1);
        c.setPosition(at);
    }
    c.insertText(lines);
    return int(lines.size());
}

static QString indentation(const QString &text, qsizetype position)
{
    const qsizetype begin = position <= 0 ? 0 : text.lastIndexOf('\n'_L1, position - 1) + 1;
    qsizetype n = begin;
    while (n < text.size() && (text[n] == ' '_L1 || text[n] == '\t'_L1))
        ++n;
    return text.sliced(begin, n - begin);
}

// The names in the code that are taken in the file get a number.
static void rename(QString *code, const Scan &scan, int object)
{
    QSet<QString> taken;
    for (const Scan::Block &b : scan.blocks)
        taken << b.id;
    static const QRegularExpression id(R"(\bid: (\w+))"), member(R"(^(?:property [\w<>.]+|function|signal) (\w+))");
    QStringList names;
    for (const auto &m : id.globalMatch(*code))
        names << m.captured(1);
    if (const auto m = member.match(*code); m.hasMatch()) {
        const TypeInfo own = object < 0 ? TypeInfo() : scan.blocks[object].own;
        const QStringList has = own.properties.keys() + own.methods.keys() + own.signals_.keys();
        int i = 2;
        while (has.contains(m.captured(1) + QString::number(i)))
            ++i;
        if (has.contains(m.captured(1)))
            code->insert(m.capturedEnd(1), QString::number(i));
    }
    for (const QString &n : std::as_const(names)) {
        if (!taken.contains(n))
            continue;
        int i = 2;
        while (taken.contains(n + QString::number(i)) || names.contains(n + QString::number(i)))
            ++i;
        // Not in texts, and not the property of the same name of something else
        code->replace(QRegularExpression("(?<![\\w.\"])"_L1 + n + "\\b(?![\"])(?!:)"_L1), n + QString::number(i));
    }
}

int insertCode(QTextDocument *d, const QString &text, int position, QString code, const QStringList &modules)
{
    const Scan scan(text);
    const int root = scan.root();
    int from = int(text.size()), to = from, object = -1;
    QString before, after, space;
    if (root < 0) {
        from = to = int(text.trimmed().isEmpty() ? 0 : text.size());
        before = from == 0 ? ""_L1 : text.endsWith("\n\n"_L1) ? ""_L1 : text.endsWith('\n'_L1) ? "\n"_L1 : "\n\n"_L1;
        after = u"\n"_s;
        if (from == 0)
            to = int(text.size());
    } else {
        const Scan::Block &r = scan.blocks[root];
        const int open = scan.tokens[r.token].to, close = r.end < 0 ? int(text.size()) : scan.tokens[r.end].from;
        // From the cursor on, the first end of a line where the object could have another member
        int p = position < open || position > close ? close : position;
        while (p < close) {
            const qsizetype b = p == 0 ? 0 : text.lastIndexOf('\n'_L1, p - 1) + 1;
            qsizetype e = text.indexOf('\n'_L1, p);
            e = e < 0 ? text.size() : e;
            if (e >= close)
                break;
            const int in = scan.blockAt(int(e)), last = scan.tokenBefore(int(e));
            const bool empty = QStringView(text).sliced(b, e - b).trimmed().isEmpty();
            // Whether the next line begins something new
            const bool ends = last + 1 >= scan.tokens.size() || scan.statement(last + 1, scan.blockAt(scan.tokens[last + 1].from)) == last + 1
                || QStringView(u"}])").contains(scan.word(last + 1)[0]);
            if (scan.blocks[in].kind == Scan::Block::Object && ends && !(scan.quiet(int(e)) && !QStringView(text).sliced(b, e - b).contains("//"_L1))) {
                object = in;
                from = int(empty ? b : e);
                to = int(e);
                before = empty ? ""_L1 : "\n"_L1;
                break;
            }
            p = int(e) + 1;
        }
        if (object < 0) { // the end of the outermost object
            object = root;
            from = to = close;
            const qsizetype b = close == 0 ? 0 : text.lastIndexOf('\n'_L1, close - 1) + 1;
            if (r.end >= 0 && QStringView(text).sliced(b, close - b).trimmed().isEmpty()) {
                from = to = int(b);
                after = u"\n"_s;
            } else {
                before = u"\n"_s;
                after = r.end < 0 ? QString() : '\n'_L1 + indentation(text, open);
            }
        }
        space = indentation(text, scan.tokens[scan.blocks[object].token].from) + "    "_L1;
    }
    rename(&code, scan, object);
    QStringList lines = code.split('\n'_L1);
    for (QString &l : lines)
        if (!l.isEmpty())
            l.prepend(space);
    code = lines.join('\n'_L1);

    QTextCursor c(d);
    c.beginEditBlock();
    c.setPosition(from);
    c.setPosition(to, QTextCursor::KeepAnchor);
    c.insertText(before + code + after);
    const int end = from + int(before.size() + code.size());
    // The imports are above it, so they go in last.
    const int more = insertImports(d, root < 0 && text.trimmed().isEmpty() ? QString() : text, modules, true);
    c.endEditBlock();
    return end + more;
}
