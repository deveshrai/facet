// SPDX-License-Identifier: GPL-3.0-or-later
#include "members.h"
#include "edits.h"

#include <QCoreApplication>
#include <QRegularExpression>
#include <QSet>
#include <QTextCursor>
#include <QTextDocument>

using namespace Qt::StringLiterals;

static QString tr(const char *s) { return QCoreApplication::translate("Members", s); }

static QString plain(const QTextDocument *d) { return d->toRawText().replace(QChar::ParagraphSeparator, '\n'_L1); }

Members::Member Members::read(Kind kind, const QString &written)
{
    Member m;
    m.kind = kind;
    QString t = written.trimmed();
    while (t.endsWith(';'_L1))
        t = t.chopped(1).trimmed();
    static const QRegularExpression words("\\b(Q_INVOKABLE|virtual|static|inline)\\s+"_L1);
    t.remove(words);
    if (kind == Property) {
        static const QRegularExpression property(R"(^(.+?[\s*&>])(\w+)\s*(?:=\s*(.+)|\{(.*)\})?$)"_L1);
        const auto p = property.match(t);
        m.type = p.captured(1).simplified();
        m.name = p.captured(2);
        m.value = p.captured(3).isEmpty() ? p.captured(4).trimmed() : p.captured(3).trimmed();
        if (!p.hasMatch())
            m.wrong = tr("Write the type and the name, such as: int count");
    } else {
        static const QRegularExpression function(R"(^(.*?)([A-Za-z_]\w*)\s*(\(.*\))\s*(const)?$)"_L1);
        const auto f = function.match(t.contains('('_L1) ? t : t + "()"_L1);
        m.type = f.captured(1).simplified();
        m.name = f.captured(2);
        m.arguments = f.captured(3);
        m.constant = f.hasCaptured(4);
        if (!f.hasMatch())
            m.wrong = kind == Signal ? tr("Write its name and what it tells, such as: finished(const QString &result)")
                                     : tr("Write it as it's declared, such as: int sum(int a, int b)");
        if (m.type.isEmpty() || kind == Signal)
            m.type = u"void"_s;
    }
    if (m.wrong.isEmpty()) {
        // As the reader of classes sees it. What that can't make out, moc couldn't either
        const QString in = kind == Property ? "Q_PROPERTY("_L1 + m.type + ' '_L1 + m.name + " READ a)"_L1
                         : (kind == Signal ? "signals: "_L1 : "public: Q_INVOKABLE "_L1) + m.type + ' '_L1 + m.name + m.arguments + ';'_L1;
        const CppFile f = CppFile::read("class A { Q_OBJECT "_L1 + in + " };"_L1);
        const bool one = f.whole && f.classes.size() == 1
            && (kind == Property ? f.classes[0].properties.size() : kind == Signal ? f.classes[0].signals_.size() : f.classes[0].methods.size()) == 1;
        static const QSet<QString> taken{u"int"_s, u"bool"_s, u"double"_s, u"float"_s, u"void"_s, u"char"_s, u"const"_s, u"class"_s, u"return"_s, u"delete"_s, u"new"_s, u"default"_s, u"signals"_s, u"slots"_s, u"emit"_s};
        if (!one || taken.contains(m.name))
            m.wrong = kind == Property ? tr("Write the type and the name, such as: int count") : tr("That can't be read as a function");
        else if (m.name[0].isUpper())
            m.wrong = tr("Pages can't use names that begin with a capital letter");
    }
    return m;
}

