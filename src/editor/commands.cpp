// SPDX-License-Identifier: GPL-3.0-or-later
// What Workspace does for the menus: changes to the text, to the files, and the export.
#include "edits.h"
#include "exporter.h"
#include "members.h"
#include "toolbox.h"
#include "workspace.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QGuiApplication>
#include <QKeySequence>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextBlock>
#include <QTextCursor>

static QPoint point(Edits::Span s) { return {s.from, s.to}; }

// ---- in the text

QPoint Workspace::duplicateLines(int from, int to) { return m_current ? point(Edits::duplicate(m_current->text(), {from, to})) : QPoint(); }
QPoint Workspace::deleteLines(int from, int to) { return m_current ? point(Edits::remove(m_current->text(), {from, to})) : QPoint(); }
QPoint Workspace::moveLines(int from, int to, bool up) { return m_current ? point(Edits::move(m_current->text(), {from, to}, up)) : QPoint(); }

int Workspace::tidy(int from, int to)
{
    if (!m_current)
        return 0;
    const QString t = m_current->plain();
    return Edits::tidy(m_current->text(), t, from == to ? Edits::Span{0, int(t.size())} : Edits::Span{from, to}, language());
}

QPoint Workspace::larger(int from, int to) const { return m_current ? point(Edits::larger(Scan(m_current->plain(), language()), {from, to})) : QPoint(from, to); }

int Workspace::lineStart(int line) const
{
    if (!m_current)
        return 0;
    const QTextDocument *d = m_current->text();
    return d->findBlockByNumber(qBound(0, line - 1, d->blockCount() - 1)).position();
}

int Workspace::lineAt(int position) const { return m_current ? m_current->text()->findBlock(position).blockNumber() + 1 : 0; }
int Workspace::lineCount() const { return m_current ? m_current->text()->blockCount() : 0; }

QVariantMap Workspace::at(int position) const
{
    if (!m_current)
        return {};
    const Scan scan(m_current->plain(), language());
    const Edits::Span w = Edits::wordAt(scan, position);
    const QString word = scan.text.sliced(w.from, w.to - w.from);
    Edits::Span c;
    const QColor color = Edits::colorAt(scan, position, &c);
    const int object = m_current->path().endsWith(".qml") ? Edits::wrappable(scan, position) : -1;
    const QString type = m_current->isCode() ? QString() : Edits::typeAt(scan, position);
    return {{"from", w.from}, {"to", w.to}, {"word", word}, {"uses", int(word.isEmpty() ? 0 : Edits::uses(scan, word).size())},
            {"color", color.isValid() ? QVariant(color) : QVariant()}, {"colorFrom", c.from}, {"colorTo", c.to},
            {"object", object < 0 ? QString() : scan.blocks[object].name}, {"known", !whereFrom(position).first.isEmpty()},
            {"type", helpFor(type).isEmpty() ? QString() : type}};
}

