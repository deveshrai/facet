// SPDX-License-Identifier: GPL-3.0-or-later
#include "native.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLibraryInfo>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QThread>
#include <QVersionNumber>

#ifndef Q_OS_ANDROID
#include <QProcess>
#endif

using namespace Qt::StringLiterals;

const QString Native::name = u"FacetNative"_s;

static QByteArray hash(const QByteArray &b) { return QCryptographicHash::hash(b, QCryptographicHash::Sha1).toHex().left(16); }

Native::Native(Open open, QObject *parent) : QObject(parent), m_open(std::move(open))
{
    m_pause.setSingleShot(true);
    m_pause.setInterval(600);
    connect(&m_pause, &QTimer::timeout, this, &Native::build);
}

Native::~Native() { stop(); }

void Native::setFolder(const QString &folder, const QStringList &files)
{
    if (folder == m_folder && files == m_files) {
        changed();
        return;
    }
    if (folder != m_folder) {
        stop();
        m_pause.stop();
        m_library.clear();
        m_said.clear();
        m_sources.clear();
        m_once = false;
        m_state = Nothing;
        m_module.clear();
        for (const auto &in : {folder, folder + "/.."_L1})
            if (QFile f(in + "/CMakeLists.txt"_L1); m_module.isEmpty() && f.open(QIODevice::ReadOnly)) {
                static const QRegularExpression uri(R"(\bURI\s+"?([A-Za-z][\w.]*))"_L1);
                m_module = uri.match(QString::fromUtf8(f.read(1'000'000))).captured(1);
            }
    }
    m_folder = folder;
    m_files = files;
    m_known.clear();
    if (files.isEmpty() && m_state == Nothing) {
        emit stateChanged(); // the module's name
        return;
    }
    build();
}

void Native::changed()
{
    m_known.clear();
    if (!m_files.isEmpty())
        m_pause.start();
}

// ---- what there is

