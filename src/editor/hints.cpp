// SPDX-License-Identifier: GPL-3.0-or-later
#include "hints.h"
#include "native.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>

using namespace Qt::StringLiterals;

Hints::Hints(Native *native, QObject *parent) : QObject(parent), m_native(native) {}

Hints::~Hints()
{
    drop(m_first);
    drop(m_second);
}

void Hints::drop(QProcess *&p)
{
    if (QProcess *q = std::exchange(p, nullptr)) {
        q->disconnect();
        QObject::connect(q, &QProcess::finished, q, &QObject::deleteLater);
        q->kill();
        if (q->state() == QProcess::NotRunning)
            q->deleteLater();
    }
}

static bool letter(QChar c) { return c.isLetterOrNumber() || c == '_'_L1; }

// ---- what one can write in the class itself, for QML

static const struct { const char *name, *insert, *detail; } macros[] = {
    {"Q_OBJECT", "Q_OBJECT", "for properties and signals"},
    {"QML_ELEMENT", "QML_ELEMENT", "pages know the class"},
    {"QML_SINGLETON", "QML_SINGLETON", "there is only one"},
    {"QML_UNCREATABLE", "QML_UNCREATABLE(\"|\")", "pages can't make one"},
    {"QML_NAMED_ELEMENT", "QML_NAMED_ELEMENT(|)", "with another name"},
    {"Q_PROPERTY", "Q_PROPERTY(|)", "type name READ name NOTIFY nameChanged"},
    {"Q_INVOKABLE", "Q_INVOKABLE ", "pages can call it"},
    {"Q_ENUM", "Q_ENUM(|)", "pages know its values"},
    {"signals", "signals:", ""}, {"public slots", "public slots:", ""}, {"public", "public:", ""}, {"private", "private:", ""}, {"protected", "protected:", ""},
    {"override", "override", ""}, {"nullptr", "nullptr", ""}, {"emit", "emit ", "a signal"},
};

// ---- the compiler's answer