// The file and the place in it; an empty file if it isn't known.
std::pair<QString, int> Workspace::whereFrom(int position) const
{
    if (!m_current)
        return {};
    const Scan scan(m_current->plain(), language());
    const Edits::Definition d = Edits::definition(scan, position);
    if (d.position >= 0)
        return {m_current->path(), d.position};
    const QDir dir = QFileInfo(m_current->path()).dir();
    const auto code = [](const QString &p) { return p.endsWith(".qml") || p.endsWith(".js") || p.endsWith(".mjs") || isCpp(p); };
    if (!d.file.isEmpty()) {
        const QString p = QDir::cleanPath(dir.filePath(d.file));
        return code(p) && QFileInfo(p).isFile() ? std::pair(p, 0) : std::pair(QString(), 0);
    }
    if (d.type.isEmpty())
        return {};
    QStringList dirs{dir.path()};
    for (const Scan::Import &i : scan.imports)
        if (i.module.size() > 2 && (i.module.startsWith('"') || i.module.startsWith('\'')))
            dirs << QDir::cleanPath(dir.filePath(i.module.sliced(1, i.module.size() - 2)));
    for (const QString &in : std::as_const(dirs)) {
        const QString p = in + '/' + d.type + ".qml";
        if (!QFileInfo(p).isFile())
            continue;
        if (d.member.isEmpty())
            return {p, 0};
        QFile f(p);
        QString t;
        if (const File *open = opened(p))
            t = open->plain();
        else if (f.open(QIODevice::ReadOnly))
            t = QString::fromUtf8(f.readAll()).replace("\r\n", "\n");
        const Scan there(t);
        const int at = Edits::member(there, there.root(), d.member);
        return at < 0 ? std::pair(QString(), 0) : std::pair(p, at);
    }
    // A class in C++
    const CppTypes all = m_native.types();
    const CppClass *c = all.find(d.type);
    if (!c && m_current->isCode())
        c = all.byName(d.type);
    if (!c)
        return {};
    if (d.member.isEmpty())
        return {c->file, c->at};
    const auto in = [&](const QString &name) {
        for (const CppClass::Property &p : c->properties)
            if (p.name == name)
                return p.at;
        for (const auto *some : {&c->methods, &c->signals_})
            for (const CppClass::Member &m : *some)
                if (m.name == name)
                    return m.at;
        return -1;
    };
    int at = in(d.member);
    if (at < 0 && d.member.startsWith("on") && d.member.size() > 2) { // onFinished
        const QString n = d.member[2].toLower() + d.member.sliced(3);
        at = in(n);
        if (at < 0 && n.endsWith("Changed"))
            at = in(n.chopped(7));
    }
    return at < 0 ? std::pair(QString(), 0) : std::pair(c->file, at);
}

int Workspace::goToDefinition(int position)
{
    const auto [file, at] = whereFrom(position);
    return file.isEmpty() || !openFile(file) ? -1 : at;
}

QString Workspace::renameWord(int position, const QString &to)
{
    if (!m_current)
        return {};
    static const QRegularExpression good("^[A-Za-z_][A-Za-z0-9_]*$");
    if (!good.match(to).hasMatch())
        return tr("A name has only letters, digits and _, and doesn't begin with a digit");
    const Scan scan(m_current->plain(), language());
    const Edits::Span w = Edits::wordAt(scan, position);
    const QString word = scan.text.sliced(w.from, w.to - w.from);
    if (word.isEmpty() || word == to)
        return {};
    if (word[0].isUpper() != to[0].isUpper())
        return word[0].isUpper() ? tr("The names of types begin with a capital letter") : tr("Only the names of types begin with a capital letter");
    if (!Edits::uses(scan, to).isEmpty())
        return tr("There is a %1 already").arg(to);
    Edits::replace(m_current->text(), Edits::uses(scan, word), to);
    return {};
}

QPoint Workspace::wrap(int position, const QString &type)
{
    if (!m_current)
        return {};
    const Scan scan(m_current->plain(), language());
    const int b = Edits::wrappable(scan, position);
    if (b < 0)
        return {position, position};
    return point(Edits::wrap(m_current->text(), scan, b, type, {type.endsWith("Layout") ? QStringLiteral("QtQuick.Layouts")
        : type == "ScrollView" || type == "Pane" ? QStringLiteral("QtQuick.Controls") : QStringLiteral("QtQuick")}));
}

int Workspace::replaceAt(int from, int to, const QString &with)
{
    if (!m_current)
        return from;
    Edits::replace(m_current->text(), {{from, to}}, with);
    return from + int(with.size());
}

int Workspace::setColor(int from, int to, const QColor &color) { return replaceAt(from, to, Edits::colorText(color)); }

QString Workspace::componentCode(int index) const { return Tool::all().value(index).code; }

QString Workspace::helpFor(const QString &type) const
{
    if (type.isEmpty())
        return {};
    static const QHash<QString, QString> pages = [] {
        QHash<QString, QString> r;
        QFile f(QStringLiteral(":/qt/qml/Facet/src/editor/help.txt"));
        if (f.open(QIODevice::ReadOnly))
            for (const QByteArray &l : f.readAll().split('\n'))
                if (const QList<QByteArray> w = l.split('|'); w.size() == 2)
                    r[QString::fromUtf8(w[0])] = QString::fromUtf8(w[1]);
        return r;
    }();
    const QString p = pages.value(type);
    return p.isEmpty() || p.startsWith("http") ? p : "https://github.com/deveshrai/facet/blob/main/docs/reference/" + p;
}

