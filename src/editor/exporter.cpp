// SPDX-License-Identifier: GPL-3.0-or-later
#include "exporter.h"
#include "native.h"
#include "scan.h"

#include <QCoreApplication>
#include <QDirIterator>
#include <QRegularExpression>
#include <QSaveFile>
#include <QMap>
#include <QSet>
#include <QUrl>

using namespace Qt::StringLiterals;

static QString tr(const char *s) { return QCoreApplication::translate("Exporter", s); }

// What CMake looks for and links, by what a file imports. What isn't here comes with Quick.
static const struct { const char *import, *component; } parts[] = {
    {"QtQuick.Controls", "QuickControls2"}, {"QtQuick.Dialogs", "QuickControls2"}, {"QtQuick.Templates", "QuickControls2"},
    {"QtQuick3D", "Quick3D"}, {"QtQuick.VirtualKeyboard", "VirtualKeyboard"}, {"QtQuick.Pdf", "Pdf"},
    {"QtQuick", "Quick"}, {"QtQml", "Quick"}, {"QML", "Quick"}, {"QtCore", "Quick"},
    {"QtMultimedia", "Multimedia"}, {"QtCharts", "Charts"}, {"QtGraphs", "Graphs"}, {"QtDataVisualization", "DataVisualization"},
    {"QtLocation", "Location"}, {"QtPositioning", "Positioning"}, {"QtSensors", "Sensors"}, {"QtWebSockets", "WebSockets"},
    {"QtWebView", "WebView"}, {"QtWebEngine", "WebEngineQuick"}, {"QtTextToSpeech", "TextToSpeech"}, {"QtBluetooth", "Bluetooth"}, {"QtNfc", "Nfc"},
    {"QtTest", "QuickTest"}, {"QtScxml", "Scxml"}, {"QtRemoteObjects", "RemoteObjects"}, {"Qt.labs", "Quick"},
};

static QString partOf(const QString &import)
{
    for (const auto &p : parts)
        if (const QLatin1StringView i(p.import); import == i || import.startsWith(i + '.'_L1))
            return QString::fromLatin1(p.component);
    return {};
}

static bool isCode(const QString &name)
{
    return name.endsWith(".qml"_L1, Qt::CaseInsensitive) || name.endsWith(".js"_L1, Qt::CaseInsensitive) || name.endsWith(".mjs"_L1, Qt::CaseInsensitive);
}

static bool isAsset(const QString &name)
{
    static const QSet<QString> kinds{
        u"png"_s, u"jpg"_s, u"jpeg"_s, u"gif"_s, u"webp"_s, u"svg"_s, u"bmp"_s, u"ico"_s, u"tif"_s, u"tiff"_s, u"ttf"_s, u"otf"_s, u"woff"_s, u"woff2"_s,
        u"wav"_s, u"mp3"_s, u"ogg"_s, u"oga"_s, u"m4a"_s, u"aac"_s, u"flac"_s, u"mp4"_s, u"m4v"_s, u"webm"_s, u"mov"_s, u"mkv"_s,
        u"json"_s, u"geojson"_s, u"csv"_s, u"txt"_s, u"xml"_s, u"html"_s, u"css"_s, u"qsb"_s, u"mesh"_s, u"glb"_s, u"gltf"_s, u"hdr"_s, u"ktx"_s};
    return kinds.contains(name.section('.'_L1, -1).toLower()) && name.section('/'_L1, -1) != "CMakeLists.txt"_L1;
}

static QString folderOf(const QString &name) { return name.contains('/'_L1) ? name.section('/'_L1, 0, -2) + '/'_L1 : QString(); }
static QString baseOf(const QString &name) { return name.section('/'_L1, -1).section('.'_L1, 0, 0); }

static bool isSingleton(const QString &text)
{
    static const QRegularExpression pragma("^\\s*pragma\\s+Singleton"_L1, QRegularExpression::MultilineOption);
    return text.contains(pragma);
}