bool Hints::read(const QString &line, Offer *o)
{
    const bool call = line.startsWith("OVERLOAD: "_L1);
    if (!call && !line.startsWith("COMPLETION: "_L1))
        return false;
    QString rest = line.sliced(call ? 10 : 12), name, about;
    bool pattern = false, base = false;
    if (!call) {
        const qsizetype colon = rest.indexOf(" : "_L1);
        name = colon < 0 ? rest.trimmed() : rest.first(colon);
        rest = colon < 0 ? name : rest.sliced(colon + 3);
        if (const qsizetype open = name.indexOf(" ("_L1); open > 0) {
            about = name.sliced(open);
            name.truncate(open);
        }
        pattern = name == "Pattern"_L1;
        base = about.contains("InBase"_L1);
        if (about.contains("Hidden"_L1) || about.contains("Inaccessible"_L1) || about.contains("Unavailable"_L1) || name.startsWith('~'_L1) || name.startsWith("operator"_L1) || name.startsWith("__"_L1))
            return false;
        if (name.startsWith('_'_L1) && name.size() > 1 && name[1].isUpper())
            return false;
    }
    if (const qsizetype more = rest.indexOf(" : "_L1); more > 0 && !pattern)
        rest.truncate(more); // a comment
    // [#what it returns#]start(<#int seconds#>{#, <#bool now = true#>#})[# const#]
    QString type, insert, shown;
    bool first = true, arguments = false;
    int optional = 0;
    for (qsizetype i = 0; i < rest.size();) {
        const QStringView at = QStringView(rest).sliced(i);
        if (at.startsWith("[#"_L1)) {
            const qsizetype e = rest.indexOf("#]"_L1, i);
            if (e < 0)
                return false;
            if (first && shown.isEmpty())
                type = rest.sliced(i + 2, e - i - 2);
            i = e + 2;
            first = false;
        } else if (at.startsWith("<#"_L1)) {
            const qsizetype e = rest.indexOf("#>"_L1, i);
            if (e < 0)
                return false;
            shown += rest.sliced(i + 2, e - i - 2);
            if (optional == 0 && !insert.contains('|'_L1))
                insert += '|'_L1;
            arguments = true;
            i = e + 2;
        } else if (at.startsWith("{#"_L1)) {
            ++optional;
            i += 2;
        } else if (at.startsWith("#}"_L1)) {
            --optional;
            i += 2;
        } else {
            shown += rest[i];
            if (optional == 0 && !(arguments && (rest[i] == ','_L1 || rest[i] == ' '_L1) && insert.endsWith('|'_L1)))
                insert += rest[i];
            else if (optional > 0 && rest[i] == '('_L1)
                insert += u"("_s;
            ++i;
        }
    }
    if (type.contains("(anonymous"_L1) || type.contains("(unnamed"_L1))
        type.clear();
    if (call) {
        *o = {shown, type, Offer::Method, {}, {}, -500};
        return !shown.isEmpty();
    }
    if (pattern) { // void paint(QPainter *painter) override
        static const QRegularExpression function(R"(^(.*?)([~\w]+)(\(.*\).*override)$)"_L1);
        const auto m = function.match(shown);
        if (!m.hasMatch() || m.captured(2).startsWith('~'_L1))
            return false;
        *o = {m.captured(2), shown, Offer::Method, shown + ';'_L1, {}, -40};
        return true;
    }
    if (insert.contains("(|"_L1) && !insert.contains(')'_L1))
        insert += ')'_L1;
    if (insert.endsWith("()"_L1) && shown.size() > insert.size()) // only arguments that may be left out
        insert = insert.chopped(1) + "|)"_L1;
    const bool function = shown.contains('('_L1), isType = !function && type.isEmpty();
    static const QSet<QString> keywords{u"alignas"_s, u"auto"_s, u"bool"_s, u"break"_s, u"case"_s, u"catch"_s, u"char"_s, u"class"_s, u"const"_s, u"constexpr"_s, u"continue"_s, u"default"_s, u"delete"_s, u"do"_s,
        u"double"_s, u"else"_s, u"enum"_s, u"explicit"_s, u"extern"_s, u"false"_s, u"float"_s, u"for"_s, u"friend"_s, u"if"_s, u"inline"_s, u"int"_s, u"long"_s, u"mutable"_s, u"namespace"_s, u"new"_s, u"operator"_s,
        u"private"_s, u"protected"_s, u"public"_s, u"return"_s, u"short"_s, u"signed"_s, u"sizeof"_s, u"static"_s, u"struct"_s, u"switch"_s, u"template"_s, u"this"_s, u"throw"_s, u"true"_s, u"try"_s, u"typedef"_s,
        u"typename"_s, u"union"_s, u"unsigned"_s, u"using"_s, u"virtual"_s, u"void"_s, u"volatile"_s, u"while"_s, u"final"_s, u"override"_s};
    const bool word = keywords.contains(name);
    if (word)
        insert = name;
    else if (isType && insert.endsWith("::"_L1)) // the class itself, after a dot
        return false;
    QString detail = function ? shown.sliced(shown.indexOf('('_L1)) + (type.isEmpty() || type == "void"_L1 ? QString() : u" → "_s + type) : type;
    *o = {name, detail, word ? Offer::Word : function ? Offer::Method : isType ? Offer::Type : name[0].isUpper() ? Offer::Value : Offer::Property, insert, {}, base ? 30 : 10};
    return !name.isEmpty();
}

// ---- asking

QProcess *Hints::start(const QStringList &arguments, const QProcessEnvironment &e, const QString &folder)
{
    auto *p = new QProcess(this);
    p->setWorkingDirectory(folder);
    p->setProcessEnvironment(e);
    p->setStandardErrorFile(QProcess::nullDevice());
    p->start(m_compiler, arguments);
    return p;
}