// ---- C++

// The files in cpp/. NAME is the class, and name the same with a small letter.
static const struct { const char *file, *name, *about; } kinds[] = {
    {"Backend", QT_TRANSLATE_NOOP("Workspace", "One for the app"), QT_TRANSLATE_NOOP("Workspace", "All pages share it: Backend.start()")},
    {"Thing", QT_TRANSLATE_NOOP("Workspace", "Object"), QT_TRANSLATE_NOOP("Workspace", "A page makes its own: Thing { }")},
    {"Rows", QT_TRANSLATE_NOOP("Workspace", "List"), QT_TRANSLATE_NOOP("Workspace", "Rows for a ListView, to add and remove")},
    {"Painted", QT_TRANSLATE_NOOP("Workspace", "Drawn item"), QT_TRANSLATE_NOOP("Workspace", "Something to see, painted in C++")},
};

QVariantList Workspace::classes() const
{
    QVariantList r;
    for (const auto &k : kinds)
        r << QVariantMap{{"name", tr(k.name)}, {"about", tr(k.about)}, {"file", k.file}, {"code", true}};
    return r;
}

QString Workspace::newClass(const QString &name, int kind, const QString &into)
{
    static const QRegularExpression good("^[A-Z][A-Za-z0-9_]*$");
    if (!good.match(name).hasMatch())
        return tr("A name begins with a capital letter and has only letters, digits and _");
    if (name.startsWith('Q') && name.size() > 1 && name[1].isUpper())
        return tr("The names of Qt's own classes begin with a Q");
    if (QtTypes::get().modules.value("QtQuick").types.contains(name) || QtTypes::get().modules.value("QtQuick.Controls").types.contains(name))
        return tr("Qt has a %1 already").arg(name);
    if (m_native.types().find(name) || m_native.types().byName(name) || !m_names.filter(QRegularExpression("(^|/)" + name + "\\.(qml|h|cpp)$", QRegularExpression::CaseInsensitiveOption)).isEmpty())
        return tr("There is a %1 already").arg(name);
    const QString folder = into.isEmpty() ? m_folder : m_folder + '/' + into;
    if (!QDir().mkpath(folder))
        return tr("Can't make the folder %1").arg(into);
    const char *from = kinds[qBound(0, kind, int(std::size(kinds)) - 1)].file;
    // Whoever begins with C++ here wants it built. A folder that has some from elsewhere is asked about
    const bool first = std::none_of(m_names.cbegin(), m_names.cend(), [](const QString &n) { return isCpp(n); });
    for (const QString suffix : {".cpp", ".h"}) {
        QFile f(QStringLiteral(":/qt/qml/Facet/cpp/") + from + suffix), to(folder + '/' + name + suffix);
        if (!f.open(QIODevice::ReadOnly) || !to.open(QIODevice::WriteOnly | QIODevice::NewOnly))
            return tr("Can't make %1: %2").arg(name + suffix, to.errorString());
        const QByteArray t = QString::fromUtf8(f.readAll()).replace("NAME", name).toUtf8();
        const bool written = to.write(t) == t.size() && to.flush();
        to.close();
        if (!written)
            return tr("Can't write %1: %2").arg(name + suffix, to.errorString());
    }
    if (first)
        m_native.allow();
    list();
    openFile(folder + '/' + name + ".h");
    return {};
}

static QString partner(const QString &path, const QStringList &names, const QString &folder)
{
    if (!isCpp(path))
        return {};
    const QFileInfo i(path);
    QString far;
    for (const QString &n : names) {
        const QString p = folder + '/' + n;
        if (!isCpp(n) || isHeader(n) == isHeader(path) || QFileInfo(n).completeBaseName() != i.completeBaseName())
            continue;
        if (QFileInfo(p).path() == i.path())
            return p;
        far = p;
    }
    return far;
}