QByteArray Native::textOf(const QString &path) const
{
    if (const QByteArray t = m_open(path); !t.isNull())
        return t;
    QFile f(path);
    return f.size() < 5'000'000 && f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

const Native::Source &Native::source(const QString &path)
{
    const QByteArray now = textOf(path);
    const auto it = m_sources.find(path);
    if (it != m_sources.end() && it->text == now)
        return *it;
    CppFile f = CppFile::read(QString::fromUtf8(now));
    if (it != m_sources.end() && !f.whole) { // while a bracket is missing it says little
        f.classes = it->file.classes;
        f.meta = it->file.meta;
    }
    for (CppClass &c : f.classes)
        c.file = path;
    return *m_sources.insert(path, {now, f});
}

const CppTypes &Native::types()
{
    if (!m_known.isEmpty())
        return m_types;
    m_known = "yes";
    QList<CppClass> all;
    QMap<QString, QStringList> roles;
    for (const QString &f : std::as_const(m_files)) {
        const CppFile &c = source(f).file;
        if (!c.program)
            all += c.classes;
        roles.insert(c.roles);
    }
    for (CppClass &c : all)
        if (c.roles.isEmpty())
            c.roles = roles.value(c.name);
    m_types = CppTypes(all);
    return m_types;
}

QHash<QString, QByteArray> Native::standIns()
{
    QHash<QString, QByteArray> r;
    for (const CppClass &c : types().all())
        if (c.meta && !c.name.isEmpty() && c.name[0].isUpper())
            r[(c.qml.isEmpty() ? c.name : c.qml) + (c.singleton ? " singleton"_L1 : ""_L1)] = m_types.standIn(c).toUtf8();
    return r;
}

static int lineOf(const QByteArray &text, int at) { return int(QString::fromUtf8(text).left(at).count('\n'_L1)) + 1; }

Message Native::inHeader(const Message &m)
{
    const QString type = m.file.section('/'_L1, -1).chopped(4);
    for (const CppClass &c : types().all()) {
        if ((c.qml.isEmpty() ? c.name : c.qml) != type)
            continue;
        QList<int> lines;
        m_types.standIn(c, &lines);
        Message r = m;
        r.file = c.file;
        const int at = lines.value(m.line - 1);
        r.line = lineOf(source(c.file).text, at > 0 ? at : c.at);
        return r;
    }
    return m;
}

QString Native::included(const QString &from, const QString &what) const
{
    if (const QString p = QDir::cleanPath(QFileInfo(from).path() + '/'_L1 + what); m_files.contains(p))
        return p;
    for (const QString &f : m_files)
        if (f.endsWith('/'_L1 + what))
            return f;
    return {};
}

// It, and all the files of the folder that it includes
QStringList Native::closure(const QString &path)
{
    QStringList r{path};
    for (qsizetype i = 0; i < r.size(); ++i) {
        const QString at = r[i]; // the list moves
        const QStringList near = source(at).file.near;
        for (const QString &n : near)
            if (const QString p = included(at, n); !p.isEmpty() && !r.contains(p))
                r << p;
    }
    return r;
}

// From the classes that pages can use to the headers they include, the files with their code, and
// so on. The program's main() isn't among them: the preview has its own.
QStringList Native::needed(QStringList *headers)
{
    QStringList r;
    for (const QString &f : std::as_const(m_files)) {
        const CppFile &c = source(f).file;
        if (!c.program && std::any_of(c.classes.cbegin(), c.classes.cend(), [](const CppClass &k) { return !k.qml.isEmpty(); }))
            r << f;
    }
    for (qsizetype i = 0; i < r.size(); ++i) {
        const QStringList more = closure(r[i]);
        for (const QString &f : more)
            if (!r.contains(f))
                r << f;
        if (!isHeader(r[i]))
            continue;
        for (const QString &f : std::as_const(m_files))
            if (!isHeader(f) && !r.contains(f)) {
                const CppFile &c = source(f).file;
                if (!c.program && std::any_of(c.near.cbegin(), c.near.cend(), [&](const QString &n) { return included(f, n) == r[i]; }))
                    r << f;
            }
    }
    QStringList code;
    for (const QString &f : std::as_const(r))
        (isHeader(f) ? *headers : code) << f;
    std::sort(code.begin(), code.end());
    std::sort(headers->begin(), headers->end());
    return code;
}

QStringList Native::modules(const QStringList &includes)
{
    static const QHash<QString, QString> of = [] {
        QHash<QString, QString> r;
        QFile f(u":/qt/qml/Facet/src/editor/headers.txt"_s);
        if (f.open(QIODevice::ReadOnly))
            for (const QByteArray &line : f.readAll().split('\n'))
                if (const qsizetype colon = line.indexOf(':'); colon > 0)
                    for (const QByteArray &c : line.sliced(colon + 1).split(' '))
                        if (!c.isEmpty())
                            r.insert(QString::fromUtf8(c).toLower(), QString::fromUtf8(line.first(colon)));
        return r;
    }();
    QStringList r;
    for (const QString &i : includes) {
        QString m;
        if (const qsizetype slash = i.indexOf('/'_L1); slash > 2 && i.startsWith("Qt"_L1))
            m = i.sliced(2, slash - 2);
        else // <QSqlDatabase>, <qsqldatabase.h>
            m = of.value(i.toLower().remove(".h"_L1));
        if (!m.isEmpty() && !r.contains(m))
            r << m;
    }
    std::sort(r.begin(), r.end());
    return r;
}

// ---- may it, and can it

bool Native::allowed() const
{
    if (m_once)
        return true;
    const QString own = QFileInfo(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).canonicalFilePath();
    if (!own.isEmpty() && (m_folder + '/'_L1).startsWith(own + '/'_L1))
        return true;
    const QStringList all = QSettings().value("cppFolders"_L1).toStringList();
    return std::any_of(all.cbegin(), all.cend(), [this](const QString &f) { return (m_folder + '/'_L1).startsWith(f + '/'_L1); });
}

void Native::trust(const QString &folder)
{
    QSettings s;
    QStringList all = s.value("cppFolders"_L1).toStringList();
    all.removeAll(folder);
    all.prepend(folder);
    s.setValue("cppFolders"_L1, all.mid(0, 200));
}

void Native::allow()
{
    if (m_folder.isEmpty())
        return;
    if (!allowed())
        trust(m_folder);
    m_once = true;
    again();
}

void Native::again()
{
    m_looked = false;
    m_known.clear();
    if (m_state == Failed || m_state == Missing || m_state == Asking)
        m_state = Nothing;
    build();
}

void Native::setState(State s)
{
    m_state = s;
    emit stateChanged();
}

Message Native::mistake() const
{
    for (const Message &m : m_said)
        if (m.wrong)
            return m;
    return {};
}

#ifdef Q_OS_ANDROID
Native::Kit Native::findKit()
{
    Kit k;
    k.missing = tr("There is no compiler on this device");
    return k;
}
void Native::compile(const QStringList &, const QStringList &) {}
void Native::stop() {}
#else

Native::Kit Native::findKit()
{
    Kit k;
#ifdef Q_OS_MACOS
    const QVersionNumber mine = QVersionNumber::fromString(QLatin1StringView(qVersion()));
    QStringList places{qEnvironmentVariable("FACET_QT"), QSettings().value("qt"_L1).toString(), QLibraryInfo::path(QLibraryInfo::PrefixPath)};
    for (const QString &top : {QDir::homePath() + "/Qt"_L1, u"/opt/Qt"_s})
        for (const QString &v : QDir(top).entryList({"6.*"_L1}, QDir::Dirs, QDir::Name | QDir::Reversed))
            places << top + '/'_L1 + v + "/macos"_L1;
    places << u"/opt/homebrew"_s << u"/usr/local"_s;
    QVersionNumber best;
    for (const QString &p : std::as_const(places)) {
        if (p.isEmpty())
            continue;
        QFile info(p + "/lib/QtCore.framework/Versions/A/Resources/Info.plist"_L1);
        const QString tools = QFileInfo::exists(p + "/libexec/moc"_L1) ? p + "/libexec"_L1 : p + "/share/qt/libexec"_L1;
        if (!QFileInfo::exists(tools + "/moc"_L1) || !QFileInfo::exists(tools + "/qmltyperegistrar"_L1) || !info.open(QIODevice::ReadOnly))
            continue;
        static const QRegularExpression version(R"(<key>CFBundleShortVersionString</key>\s*<string>([\d.]+))"_L1);
        QVersionNumber v = QVersionNumber::fromString(version.match(QString::fromUtf8(info.readAll())).captured(1));
        if (v.segmentCount() < 3) // only 6.12 is in there
            for (const QString &part : p.split('/'_L1))
                if (const auto n = QVersionNumber::fromString(part); n.segmentCount() == 3)
                    v = n;
        // What is made with an older Qt runs with a newer one, but not the other way round
        if (v.majorVersion() != 6 || v.minorVersion() < 5 || v.minorVersion() > mine.minorVersion() || (!best.isNull() && v <= best))
            continue;
        best = v;
        const bool brew = !tools.startsWith(p + "/libexec"_L1);
        k.libs = p + "/lib"_L1;
        k.headers = p + "/include"_L1;
        k.tools = tools;
        k.metatypes = p + (brew ? "/share/qt/metatypes"_L1 : "/metatypes"_L1);
        k.plugins = p + (brew ? "/share/qt/plugins"_L1 : "/plugins"_L1);
        if (v.minorVersion() == mine.minorVersion())
            break;
    }
    if (qEnvironmentVariableIntValue("FACET_NO_COMPILER")) { // for the tests
        k.missing = u"FACET_NO_COMPILER"_s;
        return k;
    }
    // /usr/bin/clang++ is always there, but asks to install something if there is nothing behind it
    QProcess select;
    select.start(u"/usr/bin/xcode-select"_s, {u"-p"_s});
    const bool xcode = select.waitForFinished(3000) && select.exitCode() == 0 && QFileInfo(QString::fromUtf8(select.readAllStandardOutput()).trimmed()).isDir();
    if (xcode)
        k.compiler = u"/usr/bin/clang++"_s;
    if (k.libs.isEmpty() && !xcode)
        k.missing = tr("Building C++ needs Qt %1 and Apple's command line tools").arg(mine.toString());
    else if (k.libs.isEmpty())
        k.missing = tr("Building C++ needs Qt %1 on this Mac, in %2").arg(mine.toString(), u"~/Qt"_s);
    else if (!xcode)
        k.missing = tr("Building C++ needs Apple's command line tools: xcode-select --install");
#else
    k.missing = tr("Facet can't build C++ on this system yet");
#endif
    return k;
}

void Native::stop()
{
    m_jobs.clear();
    m_then = {};
    for (QProcess *p : std::exchange(m_running, {})) {
        p->disconnect(this);
        p->kill();
        p->waitForFinished(500);
        p->deleteLater();
    }
}

QString Native::shadow(const QString &path) const { return m_place + "/src/"_L1 + QDir(m_folder).relativeFilePath(path); }

static bool put(const QString &path, const QByteArray &text)
{
    if (QFile f(path); f.open(QIODevice::ReadOnly) && f.readAll() == text)
        return true;
    QDir().mkpath(QFileInfo(path).path());
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(text) == text.size();
}

void Native::compile(const QStringList &sources, const QStringList &headers)
{
    m_place = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/cpp/"_L1 + QString::fromLatin1(hash(m_folder.toUtf8()));
    for (const auto &d : {"/src"_L1, "/gen"_L1, "/obj"_L1, "/lib"_L1})
        QDir().mkpath(m_place + d);
    // Copies, because what isn't saved yet counts too
    QStringList files = sources + headers, far, dirs;
    for (const QString &f : std::as_const(files)) {
        const Source &s = source(f);
        if (!put(shadow(f), s.text)) {
            fail(tr("Can't write into %1").arg(m_place));
            return;
        }
        far += s.file.far;
        if (isHeader(f)) // <Name.h>, also from the folders above it
            for (QString d = QFileInfo(f).path(); d.startsWith(m_folder); d = QFileInfo(d).path())
                if (!dirs.contains(d))
                    dirs << d;
    }
    QStringList modules{u"Core"_s, u"Gui"_s, u"Qml"_s, u"Quick"_s, u"Network"_s};
    for (const QString &m : Native::modules(far))
        if (!modules.contains(m))
            modules << m;

    QStringList search{"-F"_L1 + m_kit.libs, "-I"_L1 + m_kit.headers, "-I"_L1 + m_kit.headers + "/QtQmlIntegration"_L1}, frameworks{"-F"_L1 + m_kit.libs};
    for (const QString &m : std::as_const(modules)) {
        const QString f = m_kit.libs + "/Qt"_L1 + m + ".framework"_L1;
        if (!QFileInfo::exists(f + "/Headers"_L1))
            continue; // the compiler tells which file isn't there
        search << "-I"_L1 + f + "/Headers"_L1;
        // <rhi/qrhi.h>, which Qt promises little about, but people use
        for (const QString &v : QDir(f + "/Headers"_L1).entryList({"6.*"_L1}, QDir::Dirs))
            search << "-I"_L1 + f + "/Headers/"_L1 + v << "-I"_L1 + f + "/Headers/"_L1 + v + "/Qt"_L1 + m;
        frameworks << u"-framework"_s << "Qt"_L1 + m;
    }
    for (const QString &d : std::as_const(dirs))
        search << "-I"_L1 + shadow(d);
    for (const QString &d : std::as_const(dirs)) // for what isn't C++
        search << "-I"_L1 + d;
    search << "-I"_L1 + m_place + "/gen"_L1;
    const QString arch = QSysInfo::buildCpuArchitecture() == "x86_64"_L1 ? u"x86_64"_s : u"arm64"_s;
    const QStringList target{u"-arch"_s, arch, u"-mmacosx-version-min=14.4"_s};
    const QStringList flags = target + QStringList{u"-std=c++20"_s, u"-fPIC"_s, u"-O0"_s, u"-Wall"_s, u"-Wextra"_s, u"-fno-color-diagnostics"_s, u"-fno-caret-diagnostics"_s, u"-ferror-limit=30"_s,
        u"-DQT_MESSAGELOGCONTEXT"_s, "-fmacro-prefix-map="_L1 + m_place + "/src/="_L1 + m_folder + '/'_L1} + search;
    const QByteArray base = (flags + frameworks + QStringList{m_kit.tools}).join('\n'_L1).toUtf8();

    const auto key = [&](const QString &file, const QByteArray &more) {
        QByteArray all = base + more;
        for (const QString &f : closure(file))
            all += f.toUtf8() + '\n' + source(f).text;
        return QString::fromLatin1(hash(all));
    };

    // moc, for the headers with Q_OBJECT, and .cpp files that include what it makes of them
    QList<Job> first;
    QStringList made, describes;
    QByteArray together;
    for (const QString &f : std::as_const(files)) {
        if (!source(f).file.meta)
            continue;
        const bool header = isHeader(f);
        const QString base = QFileInfo(f).completeBaseName();
        const QString out = header ? m_place + "/gen/moc_"_L1 + base + '_'_L1 + key(f, "moc") + ".cpp"_L1 : m_place + "/gen/"_L1 + base + ".moc"_L1;
        if (!header) {
            if (!source(f).file.near.contains(base + ".moc"_L1)) {
                m_said << Message{tr("Q_OBJECT in a .cpp file needs #include \"%1.moc\" at its end").arg(base), f, 1, 1, true};
                done(Failed);
                return;
            }
            QFile::remove(out);
        }
        first << Job{m_kit.tools + "/moc"_L1, search + QStringList{u"--output-json"_s, u"-o"_s, out, shadow(f)}, out};
        describes << out + ".json"_L1;
        if (header)
            together += "#include \"" + QFileInfo(out).fileName().toUtf8() + "\"\n";
    }
    const QString mark = QString::fromLatin1(hash(describes.join('\n'_L1).toUtf8() + base));
    const QString json = m_place + "/gen/types_"_L1 + mark + ".json"_L1, registers = m_place + "/gen/register_"_L1 + mark + ".cpp"_L1, unit = m_place + "/gen/all_"_L1 + mark + ".cpp"_L1;
    put(unit, together + "#include \"" + QFileInfo(registers).fileName().toUtf8() + "\"\n"
        "extern \"C\" __attribute__((visibility(\"default\"))) void facet_register() { qml_register_types_" + name.toUtf8() + "(); }\n");
    QStringList foreign;
    for (const QString &m : std::as_const(modules))
        for (const QString &f : QDir(m_kit.metatypes).entryList({"qt6"_L1 + m.toLower() + "_*metatypes.json"_L1}))
            foreign << m_kit.metatypes + '/'_L1 + f;

    QList<Job> second;
    QStringList objects;
    QByteArray all;
    for (const QString &f : sources) {
        const QString o = m_place + "/obj/"_L1 + key(f, "o") + ".o"_L1;
        objects << o;
        second << Job{m_kit.compiler, flags + QStringList{u"-c"_s, shadow(f), u"-o"_s, o}, o};
        all += o.toUtf8();
    }
    const QString o = m_place + "/obj/"_L1 + mark + ".o"_L1;
    objects << o;
    second << Job{m_kit.compiler, flags + QStringList{u"-w"_s, u"-c"_s, unit, u"-o"_s, o}, o};
    const QString library = m_place + "/lib/lib"_L1 + QString::fromLatin1(hash(all + o.toUtf8() + frameworks.join(' '_L1).toUtf8())) + ".dylib"_L1;
    if (QFileInfo::exists(library)) {
        m_library = library;
        done(Ready);
        return;
    }
    setState(Building);
    m_wrong = false;
    run(first, [=] {
        run({{m_kit.tools + "/moc"_L1, QStringList{u"--collect-json"_s, u"-o"_s, json} + describes, json}}, [=] {
            run({{m_kit.tools + "/qmltyperegistrar"_L1, QStringList{u"-o"_s, registers, u"--import-name"_s, name, u"--major-version"_s, u"1"_s, u"--minor-version"_s, u"0"_s,
                                                                     u"--foreign-types"_s, foreign.join(','_L1), json}, registers}}, [=] {
                run(second, [=] {
                    run({{m_kit.compiler, target + QStringList{u"-dynamiclib"_s, u"-o"_s, library, u"-install_name"_s, library, "-Wl,-rpath,"_L1 + m_kit.libs} + frameworks + objects, library}}, [=] {
                        m_library = library;
                        // What was made for earlier versions
                        const QStringList keep = objects + QStringList{library, json, registers, unit} + describes;
                        const QDateTime old = QDateTime::currentDateTime().addDays(-1);
                        for (const auto &d : {"/gen"_L1, "/obj"_L1, "/lib"_L1})
                            for (const QFileInfo &f : QDir(m_place + d).entryInfoList(QDir::Files))
                                if (f.lastModified() < old && !keep.contains(f.filePath()) && !keep.contains(f.filePath() + ".json"_L1))
                                    QFile::remove(f.filePath());
                        done(Ready);
                    });
                });
            });
        });
    });
}

void Native::run(const QList<Job> &jobs, std::function<void()> then)
{
    m_jobs.clear();
    for (const Job &j : jobs)
        if (!QFileInfo::exists(j.makes))
            m_jobs << j;
    m_then = std::move(then);
    next();
}

void Native::next()
{
    const int most = qMax(1, QThread::idealThreadCount() / 2);
    while (!m_wrong && !m_jobs.isEmpty() && m_running.size() < most) {
        const Job j = m_jobs.takeFirst();
        auto *p = new QProcess(this);
        p->setProcessChannelMode(QProcess::MergedChannels);
        p->setWorkingDirectory(m_place);
        const auto ended = [this, p, j](bool good) {
            if (!m_running.removeOne(p))
                return;
            const QByteArray out = p->readAll();
            read(out);
            if (!good) {
                QFile::remove(j.makes); // half of it
                m_wrong = true;
                if (mistake().text.isEmpty())
                    m_said << Message{out.trimmed().isEmpty() ? tr("%1: %2").arg(QFileInfo(j.program).fileName(), p->errorString()) : QString::fromUtf8(out.trimmed()), {}, 0, 1, true};
            }
            p->deleteLater();
            next();
        };
        connect(p, &QProcess::finished, this, [ended](int code, QProcess::ExitStatus s) { ended(code == 0 && s == QProcess::NormalExit); });
        connect(p, &QProcess::errorOccurred, this, [ended](QProcess::ProcessError e) {
            if (e == QProcess::FailedToStart)
                ended(false);
        });
        m_running << p;
        p->start(j.program, j.arguments);
    }
    if (!m_running.isEmpty())
        return;
    if (m_wrong) {
        m_jobs.clear();
        done(Failed);
    } else if (const auto then = std::exchange(m_then, {})) {
        then();
    }
}
#endif

void Native::fail(const QString &what)
{
    m_said << Message{what, {}, 0, 1, true};
    done(Failed);
}

void Native::done(State s) { setState(s); }

// What the compiler, the linker and moc say, with the places in the files themselves
void Native::read(const QByteArray &output)
{
    static const QRegularExpression place(R"(^(/.+?):(\d+)(?::\d+)?: (?:(fatal error|error|warning|Error|Warning): )(.*)$)"_L1),
        missing(R"x(^  "(.+)", referenced from:$)x"_L1), option(R"( \[-W[^\]]*\]$)"_L1);
    const auto add = [this](const Message &m) {
        if (Message::find(m_said, m) < 0 && m_said.size() < 200)
            m_said << m;
    };
    for (const QString &l : QString::fromUtf8(output).split('\n'_L1)) {
        if (const auto m = place.match(l); m.hasMatch()) {
            QString file = m.captured(1);
            if (const QString in = m_place + "/src/"_L1; file.startsWith(in))
                file = m_folder + '/'_L1 + file.sliced(in.size());
            const bool wrong = m.captured(3).endsWith("rror"_L1);
            if (!wrong && !file.startsWith(m_folder + '/'_L1))
                continue; // Qt's own
            add({m.captured(4).remove(option), file, m.captured(2).toInt(), 1, wrong});
        } else if (const auto u = missing.match(l); u.hasMatch()) {
            const QString full = u.captured(1), before = full.section('('_L1, 0, 0);
            const QString in = before.section("::"_L1, -2, -2), function = before.section("::"_L1, -1);
            Message w{tr("%1 is declared, but its code is missing").arg(full), {}, 0, 1, true};
            if (full.startsWith("vtable for "_L1))
                w.text = tr("A virtual function of %1 is declared, but its code is missing").arg(full.sliced(11));
            if (const CppClass *c = types().byName(in)) {
                w.file = c->file;
                int at = c->at;
                const QByteArray &t = source(c->file).text;
                for (const auto *all : {&c->methods, &c->signals_})
                    for (const CppClass::Member &f : *all)
                        if (f.name == function)
                            at = f.at;
                if (at == c->at)
                    if (const qsizetype i = QString::fromUtf8(t).indexOf(QRegularExpression("\\b"_L1 + QRegularExpression::escape(function) + "\\s*\\("_L1), c->at); i > 0)
                        at = int(i);
                w.line = lineOf(t, at);
            }
            add(w);
        }
    }
}

void Native::build()
{
    m_pause.stop();
    stop();
    m_known.clear();
    types();
    emit typesChanged();
    QStringList headers;
    const QStringList sources = needed(&headers);
    m_said.clear();
    if (sources.isEmpty() && headers.isEmpty()) {
        m_library.clear();
        done(Nothing);
        return;
    }
    if (!m_looked) {
        m_kit = findKit();
        m_missing = m_kit.missing;
        m_looked = true;
    }
    if (!m_missing.isEmpty())
        done(Missing);
    else if (!allowed())
        done(Asking);
    else
        compile(sources, headers);
}