// CMake puts the name into the Mac's Info.plist as it is, and Qt into Android's manifest. Both are XML.
static QString forXml(QString title)
{
    return title.replace('&'_L1, "&amp;"_L1).replace('<'_L1, "&lt;"_L1).replace('>'_L1, "&gt;"_L1).replace('"'_L1, "&quot;"_L1);
}

// There, \n and an @ at the beginning mean something, too.
static QString forAndroid(QString title)
{
    title.replace('\\'_L1, "\\\\"_L1);
    return forXml(title.startsWith('@'_L1) || title.startsWith('?'_L1) ? '\\'_L1 + title : title);
}

// The module can name the type if the file's name is one, and no folder has a space.
static bool isType(const QString &name)
{
    if (folderOf(name).contains(' '_L1))
        return false;
    static const QRegularExpression good("^[A-Z][A-Za-z0-9_]*$"_L1);
    return good.match(name.section('/'_L1, -1).chopped(4)).hasMatch();
}

Exporter::Exporter(const QString &folder, const QStringList &names, Open open) : m_dir(folder), m_open(std::move(open))
{
    for (const QString &n : names)
        (isCpp(n) ? m_native : m_names) << n;
}

// The folder they're all in is replaced by src. How they lie to each other stays, for their includes.
QString Exporter::inProject(const QStringList &native, const QString &name)
{
    QString common = folderOf(native.value(0));
    for (const QString &n : native)
        while (!n.startsWith(common))
            common = folderOf(common.chopped(1));
    return "src/"_L1 + name.sliced(common.size());
}

QByteArray Exporter::bytes(const QString &name) const
{
    const QString path = m_dir.filePath(name);
    if (isCode(name) || isCpp(name))
        if (const QByteArray t = m_open(path); !t.isNull())
            return t;
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

QStringList Exporter::assets(const QString &folder, bool deep) const
{
    QStringList r;
    const QDir top(m_dir.filePath(folder));
    QStringList folders{top.path()};
    for (qsizetype i = 0; i < folders.size() && folders.size() < 200 && r.size() < 2000; ++i) {
        const QDir d(folders[i]);
        for (const QFileInfo &f : d.entryInfoList(QDir::Files, QDir::Name))
            if (isAsset(f.fileName()))
                r << m_dir.relativeFilePath(f.filePath());
        if (deep)
            for (const QFileInfo &f : d.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name))
                if (!f.fileName().startsWith("build"_L1) && !f.fileName().endsWith(".app"_L1) && f.fileName() != "node_modules"_L1)
                    folders << f.filePath();
    }
    return r;
}

// Everything the file leads to, and what those lead to.
void Exporter::follow(const QString &name, QStringList *code, QStringList *others, QStringList *notes) const
{
    if (code->contains(name))
        return;
    *code << name;
    const Scan scan(text(name));
    const QString here = folderOf(name);
    const auto note = [notes](const QString &n) {
        if (!notes->contains(n))
            *notes << n;
    };
    QSet<QString> folders{here};
    for (const Scan::Import &i : scan.imports)
        if (i.module.startsWith('"'_L1) || i.module.startsWith('\''_L1))
            folders << QDir::cleanPath(here + i.module.sliced(1, qMax<qsizetype>(0, i.module.size() - 2))) + '/'_L1;
    QSet<QString> seen;
    for (int t = 0; t < scan.tokens.size(); ++t) {
        const Scan::Token &k = scan.tokens[t];
        const QString w = scan.word(t).toString();
        if (seen.contains(w) || (k.kind != Scan::Token::Word && k.kind != Scan::Token::String))
            continue;
        seen << w;
        if (k.kind == Scan::Token::Word) {
            if (w[0].isUpper())
                for (const QString &f : std::as_const(folders))
                    if (const QString n = QDir::cleanPath(f + w + ".qml"_L1); m_names.contains(n))
                        follow(n, code, others, notes);
            continue;
        }
        if (w.size() < 3 || w.back() != w.front())
            continue;
        QString s = w.sliced(1, w.size() - 2);
        const bool open = s.contains("${"_L1);
        if (open) // `icons/${name}.png`: all in that folder
            s = s.section("${"_L1, 0, 0).contains('/'_L1) ? s.section("${"_L1, 0, 0).section('/'_L1, 0, -2) + '/'_L1 : QString();
        if (s.isEmpty() || s.contains('\n'_L1) || s.contains(':'_L1) || s.size() > 500) {
            if (s.startsWith("file:"_L1))
                note(tr("%1 names a file of this device: %2").arg(name, s));
            continue;
        }
        const QString n = QDir::cleanPath(s.startsWith('/'_L1) ? s : here + s);
        const QFileInfo i(m_dir, n);
        if (n == "."_L1 || !i.exists())
            continue;
        if (n.startsWith("../"_L1) || n == ".."_L1 || n.startsWith('/'_L1)) {
            if (i.isFile())
                note(tr("%1 uses %2, which is outside of the folder and doesn't come along").arg(name, s));
            continue;
        }
        if (i.isDir()) {
            if (!folders.contains(n + '/'_L1) || s.endsWith('/'_L1))
                for (const QString &a : assets(n, false))
                    if (!others->contains(a))
                        *others << a;
        } else if (m_names.contains(n)) {
            follow(n, code, others, notes);
        } else if (!isCode(n) && !others->contains(n)) {
            *others << n;
        }
    }
}