QVariantList Workspace::ownTools() const
{
    QVariantList r;
    const auto add = [&r](const QString &name, const QString &about, const QString &does, const QString &picture) {
        r << QVariantMap{{"group", "C++"}, {"name", name}, {"about", about}, {"does", does}, {"picture", picture}, {"index", -1}};
    };
    if (m_current && m_current->isCode()) {
        add(tr("Property"), tr("A value that pages show, and follow"), "add:0", "");
        add(tr("Function"), tr("Something pages can call"), "add:1", "");
        add(tr("Signal"), tr("Tells pages that something happened"), "add:2", "");
        return r;
    }
    for (const CppClass &c : m_native.types().all())
        if (!c.qml.isEmpty() && c.creatable)
            add(c.qml, tr("Yours, from %1").arg(QFileInfo(c.file).fileName()), "use:" + c.qml, c.singleton ? "Backend" : m_native.types().kind(c).endsWith("Model") ? "Rows" : m_native.types().kind(c).startsWith("QQuick") ? "Painted" : "Thing");
    for (int i = 0; i < int(std::size(kinds)); ++i)
        add(tr("New: %1").arg(tr(kinds[i].name)), tr("A class in C++, ready for pages"), QStringLiteral("new:%1").arg(i), kinds[i].file);
    return r;
}

int Workspace::insertClass(const QString &name, int position)
{
    const CppClass *c = m_native.types().find(name);
    if (!c || !m_current || m_current->isCode())
        return position;
    QStringList modules;
    const QString code = Members::use(*c, m_native.types().kind(*c), &modules);
    return insertCode(m_current->text(), m_current->plain(), position, code, modules);
}

// The class around the cursor, or else the first of the file that pages know. In a .cpp file, the one
// of its header.
QString Workspace::classHere(int position) const
{
    if (!m_current || !m_current->isCode())
        return {};
    const QString other = isHeader(m_current->path()) ? m_current->path() : partner(m_current->path(), m_names, m_folder);
    const CppClass *found = nullptr;
    for (const CppClass &c : m_native.types().all())
        if (c.file == (other.isEmpty() ? m_current->path() : other) && c.meta && (!found || (other == m_current->path() && c.at <= position)))
            found = &c;
    return found ? found->name : QString();
}

QVariantMap Workspace::addMember(int kind, const QString &written, bool set)
{
    const Members::Member m = Members::read(Members::Kind(kind), written);
    if (!m.wrong.isEmpty())
        return {{"wrong", m.wrong}};
    m_native.look();
    const QString name = classHere(m_current ? m_current->cursor : 0);
    const CppClass *c = m_native.types().byName(name);
    if (!c)
        return {{"wrong", tr("There is no class with Q_OBJECT in this file")}};
    for (const CppClass::Property &p : c->properties)
        if (p.name == m.name)
            return {{"wrong", tr("There is a %1 already").arg(m.name)}};
    for (const auto *all : {&c->methods, &c->signals_})
        for (const CppClass::Member &o : *all)
            if (o.name == m.name && kind != Members::Function)
                return {{"wrong", tr("There is a %1 already").arg(m.name)}};
    const QString at = c->file, code = isHeader(at) ? partner(at, m_names, m_folder) : QString();
    File *header = openFile(at), *source = code.isEmpty() ? nullptr : openFile(code);
    if (!header)
        return {{"wrong", problem()}};
    const Members::Place p = Members::add(header->text(), source ? source->text() : nullptr, name, m, set, m_native.headers());
    show(p.inCode ? source : header);
    return {{"wrong", QString()}, {"at", p.at}};
}


bool Workspace::hasOther() const { return m_current && !partner(m_current->path(), m_names, m_folder).isEmpty(); }

bool Workspace::openOther()
{
    const QString p = m_current ? partner(m_current->path(), m_names, m_folder) : QString();
    return !p.isEmpty() && openFile(p);
}

// ---- find and replace

static bool isLetter(QChar c) { return c.isLetterOrNumber() || c == '_'; }

