// SPDX-License-Identifier: GPL-3.0-or-later
#include "cpp.h"
#include "edits.h"
#include "scan.h"

#include <QRegularExpression>
#include <QSet>

#include <functional>

using namespace Qt::StringLiterals;

bool isHeader(const QString &path)
{
    const QString s = path.section('.'_L1, -1).toLower();
    return s == "h"_L1 || s == "hpp"_L1 || s == "hh"_L1 || s == "hxx"_L1;
}

bool isCpp(const QString &path)
{
    const QString s = path.section('.'_L1, -1).toLower();
    return s == "cpp"_L1 || s == "cc"_L1 || s == "cxx"_L1 || isHeader(path);
}

namespace {

class Reader
{
public:
    explicit Reader(const QString &text) : s(text, Scan::Cpp), n(int(s.tokens.size())) { pair(); }

    CppFile read()
    {
        CppFile f;
        static const QRegularExpression include(R"x(^[ \t]*#[ \t]*include[ \t]*(?:"([^"\n]+)"|<([^>\n]+)>))x"_L1, QRegularExpression::MultilineOption);
        for (const auto &[from, to] : s.directives)
            if (const auto m = include.matchView(QStringView(s.text).sliced(from, qMin(to, int(s.text.size())) - from)); m.hasMatch())
                (m.hasCaptured(1) ? f.near : f.far) << m.captured(m.hasCaptured(1) ? 1 : 2);
        for (int i = 0; i < n; ++i) {
            const QStringView w = s.word(i);
            if (w.startsWith("QTEST_"_L1) || (w == "main"_L1 && is(i + 1, "("_L1) && i > 0 && word(i - 1) && s.in(i) == 0))
                f.program = true;
            if (w == "roleNames"_L1)
                roleNames(i, &f);
            if (w == "namespace"_L1 || ((w == "class"_L1 || w == "struct"_L1) && !is(i - 1, "enum"_L1) && !is(i - 1, "friend"_L1) && !is(i - 1, "<"_L1) && !is(i - 1, ","_L1)))
                if (CppClass c = head(i); body >= 0) {
                    inside(&c, w == "struct"_L1);
                    if (w != "namespace"_L1 || c.meta)
                        f.classes << c;
                }
        }
        f.whole = Edits::whole(s);
        for (const CppClass &c : std::as_const(f.classes))
            f.meta = f.meta || c.meta;
        for (CppClass &c : f.classes)
            c.roles = f.roles.value(c.name);
        return f;
    }

private:
    const Scan s;
    const int n;
    QList<int> other; // of a bracket, the one that belongs to it; the end if there is none
    int body = -1; // of the last head()

    void pair()
    {
        other.fill(n, n);
        for (const Scan::Block &b : s.blocks)
            if (b.token >= 0 && b.end >= 0)
                other[b.token] = b.end;
    }
    bool is(int i, QLatin1StringView w) const { return i >= 0 && i < n && s.tokens[i].kind != Scan::Token::String && s.word(i) == w; }
    bool word(int i) const { return i >= 0 && i < n && s.tokens[i].kind == Scan::Token::Word; }
    bool opens(int i) const { return is(i, "("_L1) || is(i, "{"_L1) || is(i, "["_L1); }
    QString string(int i) const { return s.word(i).toString(); }

    // The tokens as text, with a space only where two words meet
    QString text(int from, int to) const
    {
        QString r;
        for (int i = from; i < qMin(to, n); ++i) {
            if (i > from && word(i) && (word(i - 1) || is(i - 1, ">"_L1) || is(i - 1, "*"_L1) || is(i - 1, "&"_L1)))
                r += ' '_L1;
            r += s.word(i);
        }
        return r;
    }

    CppClass head(int i)
    {
        CppClass c;
        body = -1;
        int k = i + 1;
        for (; k < n && !is(k, "{"_L1) && !is(k, ";"_L1) && !is(k, ":"_L1) && !is(k, ")"_L1) && !is(k, "="_L1); ++k) {
            if (opens(k)) { // alignas(8), [[nodiscard]]
                k = other[k];
            } else if (word(k) && !is(k, "final"_L1)) { // after EXPORT macros; the last of A::B
                c.name = string(k);
                c.at = s.tokens[k].from;
            }
        }
        if (c.name.isEmpty())
            return c;
        // : public QObject, private Ui::Form<X>
        if (is(k, ":"_L1) && !is(k + 1, ":"_L1)) {
            int depth = 0;
            QString base;
            for (++k; k < n && !is(k, "{"_L1) && !is(k, ";"_L1); ++k) {
                depth += is(k, "<"_L1) - is(k, ">"_L1);
                if (is(k, ","_L1) && depth == 0) {
                    c.bases << base;
                    base.clear();
                } else if (!is(k, "public"_L1) && !is(k, "protected"_L1) && !is(k, "private"_L1) && !is(k, "virtual"_L1)) {
                    base += s.word(k);
                }
            }
            c.bases << base;
        }
        if (is(k, "{"_L1))
            body = k;
        return c;
    }

    void inside(CppClass *c, bool open)
    {
        enum { Hidden, Public, Slots, Signals } part = open ? Public : Hidden;
        const int end = other[body];
        QMap<QString, QString> values; // of the variables
        QSet<QString> shown; // enums
        QMap<QString, QStringList> enums;
        const auto invoked = [&](int i) { return is(i + 1, "("_L1) ? other[i + 1] : i; }; // may lead beyond the end
        for (int i = body + 1; i < end; ++i) {
            const QStringView w = s.word(i);
            if (!word(i)) {
                if (opens(i))
                    i = other[i];
                continue;
            }
            if (w == "Q_OBJECT"_L1 || w == "Q_GADGET"_L1 || w == "Q_NAMESPACE"_L1) {
                c->meta = true;
                c->creatable = c->creatable && w == "Q_OBJECT"_L1;
            } else if (w == "QML_ELEMENT"_L1) {
                c->qml = c->name;
            } else if (w == "QML_NAMED_ELEMENT"_L1) {
                c->qml = is(i + 1, "("_L1) ? text(i + 2, other[i + 1]) : QString();
                i = invoked(i);
            } else if (w == "QML_SINGLETON"_L1) {
                c->singleton = true;
            } else if (w == "QML_UNCREATABLE"_L1) {
                c->creatable = false;
                i = invoked(i);
            } else if (w == "Q_ENUM"_L1 || w == "Q_FLAG"_L1 || w == "Q_ENUM_NS"_L1 || w == "Q_FLAG_NS"_L1) {
                if (is(i + 1, "("_L1))
                    shown << text(i + 2, other[i + 1]);
                i = invoked(i);
            } else if (w == "Q_PROPERTY"_L1 && is(i + 1, "("_L1)) {
                property(c, i + 2, qMin(other[i + 1], end));
                i = other[i + 1];
            } else if (w == "Q_CLASSINFO"_L1 && is(i + 1, "("_L1)) {
                if (i + 4 < end && string(i + 2) == "\"DefaultProperty\""_L1)
                    c->children = string(i + 4).remove('"'_L1);
                i = other[i + 1];
            } else if (w.startsWith("Q_"_L1) && w != "Q_INVOKABLE"_L1 && w != "Q_SIGNALS"_L1 && w != "Q_SLOTS"_L1 && w != "Q_SCRIPTABLE"_L1 && w != "Q_REVISION"_L1 && w != "Q_SIGNAL"_L1 && w != "Q_SLOT"_L1) {
                i = invoked(i); // Q_DISABLE_COPY(X), Q_CLASSINFO(...)
            } else if (w.startsWith("QML_"_L1)) {
                i = invoked(i);
            } else if ((w == "public"_L1 || w == "private"_L1 || w == "protected"_L1) && (is(i + 1, ":"_L1) || is(i + 2, ":"_L1))) {
                const bool wide = !is(i + 1, ":"_L1);
                part = w != "public"_L1 ? Hidden : wide ? Slots : Public;
                i += 1 + wide;
            } else if ((w == "signals"_L1 || w == "Q_SIGNALS"_L1) && is(i + 1, ":"_L1)) {
                part = Signals;
                ++i;
            } else if (w == "enum"_L1) {
                int k = i + 1;
                QString name;
                for (; k < end && !is(k, "{"_L1) && !is(k, ";"_L1); ++k)
                    if (word(k) && !is(k, "class"_L1) && !is(k, "struct"_L1) && name.isEmpty())
                        name = string(k);
                if (is(k, "{"_L1)) {
                    enums[name] = enumerators(k);
                    k = other[k];
                }
                while (k < end && !is(k, ";"_L1))
                    ++k;
                i = k;
            } else {
                i = statement(c, i, end, part == Signals, part == Slots, &values);
            }
        }
        for (const QString &e : std::as_const(shown))
            if (enums.contains(e))
                c->enums[e] = enums[e];
        for (CppClass::Property &p : c->properties) {
            const QString up = p.name.isEmpty() ? QString() : p.name[0].toUpper() + p.name.sliced(1);
            for (const QString &v : {p.member, "m_"_L1 + p.name, "m"_L1 + up, p.name + '_'_L1, '_'_L1 + p.name})
                if (p.value.isEmpty() && !v.isEmpty())
                    p.value = values.value(v);
            // A value of an enum of its own
            for (const QStringList &e : std::as_const(c->enums))
                for (const QString &v : e)
                    if (!p.value.isEmpty() && v.section(" = "_L1, 0, 0) == p.value.section("::"_L1, -1) && !c->qml.isEmpty())
                        p.value = c->qml + '.'_L1 + v.section(" = "_L1, 0, 0);
            static const QRegularExpression good(R"(^(?:-?[0-9.]+(?:e-?[0-9]+)?|0x[0-9a-fA-F]+|true|false|".*"|\[.*\]|[A-Z]\w*\.[A-Z]\w*)$)"_L1);
            if (!good.match(p.value).hasMatch())
                p.value.clear();
        }
    }

    QStringList enumerators(int open) const
    {
        QStringList r;
        const int end = other[open];
        for (int i = open + 1; i < end; ++i) {
            if (!word(i))
                continue;
            QString v = string(i);
            const int from = i + 2;
            int to = i + 1;
            for (; to < end && !is(to, ","_L1); ++to)
                if (opens(to))
                    to = other[to];
            to = qMin(to, end);
            if (is(i + 1, "="_L1)) {
                bool number = false;
                const QString t = text(from, to);
                const int value = t.toInt(&number, 0);
                // QML has only numbers there. Others count on from what they'd be
                if (number)
                    v += " = "_L1 + QString::number(value);
            }
            r << v;
            i = to;
        }
        return r;
    }

    void property(CppClass *c, int from, int to)
    {
        static const QSet<QString> keys{u"READ"_s, u"WRITE"_s, u"MEMBER"_s, u"NOTIFY"_s, u"RESET"_s, u"CONSTANT"_s, u"FINAL"_s, u"REQUIRED"_s, u"BINDABLE"_s, u"REVISION"_s,
                                        u"DESIGNABLE"_s, u"SCRIPTABLE"_s, u"STORED"_s, u"USER"_s};
        int k = from;
        while (k < to && !(word(k) && keys.contains(string(k))))
            ++k;
        if (k - 1 <= from || !word(k - 1))
            return;
        CppClass::Property p;
        p.name = string(k - 1);
        p.type = text(from, k - 1);
        p.at = s.tokens[k - 1].from;
        p.readOnly = true;
        for (; k < to; ++k) {
            if (is(k, "WRITE"_L1) || is(k, "MEMBER"_L1)) {
                (is(k, "WRITE"_L1) ? p.write : p.member) = word(k + 1) ? string(k + 1) : QString();
                p.readOnly = false;
            } else if (is(k, "CONSTANT"_L1)) {
                p.constant = true;
            }
        }
        if (p.constant)
            p.readOnly = true;
        c->properties << p;
    }

    // A function or a variable. Returns where it ends.
    int statement(CppClass *c, int from, int end, bool isSignal, bool isSlot, QMap<QString, QString> *values)
    {
        int name = -1; // of a function
        int assign = -1, last = -1;
        int depth = 0;
        int i = from;
        bool invokable = isSignal || isSlot;
        for (; i < end; ++i) {
            if (is(i, ";"_L1))
                break;
            if (is(i, "Q_INVOKABLE"_L1) || is(i, "Q_SLOT"_L1))
                invokable = true;
            if (is(i, "Q_SIGNAL"_L1))
                isSignal = invokable = true;
            if (is(i, "Q_REVISION"_L1) && is(i + 1, "("_L1)) {
                i = other[i + 1];
                continue;
            }
            depth += name < 0 ? is(i, "<"_L1) - is(i, ">"_L1) : 0;
            if (is(i, "="_L1) && assign < 0)
                assign = i;
            if (is(i, "("_L1)) {
                if (name < 0 && assign < 0 && depth <= 0 && word(i - 1))
                    name = i - 1;
                i = other[i];
                continue;
            }
            if (is(i, "{"_L1)) {
                if (name < 0 && assign < 0) { // int a{3};
                    assign = i - 1;
                } else if (name >= 0) { // the function's body, or a value in what a constructor sets
                    const bool sets = word(i - 1) && !is(i - 1, "const"_L1) && !is(i - 1, "override"_L1) && !is(i - 1, "final"_L1) && !is(i - 1, "noexcept"_L1);
                    i = other[i];
                    if (!sets)
                        break;
                    continue;
                }
                i = other[i];
                continue;
            }
            if (is(i, "["_L1)) {
                i = other[i];
                continue;
            }
            if (word(i) && assign < 0)
                last = i;
        }
        i = qMin(i, end); // a bracket that has no other one leads beyond it
        if (name >= 0) {
            if (invokable && name > from && string(name) != c->name) {
                CppClass::Member m;
                m.name = string(name);
                m.at = s.tokens[name].from;
                int t = from;
                static const QSet<QString> words{u"Q_INVOKABLE"_s, u"Q_SLOT"_s, u"Q_SIGNAL"_s, u"Q_SCRIPTABLE"_s, u"virtual"_s, u"static"_s, u"inline"_s, u"constexpr"_s, u"explicit"_s, u"const"_s};
                while (t < name && (words.contains(string(t)) || is(t, "["_L1) || is(t, "Q_REVISION"_L1)))
                    t = is(t, "["_L1) ? other[t] + 1 : is(t, "Q_REVISION"_L1) && is(t + 1, "("_L1) ? other[t + 1] + 1 : t + 1;
                m.type = text(t, name);
                arguments(&m, name + 1);
                (isSignal ? c->signals_ : c->methods) << m;
            }
        } else if (last > from) {
            const int first = assign >= last ? assign + 1 : last + 1;
            if (assign >= 0 && first < i)
                (*values)[string(last)] = value(first, i);
        }
        return i;
    }

    void arguments(CppClass::Member *m, int open) const
    {
        const int end = other[open];
        int depth = 0, from = open + 1;
        for (int i = from; i <= end; ++i) {
            if (i < end) {
                depth += is(i, "<"_L1) - is(i, ">"_L1);
                if (opens(i)) {
                    i = other[i];
                    continue;
                }
                if (!is(i, ","_L1) || depth > 0)
                    continue;
            }
            int to = i;
            for (int k = from; k < i; ++k)
                if (is(k, "="_L1)) {
                    to = k;
                    break;
                }
            if (to > from && !(to - from == 1 && is(from, "void"_L1))) {
                static const QSet<QString> notNames{u"int"_s, u"char"_s, u"long"_s, u"short"_s, u"double"_s, u"float"_s, u"bool"_s, u"const"_s, u"unsigned"_s, u"auto"_s};
                int words = 0;
                for (int k = from; k < to; ++k)
                    words += word(k) && !is(k, "const"_L1) && !is(k - 1, ":"_L1);
                const bool named = word(to - 1) && words > 1 && !notNames.contains(string(to - 1)) && !is(to - 2, ":"_L1);
                m->arguments << (named ? string(to - 1) : "arg"_L1 + QString::number(m->arguments.size() + 1));
                m->types << text(from, named ? to - 1 : to);
            }
            from = i + 1;
        }
    }

    // A value as QML has it, if it's a plain one
    QString value(int from, int to) const
    {
        while (from < to && (is(from, "="_L1) || is(from, "{"_L1)) && !(is(from, "{"_L1) && !is(from - 1, "="_L1) && to - from > 3))
            ++from;
        while (to > from && is(to - 1, "}"_L1) && !is(from - 1, "="_L1))
            --to;
        QStringList strings;
        bool list = false, only = true;
        for (int i = from; i < to; ++i) {
            if (s.tokens[i].kind == Scan::Token::String)
                strings << quoted(i);
            else if (is(i, ","_L1) || is(i, "{"_L1))
                list = true;
            else if (s.tokens[i].kind == Scan::Token::Number)
                only = false;
        }
        if (!strings.isEmpty() && only)
            return list || is(from - 1, "{"_L1) ? strings.size() == 1 && !list ? strings[0] : '['_L1 + strings.join(", "_L1) + ']'_L1 : strings[0];
        QString t = text(from, to);
        static const QRegularExpression tail("(?<=[0-9.])[fFlLuU]+$"_L1);
        if (!t.startsWith("0x"_L1))
            t.remove(tail);
        return t.remove('\''_L1);
    }
    QString quoted(int i) const
    {
        const QString t = string(i);
        const qsizetype a = t.indexOf('"'_L1), b = t.lastIndexOf('"'_L1);
        if (a > 0 && t[a - 1] == 'R'_L1) // raw: too odd for a first value
            return u"\"\""_s;
        return b > a ? t.sliced(a, b - a + 1) : u"\"\""_s;
    }

    void roleNames(int i, CppFile *f) const
    {
        int k = i + 1;
        while (k < n && !is(k, "{"_L1) && !is(k, ";"_L1))
            ++k;
        if (!is(k, "{"_L1))
            return;
        QString in;
        if (is(i - 1, ":"_L1) && word(i - 3)) {
            in = string(i - 3);
        } else {
            for (int b = s.in(i); b > 0 && in.isEmpty(); b = s.blocks[b].parent)
                for (int t = s.blocks[b].token - 1; t >= 0 && !is(t, ";"_L1) && !is(t, "}"_L1); --t)
                    if (is(t, "class"_L1) || is(t, "struct"_L1)) {
                        for (int w = t + 1; w < s.blocks[b].token && !is(w, ":"_L1); ++w)
                            if (word(w) && !is(w, "final"_L1))
                                in = string(w);
                        break;
                    }
        }
        QStringList r;
        for (int t = k; t < other[k]; ++t)
            if (s.tokens[t].kind == Scan::Token::String)
                if (const QString q = quoted(t); q.size() > 2)
                    r << q.sliced(1, q.size() - 2);
        if (!in.isEmpty() && !r.isEmpty())
            f->roles[in] = r;
    }
};

} // namespace

CppFile CppFile::read(const QString &text) { return Reader(text).read(); }

QString qmlType(const QString &cpp)
{
    QString t = cpp;
    static const QRegularExpression noise("\\bconst\\b|&|\\bstd::(?=size_t)|\\bunsigned\\b|\\bsigned\\b"_L1);
    t = t.remove(noise).simplified();
    static const QMap<QString, QString> types{
        {u"QString"_s, u"string"_s}, {u"QByteArray"_s, u"string"_s}, {u"QStringView"_s, u"string"_s}, {u"QChar"_s, u"string"_s},
        {u"int"_s, u"int"_s}, {u""_s, u"int"_s}, {u"short"_s, u"int"_s}, {u"char"_s, u"int"_s}, {u"uint"_s, u"int"_s}, {u"ushort"_s, u"int"_s}, {u"uchar"_s, u"int"_s},
        {u"qint8"_s, u"int"_s}, {u"quint8"_s, u"int"_s}, {u"qint16"_s, u"int"_s}, {u"quint16"_s, u"int"_s}, {u"qint32"_s, u"int"_s}, {u"quint32"_s, u"int"_s},
        {u"qint64"_s, u"real"_s}, {u"quint64"_s, u"real"_s}, {u"qlonglong"_s, u"real"_s}, {u"qulonglong"_s, u"real"_s}, {u"long"_s, u"real"_s}, {u"long long"_s, u"real"_s},
        {u"size_t"_s, u"real"_s}, {u"qsizetype"_s, u"real"_s}, {u"double"_s, u"real"_s}, {u"float"_s, u"real"_s}, {u"qreal"_s, u"real"_s},
        {u"bool"_s, u"bool"_s}, {u"QUrl"_s, u"url"_s}, {u"QColor"_s, u"color"_s}, {u"QFont"_s, u"font"_s},
        {u"QDateTime"_s, u"date"_s}, {u"QDate"_s, u"date"_s}, {u"QTime"_s, u"date"_s},
        {u"QPoint"_s, u"point"_s}, {u"QPointF"_s, u"point"_s}, {u"QSize"_s, u"size"_s}, {u"QSizeF"_s, u"size"_s}, {u"QRect"_s, u"rect"_s}, {u"QRectF"_s, u"rect"_s},
        {u"void"_s, u"void"_s}, {u"QObject*"_s, u"QtObject"_s}, {u"QObject *"_s, u"QtObject"_s}, {u"QQuickItem*"_s, u"Item"_s}, {u"QQuickItem *"_s, u"Item"_s}};
    return types.value(t, u"var"_s);
}

// ---- the classes together

CppTypes::CppTypes(const QList<CppClass> &all) : m_all(all)
{
    // What a class of one's own hands down, from the top
    QSet<QString> done;
    std::function<void(CppClass &, int)> complete = [&](CppClass &c, int depth) {
        if (done.contains(c.name) || depth > 20)
            return;
        done << c.name;
        for (const QString &b : QStringList(c.bases))
            for (CppClass &o : m_all) {
                if (o.name != b.section("::"_L1, -1) || &o == &c)
                    continue;
                complete(o, depth + 1);
                const auto add = [](auto *to, const auto &from) {
                    for (const auto &m : from)
                        if (!std::any_of(to->cbegin(), to->cend(), [&](const auto &t) { return t.name == m.name; }))
                            *to << m;
                };
                add(&c.properties, o.properties);
                add(&c.methods, o.methods);
                add(&c.signals_, o.signals_);
                for (auto e = o.enums.cbegin(); e != o.enums.cend(); ++e)
                    if (!c.enums.contains(e.key()))
                        c.enums[e.key()] = e.value();
                if (c.roles.isEmpty())
                    c.roles = o.roles;
                if (c.children.isEmpty())
                    c.children = o.children;
            }
    };
    for (CppClass &c : m_all)
        complete(c, 0);
}

const CppClass *CppTypes::find(const QString &qml) const
{
    for (const CppClass &c : m_all)
        if (!qml.isEmpty() && c.qml == qml)
            return &c;
    return nullptr;
}

const CppClass *CppTypes::byName(const QString &cpp) const
{
    for (const CppClass &c : m_all)
        if (c.name == cpp)
            return &c;
    return nullptr;
}

QString CppTypes::kind(const CppClass &c) const
{
    const CppClass *at = &c;
    for (int i = 0; i < 20; ++i) {
        const QString b = at->bases.value(0).section("::"_L1, -1);
        const CppClass *up = byName(b);
        if (!up || up == at)
            return b;
        at = up;
    }
    return {};
}

static QString pointedAt(const QString &type)
{
    static const QRegularExpression p(R"(^(?:const )?(?:\w+::)*(\w+) ?\*$)"_L1);
    const auto m = p.match(type);
    return m.hasMatch() ? m.captured(1) : QString();
}

TypeInfo CppTypes::info(const CppClass &c) const
{
    TypeInfo t;
    const QString k = kind(c);
    t.base = k == "QObject"_L1 || k.isEmpty() || !QtTypes::get().types.contains(k) ? k.startsWith("QQuick"_L1) ? u"QQuickItem"_s : u"QObject"_s : k;
    t.singleton = c.singleton;
    t.creatable = c.creatable;
    const auto named = [this](const QString &type) {
        const QString p = pointedAt(type);
        if (const CppClass *o = p.isEmpty() ? nullptr : byName(p))
            return o->qml.isEmpty() ? "C++ "_L1 + o->name : '@'_L1 + o->qml;
        if (type.contains("List"_L1) || type.contains("Vector"_L1))
            return u"list<var>"_s;
        const QString q = qmlType(type);
        return q == "Item"_L1 ? u"QQuickItem"_s : q == "QtObject"_L1 ? u"QObject"_s : q;
    };
    for (const CppClass::Property &p : c.properties)
        t.properties[p.name] = named(p.type) + (p.readOnly ? "!"_L1 : ""_L1);
    for (const CppClass::Member &m : c.methods)
        t.methods[m.name] = m.arguments;
    for (const CppClass::Member &m : c.signals_)
        t.signals_[m.name] = m.arguments;
    for (auto e = c.enums.cbegin(); e != c.enums.cend(); ++e)
        for (const QString &v : e.value())
            t.enums[e.key()] << v.section(" = "_L1, 0, 0);
    return t;
}

static QString nothing(const QString &type, const QString &cpp)
{
    if (type == "int"_L1 || type == "real"_L1)
        return u"0"_s;
    if (type == "string"_L1 || type == "url"_L1)
        return u"\"\""_s;
    if (type == "bool"_L1)
        return u"false"_s;
    if (type == "color"_L1)
        return u"\"transparent\""_s;
    if (type == "date"_L1)
        return u"new Date()"_s;
    if (type == "point"_L1)
        return u"Qt.point(0, 0)"_s;
    if (type == "size"_L1)
        return u"Qt.size(0, 0)"_s;
    if (type == "rect"_L1)
        return u"Qt.rect(0, 0, 0, 0)"_s;
    if (cpp.contains("Map"_L1) || cpp.contains("Hash"_L1) || cpp.contains("QJsonObject"_L1))
        return u"({})"_s;
    if (cpp.contains("List"_L1) || cpp.contains("Vector"_L1) || cpp.contains("QJsonArray"_L1))
        return u"[]"_s;
    return u"null"_s;
}

QString CppTypes::standIn(const CppClass &c, QList<int> *lines) const
{
    const QString k = kind(c), name = c.qml.isEmpty() ? c.name : c.qml;
    const bool item = k.startsWith("QQuick"_L1), painted = k == "QQuickPaintedItem"_L1 || k == "QQuickRhiItem"_L1 || k == "QQuickFramebufferObject"_L1;
    const bool list = k.endsWith("Model"_L1) && k != "QItemSelectionModel"_L1;
    // JavaScript's and QML's own words can't be names there, but are fine in C++
    static const QSet<QString> taken{u"default"_s, u"delete"_s, u"function"_s, u"in"_s, u"var"_s, u"new"_s, u"this"_s, u"with"_s, u"export"_s, u"import"_s, u"typeof"_s, u"let"_s,
        u"const"_s, u"class"_s, u"enum"_s, u"extends"_s, u"super"_s, u"return"_s, u"if"_s, u"else"_s, u"for"_s, u"while"_s, u"do"_s, u"switch"_s, u"case"_s, u"break"_s, u"try"_s, u"catch"_s,
        u"throw"_s, u"void"_s, u"null"_s, u"true"_s, u"false"_s, u"id"_s, u"objectName"_s, u"parent"_s};
    static const QSet<QString> ofItem{u"width"_s, u"height"_s, u"x"_s, u"y"_s, u"z"_s, u"visible"_s, u"enabled"_s, u"opacity"_s, u"scale"_s, u"rotation"_s, u"clip"_s, u"focus"_s, u"state"_s,
        u"implicitWidth"_s, u"implicitHeight"_s, u"antialiasing"_s, u"smooth"_s, u"fillColor"_s, u"children"_s, u"data"_s, u"resources"_s, u"states"_s, u"transitions"_s, u"anchors"_s, u"layer"_s, u"baselineOffset"_s};
    static const QSet<QString> ofList{u"count"_s, u"append"_s, u"clear"_s, u"get"_s, u"insert"_s, u"move"_s, u"remove"_s, u"set"_s, u"setProperty"_s, u"sync"_s, u"dynamicRoles"_s, u"agent"_s};
    QString r;
    QList<int> from;
    const auto add = [&](const QString &line, int at = 0) {
        r += line + '\n'_L1;
        from << at;
    };
    if (c.singleton)
        add(u"pragma Singleton"_s);
    add(u"import QtQuick"_s);
    add((list ? u"ListModel"_s : item ? u"Item"_s : u"QtObject"_s) + " {"_L1, c.at);
    add(u"    id: standIn"_s);
    for (auto e = c.enums.cbegin(); e != c.enums.cend(); ++e) {
        QStringList good;
        for (const QString &v : e.value())
            if (v[0].isUpper())
                good << v;
        if (!good.isEmpty() && e.key()[0].isUpper())
            add("    enum "_L1 + e.key() + " { "_L1 + good.join(", "_L1) + " }"_L1);
    }
    QSet<QString> names = taken;
    if (item)
        names += ofItem;
    if (list)
        names += ofList;
    QMap<QString, QString> writes; // the function that sets it
    QStringList mine;
    for (const CppClass::Property &p : c.properties) {
        if (names.contains(p.name) || p.name.isEmpty() || p.name[0].isUpper())
            continue;
        names << p.name;
        mine << p.name;
        if (!p.write.isEmpty())
            writes[p.write] = p.name;
        QString type = qmlType(p.type), value = p.value;
        const CppClass *own = byName(pointedAt(p.type));
        if (type == "QtObject"_L1 || type == "Item"_L1)
            type = u"var"_s;
        // An object it always has. Not one of a kind that has this one in turn
        if (own && p.constant && own->meta && own != &c && !std::any_of(own->properties.cbegin(), own->properties.cend(), [](const auto &o) { return o.constant && !pointedAt(o.type).isEmpty(); }))
            value = (own->qml.isEmpty() ? own->name : own->qml) + " {}"_L1;
        else if (value.isEmpty() || (type == "font"_L1))
            value = nothing(type, p.type);
        const bool items = p.type.contains("QQmlListProperty"_L1);
        if (items)
            type = u"list<QtObject>"_s, value = u"[]"_s;
        if (c.singleton && !c.qml.isEmpty() && value.startsWith(c.qml + '.'_L1))
            value = nothing(u"int"_s, {}); // it isn't there yet while it's being made
        add((p.name == c.children && items ? "    default property "_L1 : "    property "_L1) + type + ' '_L1 + p.name + (type == "font"_L1 ? QString() : ": "_L1 + value), p.at);
    }
    for (const CppClass::Member &m : c.signals_) {
        if (names.contains(m.name) || (m.name.endsWith("Changed"_L1) && mine.contains(m.name.chopped(7))))
            continue; // QML makes those itself
        if (m.name.endsWith("Changed"_L1) && (names.contains(m.name.chopped(7))))
            continue;
        names << m.name;
        QStringList a;
        for (qsizetype i = 0; i < m.arguments.size(); ++i) {
            const QString t = qmlType(m.types[i]);
            a << (t == "Item"_L1 || t == "QtObject"_L1 || t == "void"_L1 ? u"var"_s : t) + ' '_L1 + (taken.contains(m.arguments[i]) ? '_'_L1 + m.arguments[i] : m.arguments[i]);
        }
        add("    signal "_L1 + m.name + '('_L1 + a.join(", "_L1) + ')'_L1, m.at);
    }
    for (const CppClass::Member &m : c.methods) {
        if (names.contains(m.name) || m.name[0].isUpper())
            continue;
        names << m.name;
        QStringList a;
        for (const QString &n : m.arguments)
            a << (taken.contains(n) || n == "standIn"_L1 ? '_'_L1 + n : n);
        QString body;
        if (writes.contains(m.name) && a.size() == 1) {
            body = "standIn."_L1 + writes[m.name] + " = "_L1 + a[0];
        } else {
            const QString t = qmlType(m.type);
            body = "console.info(\""_L1 + name + '.'_L1 + m.name + "() is C++ that isn't built here, so nothing happens\")"_L1;
            if (t != "void"_L1)
                body += "; return "_L1 + nothing(t, m.type);
        }
        add("    function "_L1 + m.name + '('_L1 + a.join(", "_L1) + ") { "_L1 + body + " }"_L1, m.at);
    }
    if (list && !c.roles.isEmpty()) {
        // Something to see: three rows with the names of the roles
        QStringList o;
        for (const QString &role : c.roles)
            o << '"'_L1 + role + "\": \""_L1 + role + " \" + i"_L1;
        add("    Component.onCompleted: { for (let i = 1; i <= 3; ++i) append({ "_L1 + o.join(", "_L1) + " }) }"_L1, c.at);
    } else if (painted) {
        add("    Rectangle { anchors.fill: parent; color: \"transparent\"; border.color: \"#808080\"; Text { anchors.centerIn: parent; text: \""_L1 + name + "\"; color: \"#808080\" } }"_L1, c.at);
    }
    add(u"}"_s);
    if (lines)
        *lines = from;
    return r;
}