namespace {

// The class in its text: where its parts begin and end.
struct Body
{
    struct Part { QString kind; int label, end; }; // the end: of the last line in it
    QList<Part> parts;
    int open = -1, close = -1, macros = -1; // macros: the end of the last line with Q_OBJECT, Q_PROPERTY, ...
    QString space; // of the class
};

Body bodyOf(const QString &text, const QString &name)
{
    Body b;
    const Scan s(text, Scan::Cpp);
    const auto is = [&](int i, QLatin1StringView w) { return i >= 0 && i < s.tokens.size() && s.word(i) == w; };
    int block = -1;
    for (int k = 1; k < s.blocks.size() && block < 0; ++k) {
        if (!is(s.blocks[k].token, "{"_L1))
            continue;
        bool named = false;
        for (int t = s.blocks[k].token - 1; t >= 0 && !is(t, ";"_L1) && !is(t, "}"_L1) && !is(t, "{"_L1); --t) {
            named = named || s.word(t) == name;
            if ((is(t, "class"_L1) || is(t, "struct"_L1)) && named)
                block = k;
        }
    }
    if (block < 0 || s.blocks[block].end < 0)
        return b;
    const int first = s.blocks[block].token, last = s.blocks[block].end;
    const auto lineEnd = [&](int token) {
        const qsizetype e = text.indexOf('\n'_L1, s.tokens[token].to);
        return e < 0 || e > s.tokens[last].from ? s.tokens[token].to : int(e);
    };
    b.open = s.tokens[first].to;
    b.close = s.tokens[last].from;
    const qsizetype begin = text.lastIndexOf('\n'_L1, b.close - 1) + 1;
    for (qsizetype i = begin; i < text.size() && (text[i] == ' '_L1 || text[i] == '\t'_L1); ++i)
        b.space += text[i];
    b.macros = lineEnd(first);
    b.parts << Body::Part{u"private"_s, -1, b.macros};
    for (int t = first + 1; t < last; ++t) {
        if (s.in(t) != block)
            continue;
        const QString w = s.word(t).toString();
        const bool wide = is(t + 1, "slots"_L1) || is(t + 1, "Q_SLOTS"_L1);
        if ((w == "signals"_L1 || w == "Q_SIGNALS"_L1 || w == "public"_L1 || w == "private"_L1 || w == "protected"_L1) && is(t + 1 + wide, ":"_L1)) {
            b.parts << Body::Part{w == "Q_SIGNALS"_L1 ? u"signals"_s : wide ? w + " slots"_L1 : w, s.tokens[t].from, lineEnd(t + 1 + wide)};
            t += 1 + wide;
            continue;
        }
        if (b.parts.size() == 1 && (w == "Q_OBJECT"_L1 || w == "Q_PROPERTY"_L1 || w == "Q_CLASSINFO"_L1 || w.startsWith("QML_"_L1))) {
            int e = t;
            if (is(t + 1, "("_L1))
                while (e + 1 < last && (s.in(e + 1) != block || is(e + 1, "("_L1) || is(e + 1, ")"_L1))) {
                    ++e;
                    if (is(e, ")"_L1) && s.in(e) == block)
                        break;
                }
            b.macros = lineEnd(e);
        }
        b.parts.last().end = qMax(b.parts.last().end, lineEnd(t));
    }
    // What is further in, in the bodies of functions
    for (int t = first + 1; t < last; ++t)
        for (qsizetype p = b.parts.size() - 1; p >= 0; --p)
            if (s.tokens[t].from > b.parts[p].label && (p + 1 == b.parts.size() || s.tokens[t].from < b.parts[p + 1].label)) {
                b.parts[p].end = qMax(b.parts[p].end, lineEnd(t));
                break;
            }
    return b;
}

QString withoutDefaults(const QString &arguments) // (int a, bool b = true) -> (int a, bool b)
{
    QString r;
    int depth = 0;
    bool skip = false;
    for (qsizetype i = 0; i < arguments.size(); ++i) {
        const QChar c = arguments[i];
        depth += QStringView(u"({[<").contains(c) - QStringView(u")}]>").contains(c);
        if (depth == 1 && c == '='_L1) {
            skip = true;
            while (r.endsWith(' '_L1))
                r.chop(1);
        } else if ((depth == 1 && c == ','_L1) || (depth == 0 && i > 0)) {
            skip = false;
        }
        if (!skip)
            r += c;
    }
    return r;
}

bool byValue(const QString &type)
{
    static const QSet<QString> small{u"int"_s, u"uint"_s, u"bool"_s, u"double"_s, u"float"_s, u"qreal"_s, u"char"_s, u"long"_s, u"short"_s, u"qint64"_s, u"quint64"_s, u"qsizetype"_s, u"size_t"_s, u"QChar"_s, u"QPoint"_s, u"QPointF"_s, u"QSize"_s, u"QSizeF"_s};
    return type.endsWith('*'_L1) || type.endsWith('&'_L1) || small.contains(type);
}

QString upper(const QString &s) { return s[0].toUpper() + s.sliced(1); }

} // namespace