QVariantList Workspace::matches(const QString &what, bool exact, bool words) const
{
    QVariantList r;
    if (!m_current || what.isEmpty())
        return r;
    const QString t = m_current->plain();
    for (qsizetype i = t.indexOf(what, 0, exact ? Qt::CaseSensitive : Qt::CaseInsensitive); i >= 0 && r.size() < 100000;
         i = t.indexOf(what, i + what.size(), exact ? Qt::CaseSensitive : Qt::CaseInsensitive)) {
        const qsizetype e = i + what.size();
        if (!words || ((i == 0 || !isLetter(t[i - 1]) || !isLetter(t[i])) && (e == t.size() || !isLetter(t[e]) || !isLetter(t[e - 1]))))
            r << int(i);
    }
    return r;
}

int Workspace::replaceAll(const QString &what, const QString &with, bool exact, bool words)
{
    QList<Edits::Span> spans;
    for (const QVariant &v : matches(what, exact, words))
        spans << Edits::Span{v.toInt(), v.toInt() + int(what.size())};
    if (!spans.isEmpty())
        Edits::replace(m_current->text(), spans, with);
    return int(spans.size());
}

QVariantList Workspace::search(const QString &what) const
{
    QVariantList r;
    if (what.trimmed().isEmpty())
        return r;
    for (const QString &name : m_names) {
        const QString path = m_folder + '/' + name;
        QString t;
        QFile f(path);
        if (const File *open = opened(path))
            t = open->plain();
        else if (f.size() < 5'000'000 && f.open(QIODevice::ReadOnly))
            t = QString::fromUtf8(f.readAll());
        int line = 0;
        for (const QStringView l : QStringView(t).split('\n')) {
            ++line;
            if (!l.contains(what, Qt::CaseInsensitive))
                continue;
            r << QVariantMap{{"name", name}, {"line", line}, {"text", l.trimmed().left(300).toString()}};
            if (r.size() >= 1000)
                return r;
        }
    }
    return r;
}

int Workspace::goToLine(const QString &name, int line) { return goTo(m_folder + '/' + name, line); }

// ---- files

File *Workspace::opened(const QString &path) const
{
    for (File *f : m_files)
        if (f->path() == path)
            return f;
    return nullptr;
}

QString Workspace::relative(const QString &path) const { return QDir(m_folder).relativeFilePath(path); }

void Workspace::copyText(const QString &text) const { QGuiApplication::clipboard()->setText(text); }

QString Workspace::keys(const QVariant &sequence) const
{
    const QKeySequence s = sequence.typeId() == QMetaType::Int ? QKeySequence(QKeySequence::StandardKey(sequence.toInt()))
                                                               : QKeySequence(sequence.toString());
    return s.toString(QKeySequence::NativeText);
}

bool Workspace::canTrash()
{
#ifdef Q_OS_ANDROID
    return false;
#else
    return !qEnvironmentVariableIsSet("FACET_NO_TRASH"); // the tests are to leave it alone
#endif
}

void Workspace::showInFolder(const QString &path) const
{
#if defined(Q_OS_MACOS)
    QProcess::startDetached(QStringLiteral("/usr/bin/open"), {QStringLiteral("-R"), path});
#elif defined(Q_OS_WIN)
    QProcess::startDetached(QStringLiteral("explorer"), {QStringLiteral("/select,"), QDir::toNativeSeparators(path)});
#elif !defined(Q_OS_ANDROID)
    QProcess::startDetached(QStringLiteral("xdg-open"), {QFileInfo(path).isDir() ? path : QFileInfo(path).path()});
#endif
}

// A file that is open has another place from now on.
void Workspace::moved(File *f, const QString &to)
{
    const QString was = f->path();
    m_watcher.removePath(was);
    m_drafts.remove(was);
    f->setPath(to);
    m_watcher.addPath(to);
    if (!f->isCode()) {
        m_session.forget(was);
        m_session.setText(to, f->plain());
    }
    if (f->modified()) {
        m_edited << f;
        m_keep.start();
    }
    if (f == m_current)
        emit currentChanged(f->cursor);
}

static QString suffixOf(const QString &name)
{
    const QString s = QFileInfo(name).suffix().toLower();
    return s == "js" || s == "mjs" || s == "qml" || isCpp(name) ? s : QString();
}

QString Workspace::badName(const QString &name) const
{
    static const QRegularExpression bad("[/\\\\:*?\"<>|\\x00-\\x1f]");
    if (name.trimmed() != name || name.isEmpty() || name.startsWith('.') || name.contains(bad))
        return tr("That can't be the name of a file");
    return {};
}