QString Exporter::component(const QString &from, const QString &type) const
{
    const QString n = folderOf(from) + type.section('.'_L1, -1) + ".qml"_L1;
    return m_names.contains(n) ? n : QString();
}

QString Exporter::rootType(const QString &name, QStringList *seen) const
{
    const Scan scan(text(name));
    if (scan.root() < 0)
        return {};
    const QString type = scan.blocks[scan.root()].name;
    const QString own = component(name, type);
    if (own.isEmpty() || seen->contains(own))
        return type.section('.'_L1, -1);
    *seen << own;
    return rootType(own, seen);
}

Exporter::Plan Exporter::plan(const QString &page, bool everything) const
{
    Plan p;
    if (!m_names.contains(page) || !page.endsWith(".qml"_L1, Qt::CaseInsensitive)) {
        p.wrong = tr("There is no page to begin with");
        return p;
    }
    follow(page, &p.code, &p.others, &p.notes);
    if (everything) {
        for (const QString &n : m_names)
            follow(n, &p.code, &p.others, &p.notes);
        for (const QString &a : assets({}, true))
            if (!p.others.contains(a))
                p.others << a;
    }
    // C++, if a page names one of its types
    QSet<QString> types, words;
    for (const QString &n : m_native) {
        const CppFile f = CppFile::read(text(n));
        if (f.program) {
            if (n.section('/'_L1, -1).startsWith("main."_L1))
                p.notes << tr("%1 stays behind: the project gets a main.cpp of its own").arg(n);
            continue;
        }
        p.native << n;
        for (const CppClass &c : f.classes)
            if (!c.qml.isEmpty())
                types << c.qml;
    }
    for (const QString &n : std::as_const(p.code)) {
        const Scan scan(text(n));
        for (int t = 0; t < scan.tokens.size() && !types.isEmpty(); ++t)
            if (scan.tokens[t].kind == Scan::Token::Word)
                words << scan.word(t).toString();
    }
    if (!everything && !words.intersects(types))
        p.native.clear();
    std::sort(p.code.begin(), p.code.end());
    std::sort(p.others.begin(), p.others.end());
    // CMake takes a semicolon for the end of a name.
    for (QStringList *all : {&p.code, &p.others, &p.native})
        for (const QString &n : QStringList(*all))
            if (n.contains(';'_L1)) {
                all->removeAll(n);
                p.notes << tr("%1 stays behind: a project can't have files with a semicolon in their names").arg(n);
            }

    QStringList seen{page};
    const QString root = rootType(page, &seen);
    if (root.isEmpty())
        p.wrong = tr("%1 has no object in it").arg(page);
    p.window = root == "ApplicationWindow"_L1 || root == "Window"_L1;
    if (isSingleton(text(page)))
        p.wrong = tr("%1 is a singleton, not a page").arg(page);

    for (const QString &n : std::as_const(p.code)) {
        p.bytes += bytes(n).size();
        const Scan scan(text(n));
        for (const Scan::Import &i : scan.imports) {
            if (i.module.startsWith('"'_L1) || i.module.startsWith('\''_L1) || !partOf(i.module).isEmpty())
                continue;
            const QString note = tr("%1 imports %2. Facet doesn't know what that needs: add it to CMakeLists.txt").arg(n, i.module);
            if (!p.notes.contains(note))
                p.notes << note;
        }
    }
    for (const QString &n : p.others + p.native)
        p.bytes += QFileInfo(m_dir, n).size();
    if (p.bytes > 100 * 1024 * 1024)
        p.notes << tr("Everything goes into the program, so it gets very large");
    return p;
}