Members::Place Members::add(QTextDocument *header, QTextDocument *code, const QString &className, const Member &m, bool set, const QStringList &headers)
{
    const QString text = plain(header);
    const Body b = bodyOf(text, className);
    if (b.open < 0)
        return {};
    const QString space = b.space + "    "_L1;
    const QString type = m.type, star = type.endsWith('*'_L1) || type.endsWith('&'_L1) ? QString() : u" "_s;
    const QString argument = byValue(type) ? type + star + m.name : "const "_L1 + type + " &"_L1 + m.name;

    struct Change { int at; QString text; };
    QList<Change> changes;
    QMap<QString, QStringList> fresh; // parts it doesn't have yet
    // At the end of the part, or in a new one above the private part
    const auto into = [&](const QString &kind, const QString &line) {
        const Body::Part *found = nullptr;
        for (const Body::Part &p : b.parts)
            if (p.kind == kind && p.label >= 0)
                found = &p;
        if (found) {
            changes << Change{found->end, '\n'_L1 + space + line};
            return;
        }
        fresh[kind] << line;
    };

    QString body; // for the .cpp
    const QString functionType = m.type + (m.type.endsWith('*'_L1) || m.type.endsWith('&'_L1) ? ""_L1 : " "_L1);
    if (m.kind == Property) {
        const QString setter = "set"_L1 + upper(m.name);
        changes << Change{b.macros, '\n'_L1 + space + "Q_PROPERTY("_L1 + type + star + m.name + " READ "_L1 + m.name + (set ? " WRITE "_L1 + setter : QString()) + " NOTIFY "_L1 + m.name + "Changed)"_L1};
        into(u"public"_s, type + star + m.name + "() const { return m_"_L1 + m.name + "; }"_L1);
        const QString inside = "    if (m_%1 == %1)\n        return;\n    m_%1 = %1;\n    emit %1Changed();\n"_L1.arg(m.name);
        if (code) {
            into(set ? u"public"_s : u"private"_s, "void "_L1 + setter + '('_L1 + argument + ");"_L1);
            body = "void "_L1 + className + "::"_L1 + setter + '('_L1 + argument + ")\n{\n"_L1 + inside + "}\n"_L1;
        } else {
            QString lines = "void "_L1 + setter + '('_L1 + argument + ")\n{\n"_L1 + inside + '}'_L1;
            into(set ? u"public"_s : u"private"_s, lines.replace('\n'_L1, '\n'_L1 + space));
        }
        into(u"signals"_s, "void "_L1 + m.name + "Changed();"_L1);
        static const QSet<QString> numbers{u"int"_s, u"uint"_s, u"double"_s, u"float"_s, u"qreal"_s, u"long"_s, u"short"_s, u"qint64"_s, u"quint64"_s, u"qsizetype"_s, u"size_t"_s};
        const QString value = !m.value.isEmpty() ? m.value : numbers.contains(type) ? u"0"_s : type == "bool"_L1 ? u"false"_s : type.endsWith('*'_L1) ? u"nullptr"_s : QString();
        into(u"private"_s, type + star + "m_"_L1 + m.name + (value.isEmpty() ? QString() : " = "_L1 + value) + ';'_L1);
    } else if (m.kind == Signal) {
        into(u"signals"_s, "void "_L1 + m.name + m.arguments + ';'_L1);
    } else {
        const QString tail = m.constant ? u" const"_s : QString();
        const QString inside = m.type == "void"_L1 ? u"    \n"_s : u"    \n    return {};\n"_s;
        if (code) {
            into(u"public"_s, "Q_INVOKABLE "_L1 + functionType + m.name + m.arguments + tail + ';'_L1);
            body = functionType + className + "::"_L1 + m.name + withoutDefaults(m.arguments) + tail + "\n{\n"_L1 + inside + "}\n"_L1;
        } else {
            QString lines = "Q_INVOKABLE "_L1 + functionType + m.name + m.arguments + tail + "\n{\n"_L1 + inside + '}'_L1;
            into(u"public"_s, lines.replace('\n'_L1, '\n'_L1 + space));
        }
    }

    for (const auto &kind : {"public"_L1, "signals"_L1, "private"_L1}) { // in this order
        if (!fresh.contains(kind))
            continue;
        int before = b.close;
        if (kind != "private"_L1)
            for (const Body::Part &p : b.parts)
                if (p.label >= 0 && (p.kind == "private"_L1 || (kind == "public"_L1 && p.kind == "signals"_L1))) {
                    before = p.label;
                    break;
                }
        const int line = int(text.lastIndexOf('\n'_L1, before - 1)) + 1;
        QString part = b.space + kind + ":\n"_L1;
        for (const QString &l : std::as_const(fresh[kind]))
            part += space + l + '\n'_L1;
        const bool last = before == b.close, gap = !text.first(line).endsWith("\n\n"_L1);
        changes << Change{line, last || gap ? '\n'_L1 + part + (last ? ""_L1 : "\n"_L1) : part + '\n'_L1};
    }
    // From the end to the beginning, so that the places stay right; at the same place in their order
    std::stable_sort(changes.begin(), changes.end(), [](const Change &x, const Change &y) { return x.at < y.at; });
    QTextCursor c(header);
    c.beginEditBlock();
    for (qsizetype i = changes.size() - 1; i >= 0; --i) {
        c.setPosition(changes[i].at);
        c.insertText(changes[i].text);
    }
    // What its types need
    static const QRegularExpression name("\\bQ[A-Z]\\w+"_L1);
    const QString used = m.type + ' '_L1 + m.arguments;
    for (const auto &q : name.globalMatch(used))
        if (headers.contains(q.captured()) && q.captured() != "QObject"_L1)
            Edits::include(header, Scan(plain(header), Scan::Cpp), q.captured());
    c.endEditBlock();
    if (code && !body.isEmpty()) {
        const QString t = plain(code);
        QTextCursor k(code);
        k.setPosition(int(t.size()));
        const QString gap = t.trimmed().isEmpty() ? QString() : t.endsWith("\n\n"_L1) ? QString() : t.endsWith('\n'_L1) ? u"\n"_s : u"\n\n"_s;
        k.insertText(gap + body);
        if (m.kind == Function)
            return {true, int(t.size() + gap.size() + body.indexOf("{\n    "_L1) + 6)};
    }
    const QString now = plain(header);
    const QString mark = m.kind == Property ? "Q_PROPERTY("_L1 + type + star + m.name + ' '_L1 : m.name + m.arguments;
    return {false, int(qMax<qsizetype>(0, now.indexOf(mark)))};
}