// The files that use the component of this file by its name, or name it in quotation marks.
QStringList Workspace::usersOf(const QString &name) const
{
    QStringList r;
    const QString path = m_folder + '/' + name;
    for (const QString &n : m_names)
        if (n != name && !usesIn(m_folder + '/' + n, path).isEmpty())
            r << n;
    return r;
}

QList<Edits::Span> Workspace::usesIn(const QString &user, const QString &path) const
{
    QString t;
    QFile f(user);
    if (const File *open = opened(user))
        t = open->plain();
    else if (f.open(QIODevice::ReadOnly))
        t = QString::fromUtf8(f.readAll()).replace("\r\n", "\n");
    const QFileInfo target(path);
    const QString type = target.completeBaseName();
    QList<Edits::Span> r;
    if (!t.contains(type))
        return r;
    const Scan scan(t);
    const QDir dir = QFileInfo(user).dir();
    bool near = dir == target.dir();
    for (const Scan::Import &i : scan.imports)
        if (i.module.size() > 2 && (i.module.startsWith('"') || i.module.startsWith('\'')))
            near = near || QDir::cleanPath(dir.filePath(i.module.sliced(1, i.module.size() - 2))) == target.path();
    for (int i = 0; i < scan.tokens.size(); ++i) {
        const Scan::Token &k = scan.tokens[i];
        if (k.kind == Scan::Token::Word) {
            // The type, and not a value of an enum: Text.Card
            if (near && type[0].isUpper() && scan.word(i) == type && target.suffix() == "qml"
                && !(i >= 2 && scan.word(i - 1) == QStringLiteral(".") && !scan.word(i - 2).isEmpty() && scan.word(i - 2)[0].isUpper()
                     && !std::any_of(scan.imports.cbegin(), scan.imports.cend(), [&](const Scan::Import &m) { return m.as == scan.word(i - 2); })))
                r << Edits::Span{k.from, k.to};
        } else if (k.kind == Scan::Token::String && k.to - k.from > 2) {
            const QString s = t.sliced(k.from + 1, k.to - k.from - 2);
            if (s.endsWith(target.fileName()) && QDir::cleanPath(dir.filePath(s)) == target.filePath())
                r << Edits::Span{k.to - 1 - int(target.fileName().size()), k.to - 1 - int(target.fileName().size()) + int(type.size())};
        }
    }
    return r;
}

QString Workspace::renameFile(const QString &name, const QString &to, bool users)
{
    const QString from = m_folder + '/' + name;
    const QFileInfo info(from);
    if (!info.exists())
        return tr("There is no %1").arg(name);
    if (const QString wrong = badName(to); !wrong.isEmpty())
        return wrong;
    if (to == info.fileName())
        return {};
    if (info.isFile() && suffixOf(to) != info.suffix().toLower())
        return tr("The name has to end with .%1").arg(info.suffix());
    const QString target = info.path() + '/' + to;
    // Only other capitals: the same file for many file systems
    const bool same = QFileInfo(target).exists() && target.compare(from, Qt::CaseInsensitive) == 0;
    if (QFileInfo::exists(target) && !same)
        return tr("There is a %1 already").arg(to);
    const QStringList others = users && info.isFile() ? usersOf(name) : QStringList();
    QHash<QString, QList<Edits::Span>> spans;
    for (const QString &o : others)
        spans[m_folder + '/' + o] = usesIn(m_folder + '/' + o, from);
    const bool folder = info.isDir();
    bool done;
    if (same) {
        const QString between = from + QStringLiteral(".renaming");
        done = QFile::rename(from, between) && QFile::rename(between, target);
    } else {
        done = folder ? QDir().rename(from, target) : QFile::rename(from, target);
    }
    if (!done)
        return tr("Can't rename %1").arg(name);
    const bool shown = m_previewed == from || (folder && m_previewed.startsWith(from + '/'));
    if (shown)
        m_previewed = folder ? target + m_previewed.sliced(from.size()) : target;
    for (File *f : std::as_const(m_files))
        if (f->path() == from)
            moved(f, target);
        else if (folder && f->path().startsWith(from + '/'))
            moved(f, target + f->path().sliced(from.size()));
    // The files that use it are opened with the change in them, to be looked at and saved.
    File *const current = m_current;
    const QString type = QFileInfo(to).completeBaseName();
    for (auto i = spans.cbegin(); i != spans.cend(); ++i)
        if (File *f = openFile(i.key()))
            Edits::replace(f->text(), i.value(), type);
    if (current)
        show(current);
    list();
    if (shown) {
        emit previewedChanged();
        if (running())
            m_session.moved(m_previewed);
    }
    return {};
}