QString Exporter::module(const QString &name)
{
    QString r;
    bool up = true;
    for (const QChar c : name.normalized(QString::NormalizationForm_KD)) {
        if (c.isMark() || c == '\''_L1)
            continue;
        if (c.unicode() < 128 && c.isLetterOrNumber()) {
            r += up ? c.toUpper() : c;
            up = false;
        } else {
            up = true;
        }
    }
    if (r.isEmpty() || !r[0].isLetter())
        r.prepend("App"_L1);
    // The names of Qt's own modules begin with Qt
    return r.startsWith("Qt"_L1) || r == "QML"_L1 || r == "Test"_L1 ? "My"_L1 + r : r;
}

bool Exporter::goodId(const QString &id)
{
    static const QRegularExpression good("^[a-zA-Z][a-zA-Z0-9_]*(\\.[a-zA-Z][a-zA-Z0-9_]*)+$"_L1);
    // Words of Java, which Android builds with
    static const QSet<QString> taken{u"abstract"_s, u"boolean"_s, u"break"_s, u"byte"_s, u"case"_s, u"catch"_s, u"char"_s, u"class"_s, u"const"_s, u"continue"_s,
        u"default"_s, u"do"_s, u"double"_s, u"else"_s, u"enum"_s, u"extends"_s, u"final"_s, u"finally"_s, u"float"_s, u"for"_s, u"goto"_s, u"if"_s, u"implements"_s,
        u"import"_s, u"instanceof"_s, u"int"_s, u"interface"_s, u"long"_s, u"native"_s, u"new"_s, u"null"_s, u"package"_s, u"private"_s, u"protected"_s, u"public"_s,
        u"return"_s, u"short"_s, u"static"_s, u"super"_s, u"switch"_s, u"this"_s, u"throw"_s, u"throws"_s, u"true"_s, u"false"_s, u"try"_s, u"void"_s, u"while"_s};
    if (!good.match(id).hasMatch())
        return false;
    const QStringList words = id.split('.'_L1);
    return std::none_of(words.cbegin(), words.cend(), [](const QString &w) { return taken.contains(w); });
}

// ---- the files it writes

static QString quoted(QString s) // for CMake, C++ and QML alike, but for the $
{
    return s.replace('\\'_L1, "\\\\"_L1).replace('"'_L1, "\\\""_L1);
}

static QString forCMake(const QString &path)
{
    static const QRegularExpression plain("^[A-Za-z0-9_./+-]+$"_L1);
    if (plain.match(path).hasMatch())
        return path;
    return '"'_L1 + quoted(path).replace('$'_L1, "\\$"_L1).replace(';'_L1, "\\;"_L1) + '"'_L1;
}