// The file's beginning, as far as it's only comments and lines with #. It's compiled once and used
// again as long as it doesn't change, which is what makes this fast: Qt's headers are long.
static int beginning(const Scan &scan)
{
    const int first = scan.tokens.isEmpty() ? int(scan.text.size()) : scan.tokens.first().from;
    int end = 0, open = 0;
    bool guard = false;
    for (const auto &[from, to] : scan.directives) {
        if (from >= first)
            break;
        const QString d = scan.text.sliced(from + 1, to - from - 1).trimmed();
        if (d.startsWith("if"_L1)) {
            if (!guard && end == 0 && d.startsWith("ifndef"_L1)) {
                guard = true; // around all of it. The end of it is no loss
                continue;
            }
            ++open;
        } else if (d.startsWith("endif"_L1)) {
            --open;
        }
        if (open <= 0)
            end = qMin(to + 1, int(scan.text.size()));
    }
    return end;
}

void Hints::warm(const QString &path, const QString &text)
{
    if (!m_first && !m_second)
        ask(path, text, -1);
}

void Hints::ask(const QString &path, const QString &text, int position)
{
    Native::Syntax s;
    if (!m_native->syntax(path, &s)) {
        m_wanted.clear();
        return;
    }
    const Scan scan(text, Scan::Cpp);
    const int begin = position < 0 ? beginning(scan) : qMin(beginning(scan), int(text.lastIndexOf('\n'_L1, position)) + 1);
    QString lines = text.first(begin);
    static const QRegularExpression guard(R"(^[ \t]*#[ \t]*(ifndef[^\n]*\n[ \t]*#[ \t]*define[^\n]*|pragma[ \t]+once)$)"_L1, QRegularExpression::MultilineOption);
    lines.remove(guard);
    QString rest = text;
    for (int i = 0; i < begin; ++i) // empty lines, so that the numbers stay the same
        if (rest[i] != '\n'_L1)
            rest[i] = ' '_L1;
    const QByteArray base = QCryptographicHash::hash(s.base + '\n' + lines.toUtf8(), QCryptographicHash::Sha1).toHex().left(16);
    // Beside the file, because of what it includes by "..."
    const QString file = QFileInfo(s.file).path() + "/facet-hints-"_L1 + QFileInfo(s.file).fileName(), pre = file + ".pre.h"_L1, done = file + ".pch"_L1;
    const auto put = [](const QString &p, const QByteArray &t) {
        QFile f(p);
        return f.open(QIODevice::WriteOnly) && f.write(t) == t.size();
    };
    const QString before = text.first(qMax(0, position));
    const qsizetype line = before.count('\n'_L1) + 1, column = before.sliced(before.lastIndexOf('\n'_L1) + 1).toUtf8().size() + 1;
    m_compiler = s.compiler;
    m_folder = QFileInfo(s.file).path();
    m_environment = QProcessEnvironment::systemEnvironment();
    for (const QString &v : std::as_const(s.environment))
        m_environment.insert(v.section('='_L1, 0, 0), v.section('='_L1, 1));
    const QStringList flags = s.flags + QStringList{u"-w"_s, u"-ferror-limit=0"_s, u"-Xclang"_s, u"-fallow-pch-with-compiler-errors"_s};
    m_complete = position < 0 ? QStringList() : flags + QStringList{u"-fsyntax-only"_s, u"-include-pch"_s, done, u"-x"_s, u"c++"_s, u"-Xclang"_s,
                                     "-code-completion-at="_L1 + file + ':'_L1 + QString::number(line) + ':'_L1 + QString::number(column), file};
    if (!put(file, rest.toUtf8())) {
        m_wanted.clear();
        return;
    }
    if (m_first && m_reading == base)
        return; // complete() follows
    drop(m_first);
    if (m_base != base && QFileInfo::exists(done)) // from the last time, perhaps
        if (QFile f(done + ".of"_L1); f.open(QIODevice::ReadOnly) && f.readAll() == base)
            m_base = base;
    if (m_base == base && QFileInfo::exists(done)) {
        complete();
        return;
    }
    drop(m_second);
    m_base.clear();
    m_reading = base;
    if (!put(pre, lines.toUtf8()))
        return;
    m_first = start(flags + QStringList{u"-x"_s, u"c++-header"_s, pre, u"-o"_s, done}, m_environment, m_folder);
    QFile::remove(done + ".of"_L1);
    const auto over = [this, base, done] {
        if (!m_first)
            return;
        m_first->deleteLater();
        m_first = nullptr;
        m_base = base;
        if (QFile f(done + ".of"_L1); QFileInfo::exists(done) && f.open(QIODevice::WriteOnly))
            f.write(base);
        complete();
    };
    connect(m_first, &QProcess::finished, this, over);
    connect(m_first, &QProcess::errorOccurred, this, [over](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            over();
    });
}