QString Workspace::duplicateFile(const QString &name, const QString &to)
{
    const QString from = m_folder + '/' + name;
    if (const QString wrong = badName(to); !wrong.isEmpty())
        return wrong;
    if (suffixOf(to) != QFileInfo(name).suffix().toLower())
        return tr("The name has to end with .%1").arg(QFileInfo(name).suffix());
    const QString target = QFileInfo(from).path() + '/' + to;
    if (QFileInfo::exists(target))
        return tr("There is a %1 already").arg(to);
    if (const File *f = opened(from); f && f->modified()) { // as one sees it
        if (!f->saveCopy(target))
            return tr("Can't make %1: %2").arg(to, f->error());
    } else if (QFile q(from); !q.copy(target)) {
        return tr("Can't make %1: %2").arg(to, q.errorString());
    }
    list();
    openFile(target);
    return {};
}

QString Workspace::nameForCopy(const QString &name) const
{
    const QFileInfo i(m_folder + '/' + name);
    QString base = i.completeBaseName();
    static const QRegularExpression digits("[0-9]+$");
    base.remove(digits);
    if (base.isEmpty())
        base = i.completeBaseName() + '_';
    for (int n = 2;; ++n)
        if (const QString c = base + QString::number(n) + '.' + i.suffix(); !QFileInfo::exists(i.path() + '/' + c))
            return c;
}

QString Workspace::saveAs(File *f, const QUrl &where)
{
    if (!f)
        return {};
    QString path = where.scheme() == "content" ? sharedPath(where) : where.toLocalFile();
    if (path.isEmpty())
        return tr("Facet can save files in the device's shared folders and on cards, not there");
    if (suffixOf(path).isEmpty())
        path += '.' + QFileInfo(f->path()).suffix();
    path = QFileInfo(path).absoluteFilePath();
    if (path == f->path())
        return save(f) ? QString() : problem();
    if (!f->saveCopy(path))
        return tr("Can't save %1: %2").arg(QFileInfo(path).fileName(), f->error());
    path = QFileInfo(path).canonicalFilePath();
    if (File *other = opened(path); other && other != f)
        close(other); // it was replaced, which the dialog has asked about
    moved(f, path);
    f->saved();
    list();
    return {};
}