QString Exporter::wrapper(const QString &page, const QString &title, const QStringList &) const
{
    // As large as the page says, and in its color, which on a phone is seen behind the system's bars.
    const Scan scan(text(page));
    int width = 400, height = 720;
    QString color;
    const int root = scan.root();
    for (int i = scan.blocks[root].token + 1; i + 2 < scan.tokens.size(); ++i) {
        if (scan.in(i) != root || scan.word(i + 1) != ":"_L1 || scan.statement(i, root) != i)
            continue;
        const bool alone = i + 3 >= scan.tokens.size() || scan.tokens[i + 3].newLine || scan.word(i + 3) == ";"_L1 || scan.word(i + 3) == "}"_L1;
        if (!alone)
            continue;
        const int number = scan.word(i + 2).toInt();
        if (scan.word(i) == "width"_L1 && number > 0)
            width = number;
        else if (scan.word(i) == "height"_L1 && number > 0)
            height = number;
        else if (scan.word(i) == "color"_L1 && scan.tokens[i + 2].kind == Scan::Token::String)
            color = "    color: "_L1 + scan.word(i + 2) + '\n'_L1;
    }
    const bool direct = !page.contains('/'_L1) && isType(page);
    const QString inside = direct ? baseOf(page) + " { anchors.fill: parent }"_L1
                                  : "Loader {\n        anchors.fill: parent\n        source: \""_L1 + quoted(page) + "\"\n    }"_L1;
    return "import QtQuick\nimport QtQuick.Controls\n\n// The window around the page. On a phone it fills the screen.\nApplicationWindow {\n"
           "    width: %1\n    height: %2\n    visible: true\n    title: \"%3\"\n%4\n    %5\n}\n"_L1
        .arg(QString::number(width), QString::number(height), quoted(title), color, inside);
}