void Hints::complete()
{
    if (m_complete.isEmpty())
        return;
    drop(m_second);
    m_second = start(m_complete, m_environment, m_folder);
    connect(m_second, &QProcess::finished, this, &Hints::ended);
    connect(m_second, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            ended();
    });
}

void Hints::ended()
{
    if (!m_second)
        return;
    const QString all = QString::fromUtf8(m_second->readAllStandardOutput());
    m_second->deleteLater();
    m_second = nullptr;
    m_key = std::exchange(m_wanted, {});
    m_all.clear();
    QSet<QString> seen;
    for (const QStringView l : QStringTokenizer(all, u'\n')) {
        Offer o;
        if (!read(l.toString(), &o))
            continue;
        const QString k = o.name + o.detail;
        if (!seen.contains(k))
            m_all << o;
        seen << k;
    }
    emit ready();
}

// ---- the answer

Hints::Result Hints::at(const QString &path, const QString &text, int position, bool asked)
{
    Result r;
    r.from = position;
    if (position < 0 || position > text.size())
        return r;
    int from = position;
    while (from > 0 && letter(text[from - 1]))
        --from;
    r.from = from;
    const QString written = text.sliced(from, position - from);
    if (!written.isEmpty() && written[0].isDigit())
        return r;
    const qsizetype begin = text.lastIndexOf('\n'_L1, qMax(0, position - 1)) + 1, end = text.indexOf('\n'_L1, position);
    const QString line = text.sliced(begin, position - begin), after = text.sliced(position, (end < 0 ? text.size() : end) - position);
    const auto fits = [&](const QString &name) { return name.startsWith(written, Qt::CaseInsensitive); };
    const auto finish = [&](QList<Offer> all) {
        for (Offer &o : all)
            if (!written.isEmpty() && !o.name.startsWith(written)) // other capitals
                o.rank += 40;
        std::stable_sort(all.begin(), all.end(), [](const Offer &a, const Offer &b) { return a.rank != b.rank ? a.rank < b.rank : a.name.size() != b.name.size() ? a.name.size() < b.name.size() : a.name < b.name; });
        r.offers = all.mid(0, 100);
    };

    // #include
    static const QRegularExpression include(R"x(^\s*#\s*include\s*(["<])([^">]*)$)x"_L1), hash(R"(^\s*#\s*(\w*)$)"_L1);
    if (const auto m = include.match(line); m.hasMatch()) {
        const QString start = m.captured(2);
        r.from = position - int(start.size());
        const bool own = m.captured(1) == "\""_L1;
        QList<Offer> all;
        for (const QString &h : own ? m_native->near(path) : m_native->headers())
            if (h.startsWith(start, Qt::CaseInsensitive) && !(start.isEmpty() && !own && !asked))
                all << Offer{h, {}, Offer::Module, h + (after.startsWith(own ? '"'_L1 : '>'_L1) ? ""_L1 : own ? "\""_L1 : ">"_L1), {}, h.startsWith('Q'_L1) ? 0 : 5};
        r.open = own;
        finish(all);
        return r;
    }
    if (hash.match(line).hasMatch()) {
        QList<Offer> all;
        for (const auto &w : {"include <|>"_L1, "include \"|\""_L1, "pragma once"_L1, "define "_L1, "if "_L1, "ifdef "_L1, "else"_L1, "endif"_L1})
            if (const QString n = QString(w).remove('|'_L1); fits(n))
                all << Offer{n.trimmed(), {}, Offer::Word, w, {}, int(all.size())};
        r.open = true;
        finish(all);
        return r;
    }

    const Scan scan(text, Scan::Cpp);
    if (scan.quiet(position))
        return r;
    const int before = scan.tokenBefore(from);
    for (int t = qMax(0, before); t < scan.tokens.size() && scan.tokens[t].from < position; ++t)
        if (scan.tokens[t].kind == Scan::Token::String && (scan.tokens[t].to > position || (scan.tokens[t].to == position && t > before)))
            return r;
    const auto word = [&](int i) { return i >= 0 ? scan.word(i) : QStringView(); };
    const bool touching = before >= 0 && scan.tokens[before].to == from;
    const bool member = (word(before) == "."_L1 && word(before - 1) != "."_L1) || (word(before) == ">"_L1 && word(before - 1) == "-"_L1 && scan.tokens[before - 1].to == scan.tokens[before].from);
    const bool scope = word(before) == ":"_L1 && word(before - 1) == ":"_L1;
    const bool call = written.isEmpty() && (word(before) == "("_L1 || word(before) == ","_L1);
    if (before >= 0 && scan.tokens[before].kind == Scan::Token::Number && touching)
        return r;
    r.open = (member || scope || call) && written.isEmpty() && (touching || call);
    if (written.isEmpty() && !r.open && !asked)
        return r;
    if (!asked && !member && !scope && !call && written.size() < 2)
        return r;

    const QByteArray key = QCryptographicHash::hash((path + '\n'_L1 + QString::number(from) + '\n'_L1 + QStringView(text).first(from) + '\n'_L1 + QStringView(text).sliced(position)).toUtf8(), QCryptographicHash::Sha1);
    const bool known = key == m_key;
    if (!known && key != m_wanted) {
        m_wanted = key;
        ask(path, text.first(from) + text.sliced(position), from);
    }

    // The words of this file are more likely than the thousands of others
    QHash<QString, int> words;
    for (int t = 0; t < scan.tokens.size(); ++t)
        if (scan.tokens[t].kind == Scan::Token::Word && !(scan.tokens[t].from == from))
            ++words[scan.word(t).toString()];
    QList<Offer> all;
    QSet<QString> seen;
    if (known)
        for (Offer o : std::as_const(m_all)) {
            const bool overload = o.rank == -500;
            if (overload ? !call : !fits(o.name))
                continue;
            if (call && !overload && !asked)
                continue; // only what it takes
            if (o.insert.contains('('_L1) && after.startsWith('('_L1))
                o.insert = o.name;
            if (words.contains(o.name))
                o.rank -= 30;
            seen << o.name;
            all << o;
        }
    const int block = scan.blockAt(from);
    if (!member && !scope && !call) {
        // In a class, not in one of its functions
        const auto inClass = [&] {
            for (int t = scan.blocks[block].token - 1; block > 0 && t >= 0 && word(t) != ";"_L1 && word(t) != "}"_L1 && word(t) != ")"_L1 && word(t) != "{"_L1; --t)
                if (word(t) == "class"_L1 || word(t) == "struct"_L1)
                    return true;
            return false;
        }();
        for (const auto &m : macros) {
            const QString n = QString::fromLatin1(m.name);
            const bool always = n == "override"_L1 || n == "nullptr"_L1 || n == "emit"_L1;
            if (fits(n) && (always ? !inClass || n == "override"_L1 : inClass)) {
                all.removeIf([&](const Offer &o) { return o.name == n; });
                all << Offer{n, QString::fromLatin1(m.detail), Offer::Word, QString::fromLatin1(m.insert), {}, always ? 0 : -20};
                seen << n;
            }
        }
        if (!known)
            for (auto w = words.cbegin(); w != words.cend(); ++w)
                if (fits(w.key()) && w.key() != written && w.key().size() > 2 && !seen.contains(w.key())) {
                    seen << w.key();
                    all << Offer{w.key(), {}, w.key()[0].isUpper() ? Offer::Type : Offer::Word, w.key(), {}, 0};
                }
        // Qt's classes that the file doesn't include yet. It's written, too
        if (written.size() >= 2 && written[0] == 'Q'_L1)
            for (const QString &h : m_native->headers())
                if (h.startsWith(written, Qt::CaseInsensitive) && !h.startsWith("Qt"_L1) && !seen.contains(h))
                    all << Offer{h, "#include <"_L1 + h + '>'_L1, Offer::Type, h, h, 25};
    }
    r.sure = known || !written.isEmpty();
    finish(all);
    return r;
}