int Workspace::filesIn(const QString &name) const
{
    const QFileInfo i(m_folder + '/' + name);
    if (!i.isDir())
        return 1;
    int n = 0;
    QDirIterator all(i.filePath(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    for (; all.hasNext() && n < 100000; all.next())
        ++n;
    return n;
}

QString Workspace::removeFile(const QString &name)
{
    const QString path = m_folder + '/' + name;
    const QFileInfo info(path);
    if (name.isEmpty() || !info.exists() || info.isSymLink())
        return tr("There is no %1").arg(name);
    const bool folder = info.isDir();
    if (canTrash()) {
        if (!QFile::moveToTrash(path))
            return tr("Can't move %1 to the trash").arg(name);
    } else if (!(folder ? QDir(path).removeRecursively() : QFile::remove(path))) {
        return tr("Can't delete %1").arg(name);
    }
    for (File *f : QList<File *>(m_files))
        if (f->path() == path || (folder && f->path().startsWith(path + '/')))
            close(f);
    list();
    return {};
}

void Workspace::closeOthers(File *f)
{
    for (File *o : QList<File *>(m_files))
        if (o != f && !o->modified())
            close(o);
}

// ---- export

static Exporter exporter(const QString &folder, const QStringList &names, const QList<File *> &files)
{
    return Exporter(folder, names, [files](const QString &path) {
        for (const File *f : files)
            if (f->path() == path)
                return f->bytes();
        return QByteArray();
    });
}

QVariantMap Workspace::exportPlan(const QString &page, bool everything) const
{
    const Exporter e = exporter(m_folder, m_names, m_files);
    const Exporter::Plan p = e.plan(page, everything);
    return {{"code", p.code}, {"native", p.native}, {"others", p.others}, {"bytes", p.bytes}, {"window", p.window}, {"notes", p.notes}, {"wrong", p.wrong},
            {"size", QLocale().formattedDataSize(p.bytes)}};
}

QVariantMap Workspace::exportStart() const
{
    // The page in the preview, or Main.qml, or the one in the editor
    QString page = relative(m_previewed);
    if (!m_names.contains(page)) {
        page = m_names.contains("Main.qml") ? QStringLiteral("Main.qml") : m_current ? relative(m_current->path()) : QString();
        if (!page.endsWith(".qml"))
            page = m_names.filter(QRegularExpression("\\.qml$")).value(0);
    }
    // Samples are in Facet's own folder: the name of the page says more
    const QString mine = QFileInfo(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).canonicalFilePath();
    const bool own = !mine.isEmpty() && m_folder.startsWith(mine);
    static const QStringList common{"qml", "src", "ui", "app", "pages"};
    QString name = QFileInfo(m_folder).fileName();
    if (common.contains(name.toLower()))
        name = QFileInfo(QFileInfo(m_folder).path()).fileName() + " app";
    if (own)
        name = QFileInfo(page).completeBaseName();
#ifdef Q_OS_ANDROID // Qt means a folder of the app's own, which no other app can open
    const QString shared = QStringLiteral("/storage/emulated/0"), documents = shared + "/Documents"; // as in sharedPath()
    QString where = own ? documents : QFileInfo(m_folder).path();
    if (where == shared)
        where = documents; // nothing goes into the top folder itself
#else
    const QString documents = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QString where = own ? documents : QFileInfo(m_folder).path();
    if (QFileInfo(m_folder).dir().isRoot() || !QFileInfo(where).isWritable())
        where = documents;
#endif
    QString free = name;
    for (int i = 2; QFileInfo::exists(where + '/' + Exporter::module(free)); ++i)
        free = name + ' ' + QString::number(i);
    QStringList pages = m_names.filter(QRegularExpression("\\.qml$"));
    const Exporter e = exporter(m_folder, m_names, m_files);
    const Exporter::Plan all = e.plan(page, true);
    return {{"page", page}, {"pages", pages}, {"name", free}, {"where", where},
            {"everything", all.code.size() + all.others.size() <= 100 && all.bytes < 20'000'000},
            {"project", QFileInfo::exists(m_folder + "/CMakeLists.txt") || QFileInfo::exists(QFileInfo(m_folder).path() + "/CMakeLists.txt")}};
}

QString Workspace::exportFolder(const QString &name) const { return Exporter::module(name); }

QString Workspace::exportId(const QString &name, const QString &before) const
{
    // The words before the last one stay as they were the last time
    const QString first = before.contains('.') ? before.section('.', 0, -2) : QStringLiteral("org.example");
    return first + '.' + Exporter::module(name).toLower();
}

QVariantMap Workspace::exportProject(const QString &page, bool everything, const QString &name, const QString &id, const QString &where) const
{
    const Exporter e = exporter(m_folder, m_names, m_files);
    const Exporter::Plan plan = e.plan(page, everything);
    const QString wrong = e.write(plan, page, where, name, id);
    if (!wrong.isEmpty())
        return {{"wrong", wrong}, {"path", QString()}, {"open", QString()}};
    const QString path = QDir(where).filePath(Exporter::module(name));
    if (!plan.native.isEmpty() && m_native.allowed())
        Native::trust(QFileInfo(path).canonicalFilePath()); // it's the same code
    return {{"wrong", wrong}, {"path", path}, {"open", plan.native.isEmpty() ? path + "/qml" : path}}; // to go on designing
}

QString Workspace::pathOf(const QUrl &picked) const { return picked.scheme() == "content" ? sharedPath(picked) : picked.toLocalFile(); }