QString Exporter::write(const Plan &p, const QString &page, const QString &where, const QString &name, const QString &id) const
{
    static const QRegularExpression bad("[\\x00-\\x1f]"_L1), badPlace("[;,<>\"]"_L1);
    if (!p.wrong.isEmpty())
        return p.wrong;
    if (name.trimmed().isEmpty() || name.contains(bad))
        return tr("The app needs a name");
    if (!goodId(id))
        return tr("The ID has to look like org.example.recipes: words of letters and digits, with dots between them");
    const QDir to(QDir(where).filePath(module(name)));
    if (!QFileInfo(where).isDir())
        return tr("There is no folder %1").arg(where);
    if (to.path().contains(badPlace)) // CMake, and what Qt has written for it, divide there
        return tr("Such a project can't be in a folder with a comma or a semicolon in its name");
    if (to.exists() && !to.isEmpty(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
        return tr("There is a folder %1 already, with something in it").arg(to.dirName());
    if (QDir::cleanPath(to.absolutePath() + '/'_L1).startsWith(m_dir.absolutePath() + '/'_L1))
        return tr("Choose a place outside of the folder with the pages");
    QString wrong;
    const auto put = [&](const QString &file, const QByteArray &b) {
        if (!wrong.isEmpty())
            return;
        const QString path = to.filePath(file);
        QSaveFile f(path);
        if (!QDir().mkpath(QFileInfo(path).path()) || !f.open(QIODevice::WriteOnly) || f.write(b) != b.size() || !f.commit())
            wrong = tr("Can't write %1: %2").arg(file, f.errorString());
    };

    const QString uri = module(name), target = "app"_L1 + uri, title = name.trimmed();
    QStringList code = p.code, singletons, apart; // apart: their names are taken by another
    QSet<QString> types, components{u"Quick"_s};
    // The page itself first, so that it keeps its name
    bool twice = false; // some have the same name in different folders
    QStringList hidden; // singletons that the module can't name
    QStringList order = code;
    order.removeOne(page);
    order.prepend(page);
    for (const QString &n : std::as_const(order)) {
        const QString t = text(n);
        for (const Scan::Import &i : Scan(t).imports)
            if (const QString c = partOf(i.module); !c.isEmpty())
                components << c;
        if (!n.endsWith(".qml"_L1, Qt::CaseInsensitive))
            continue;
        if (!isType(n) || types.contains(baseOf(n))) {
            twice = twice || types.contains(baseOf(n));
            apart << n;
            if (isSingleton(t))
                hidden << n;
            continue;
        }
        if (isSingleton(t))
            singletons << n;
        types << baseOf(n);
    }
    QString start = page;
    if (!p.window) {
        QString w = u"AppWindow"_s;
        for (int i = 2; types.contains(w); ++i)
            w = "AppWindow"_L1 + QString::number(i);
        start = w + ".qml"_L1;
        put("qml/"_L1 + start, wrapper(page, title, code).toUtf8());
        code << start;
        components << u"QuickControls2"_s;
        std::sort(code.begin(), code.end());
    }
    for (const QString &n : p.code + p.others)
        put("qml/"_L1 + n, bytes(n));
    QStringList native, includes, headers; // headers: their folders
    for (const QString &n : p.native) {
        const QString in = inProject(p.native, n);
        put(in, bytes(n));
        native << in;
        includes += CppFile::read(text(n)).far;
        if (isHeader(n) && !headers.contains(folderOf(in).chopped(1)))
            headers << folderOf(in).chopped(1);
    }
    for (const QString &m : Native::modules(includes))
        components << m;

    // Qt describes the module's folders by itself, but gets it wrong then. So each folder says what its singletons
    // are, and Qt finds the others by their files, as it does without a module.
    const bool own = twice || !hidden.isEmpty();
    if (own && !native.isEmpty()) { // the folders import the module for the C++ in it, and nothing else must come with that
        hidden += singletons;
        singletons.clear();
        for (const QString &n : std::as_const(code))
            if (n != start && n.endsWith(".qml"_L1, Qt::CaseInsensitive) && !apart.contains(n))
                apart << n;
    }
    QStringList others = p.others;
    if (own) {
        QMap<QString, QString> folders;
        for (const QString &n : singletons + hidden)
            folders[folderOf(n)] += "singleton %1 1.0 %1.qml\n"_L1.arg(baseOf(n));
        for (const QString &n : std::as_const(code))
            if (!native.isEmpty() && !folders[folderOf(n)].contains("import "_L1))
                folders[folderOf(n)].prepend("import %1\n"_L1.arg(uri)); // for the C++
        for (auto i = folders.cbegin(); i != folders.cend(); ++i) {
            put("qml/"_L1 + i.key() + "qmldir"_L1, i.value().toUtf8());
            others << i.key() + "qmldir"_L1;
        }
        std::sort(others.begin(), others.end());
    }

    QStringList sorted(components.cbegin(), components.cend());
    std::sort(sorted.begin(), sorted.end());
    const auto list = [](const QStringList &all, QLatin1StringView space) {
        QString r;
        for (const QString &n : all)
            r += space + forCMake("qml/"_L1 + n) + '\n'_L1;
        return r;
    };
    QString cmake = "cmake_minimum_required(VERSION 3.21)\nproject(%1 VERSION 1.0 LANGUAGES CXX)\n\n"
                    "find_package(Qt6 6.8 REQUIRED COMPONENTS %2)\nqt_standard_project_setup(REQUIRES 6.8)\n%4\n"
                    "qt_add_executable(%3 main.cpp)\n\n"_L1.arg(uri, sorted.join(' '_L1), target, native.isEmpty() ? QString() : u"set(CMAKE_CXX_STANDARD 20)\n"_s);
    if (!singletons.isEmpty())
        cmake += "# Files that begin with \"pragma Singleton\"\nset_source_files_properties(\n"_L1 + list(singletons, "    "_L1)
            + "    PROPERTIES QT_QML_SINGLETON_TYPE TRUE\n)\n"_L1;
    if (!apart.isEmpty())
        cmake += "# Known by their files only: another one has the same name, or a name can't be a type's\nset_source_files_properties(\n"_L1
            + list(apart, "    "_L1) + "    PROPERTIES QT_QML_SKIP_QMLDIR_ENTRY TRUE\n)\n"_L1;
    cmake += "# Each new QML file has to be added here\nqt_add_qml_module(%1\n    URI %2\n%3    QML_FILES\n"_L1.arg(target, uri, own ? u"    NO_GENERATE_EXTRA_QMLDIRS # the files called qmldir are in its place\n"_s : QString()) + list(code, "        "_L1);
    if (!others.isEmpty())
        cmake += "    RESOURCES\n"_L1 + list(others, "        "_L1);
    if (!native.isEmpty()) {
        cmake += "    SOURCES\n"_L1;
        for (const QString &n : std::as_const(native))
            cmake += "        "_L1 + forCMake(n) + '\n'_L1;
    }
    cmake += ")\n\n"_L1;
    if (!headers.isEmpty()) {
        cmake += "target_include_directories(%1 PRIVATE"_L1.arg(target);
        for (const QString &h : std::as_const(headers))
            cmake += ' '_L1 + forCMake(h);
        cmake += ")\n"_L1;
    }
    const auto inQuotes = [](const QString &t) { return quoted(t).replace('$'_L1, "\\$"_L1); };
    cmake += "set_target_properties(%1 PROPERTIES\n    MACOSX_BUNDLE TRUE\n    MACOSX_BUNDLE_BUNDLE_NAME \"%2\"\n    MACOSX_BUNDLE_GUI_IDENTIFIER %3\n"
             "    WIN32_EXECUTABLE TRUE\n    QT_ANDROID_PACKAGE_NAME %3\n    QT_ANDROID_APP_NAME \"%5\"\n)\n"
             "target_link_libraries(%1 PRIVATE %4)\n\n"
             "include(GNUInstallDirs)\ninstall(TARGETS %1\n    BUNDLE DESTINATION .\n    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}\n    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}\n)\n"_L1
                 .arg(target, inQuotes(forXml(title)), id, "Qt6::"_L1 + sorted.join(" Qt6::"_L1), inQuotes(forAndroid(title)));
    put(u"CMakeLists.txt"_s, cmake.toUtf8());

    const bool named = isType(start) && !apart.contains(start);
    const QString load = named ? "engine.loadFromModule(\"%1\", \"%2\");"_L1.arg(uri, baseOf(start))
                               : "engine.load(QUrl(u\"qrc:/qt/qml/%1/qml/%2\"_s));"_L1.arg(uri, quoted(QString::fromLatin1(QUrl::toPercentEncoding(start, "/"_ba))));
    QStringList organization = id.split('.'_L1);
    put(u"main.cpp"_s, ("#include <QGuiApplication>\n#include <QQmlApplicationEngine>\n\nusing namespace Qt::StringLiterals;\n\n"
         "int main(int argc, char *argv[])\n{\n    QGuiApplication app(argc, argv);\n"
         "    QCoreApplication::setOrganizationName(u\"%1\"_s); // Settings needs both names\n    QCoreApplication::setApplicationName(u\"%2\"_s);\n\n"
         "    QQmlApplicationEngine engine;\n    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,\n"
         "                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);\n    %3\n    return app.exec();\n}\n"_L1)
             .arg(organization.size() > 2 ? organization[1] : organization[0], quoted(title), load).toUtf8());
    put(u".gitignore"_s, "build*/\nCMakeLists.txt.user*\n.qtcreator/\n.DS_Store\n"_ba);
    put(u"README.md"_s, tr("# %1\n\nA Qt project, exported from [Facet](https://github.com/deveshrai/facet).\n\n"
        "- **To build it,** open `CMakeLists.txt` in Qt Creator, or in [Quarry](https://github.com/deveshrai/quarry) on Android, choose *Configure Project*, and press the green arrow.\n"
        "- **To go on designing,** open %2 in Facet. Both programs notice when the other one saves.\n"
        "- **A new QML file** has to be added to `QML_FILES` in `CMakeLists.txt`, a C++ file to `SOURCES`, other new files to `RESOURCES`.\n")
        .arg(title, native.isEmpty() ? tr("the folder `qml`") : tr("this folder")).toUtf8());
    return wrong;
}