QString Members::use(const CppClass &c, const QString &kind, QStringList *modules)
{
    *modules = {u"QtQuick"_s};
    QString id = c.qml[0].toLower() + c.qml.sliced(1);
    static const QSet<QString> taken{u"text"_s, u"item"_s, u"parent"_s, u"data"_s, u"default"_s, u"function"_s, u"new"_s, u"switch"_s, u"case"_s, u"delete"_s, u"var"_s, u"id"_s, u"list"_s};
    if (taken.contains(id) || id == c.qml)
        id = "my"_L1 + c.qml;
    if (c.singleton) {
        for (const CppClass::Property &p : c.properties)
            if (const QString t = qmlType(p.type); t == "string"_L1 || t == "int"_L1 || t == "real"_L1)
                return "Text {\n    color: \"gray\"\n    text: "_L1 + c.qml + '.'_L1 + p.name + "\n}"_L1;
        for (const CppClass::Member &m : c.methods)
            if (m.arguments.isEmpty()) {
                *modules << u"QtQuick.Controls"_s;
                return "Button {\n    text: \""_L1 + upper(m.name) + "\"\n    onClicked: "_L1 + c.qml + '.'_L1 + m.name + "()\n}"_L1;
            }
        return "Component.onCompleted: console.log("_L1 + c.qml + ')'_L1;
    }
    if (kind.endsWith("Model"_L1) && kind != "QItemSelectionModel"_L1) {
        const QString role = c.roles.value(0, u"display"_s);
        *modules << u"QtQuick.Controls"_s;
        return "%1 {\n    id: %2\n}\nListView {\n    width: 300\n    height: 400\n    clip: true\n    model: %2\n    delegate: ItemDelegate {\n        required property string %3\n        width: ListView.view.width\n        text: %3\n    }\n}"_L1.arg(c.qml, id, role);
    }
    if (kind.startsWith("QQuick"_L1))
        return "%1 {\n    id: %2\n    width: 120\n    height: 120\n}"_L1.arg(c.qml, id);
    return "%1 {\n    id: %2\n}"_L1.arg(c.qml, id);
}
