// SPDX-License-Identifier: GPL-3.0-or-later
#include "workspace.h"
#include "completer.h"
#include "toolbox.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFontInfo>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextBlock>
#include <QTextCursor>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

// The program that shows the preview: this one, except in the tests.
static QString program()
{
    const QString other = qEnvironmentVariable("FACET_VIEWER");
    return other.isEmpty() ? QCoreApplication::applicationFilePath() : other;
}

Workspace::Workspace(QObject *parent)
    : QObject(parent),
      m_native([this](const QString &path) {
          const File *f = opened(path);
          return f ? f->bytes() : QByteArray();
      }),
      m_session(program())
{
    connect(&m_native, &Native::stateChanged, this, &Workspace::lookAtCpp);
    connect(&m_native, &Native::typesChanged, this, &Workspace::ownToolsChanged);
    connect(this, &Workspace::currentChanged, this, &Workspace::ownToolsChanged);
    connect(&m_hints, &Hints::ready, this, &Workspace::hintsReady);
    connect(&m_session, &Session::stateChanged, this, &Workspace::runningChanged);
    connect(&m_session, &Session::problemChanged, this, [this] { markProblem(); emit problemChanged(); });
    connect(&m_session, &Session::crashedAndBack, this, &Workspace::crashedAndBack);
    connect(&m_session, &Session::said, &m_messages, [this](QList<Message> all) {
        for (Message &m : all)
            if (m.file.contains('/' + Session::standInFolder + '/'))
                m = m_native.inHeader(m);
        m_messages.add(all);
    });
    connect(&m_session, &Session::silent, &m_messages, &Messages::begin);
    m_keep.setSingleShot(true);
    m_keep.setInterval(500);
    connect(&m_keep, &QTimer::timeout, this, &Workspace::keepDrafts);
    // Android may end it any time once it's in the background, without a word.
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState s) {
        if (s != Qt::ApplicationActive)
            keepDrafts();
    });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &Workspace::list);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this](const QString &path) {
        // Another program saved it. What isn't saved here stays as it is.
        QTimer::singleShot(100, this, [this, path] {
            if (QFile::exists(path))
                m_watcher.addPath(path); // saving often means a new file in its place
            for (File *f : std::as_const(m_files))
                if (f->path() == path)
                    f->lookAtDisk();
        });
    });
}

Workspace::~Workspace() { keepDrafts(); }

void Workspace::keepDrafts()
{
    m_keep.stop();
    const QSet<File *> edited = std::exchange(m_edited, {});
    if (m_discarded)
        return;
    for (File *f : edited) {
        if (!f->modified())
            m_drafts.remove(f->path());
        else if (!m_drafts.write(f->draft()))
            m_edited << f; // with the next change, perhaps
    }
}

QStringList Workspace::restore()
{
    QStringList names;
    const QList<Draft> left = m_drafts.left(mobile());
    for (const Draft &d : left) {
        if (m_folder.isEmpty())
            setFolder(QFileInfo(d.path).path());
        if (const File *f = openFile(d.path, &d); f && f->modified())
            names << f->name();
    }
    keepDrafts(); // as its own, before the others go
    if (m_edited.isEmpty())
        m_drafts.forgetLeft();
    return names;
}

void Workspace::discard()
{
    m_discarded = true;
    for (File *f : std::as_const(m_files))
        m_drafts.remove(f->path());
}

QFont Workspace::font() const
{
    QFont f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    f.setPointSizeF(qMax(13., QFontInfo(f).pointSizeF()) + m_textSize);
    return f;
}

void Workspace::setTextSize(qreal s)
{
    if (qFuzzyCompare(s + 100, m_textSize + 100))
        return;
    m_textSize = s;
    for (File *f : std::as_const(m_files))
        f->text()->setDefaultFont(font());
    emit fontChanged();
}

void Workspace::setEditor(QQuickTextDocument *e)
{
    m_editor = e;
    if (m_current)
        inEditor(m_current->text());
    if (e)
        e->parent()->installEventFilter(this);
    emit editorChanged();
}

void Workspace::inEditor(QTextDocument *d)
{
    m_editor->setTextDocument(d);
    // Qt keeps the lines of the document before it, and drew those below what is written next.
    QMetaObject::invokeMethod(m_editor->parent(), "updateWholeDocument");
}

bool Workspace::modified() const
{
    return std::any_of(m_files.cbegin(), m_files.cend(), [](File *f) { return f->modified(); });
}

void Workspace::setProblem(const QString &p)
{
    m_problem = p;
    emit problemChanged();
}

Message Workspace::compilerMistake() const { return m_native.state() == Native::Failed ? m_native.mistake() : Message(); }

// What Facet itself couldn't do, then what the compiler says, then the preview
QString Workspace::problem() const
{
    if (!m_problem.isEmpty())
        return m_problem;
    const Message m = compilerMistake();
    if (m.text.isEmpty() && m_native.building() && !m_session.unreadable())
        return {}; // a page may name what is just being built
    return m.text.isEmpty() ? m_session.problem() : m.text.section('\n', 0, 0);
}

QString Workspace::problemName() const
{
    const Message m = compilerMistake();
    return !m_problem.isEmpty() ? QString() : QFileInfo(m.text.isEmpty() ? m_session.problemFile() : m.file).fileName();
}

int Workspace::problemLine() const
{
    const Message m = compilerMistake();
    return !m_problem.isEmpty() ? 0 : m.text.isEmpty() ? m_session.problemLine() : m.line;
}

void Workspace::markProblem()
{
    const Message m = compilerMistake();
    for (File *f : std::as_const(m_files))
        f->setWrongLine(f->path() == m_session.problemFile() ? m_session.problemLine() : f->path() == m.file ? m.line : 0);
}

// ---- C++

void Workspace::lookAtCpp()
{
    const Native::State s = m_native.state();
    if (s != Native::Building)
        m_messages.setBuilt(m_native.said());
    // Until there is something new, the preview goes on with what it has
    if (s != Native::Building || !m_native.library().isEmpty()) {
        Session::Native n;
        n.also = m_native.module();
        n.folder = m_native.folder();
        for (const QString &p : std::as_const(m_names))
            if (!n.also.isEmpty() && p.endsWith(".qml"))
                n.pages << p;
        if (!m_native.library().isEmpty()) {
            n.library = m_native.library();
            n.module = Native::name;
            n.plugins = m_native.plugins();
        } else {
            n.standIns = m_native.standIns();
        }
        m_standIns = !n.standIns.isEmpty();
        if (s != Native::Building)
            m_session.setNative(n);
        if (std::exchange(m_waiting, false))
            m_session.show(m_previewed, m_waitGeometry, m_waitAgain);
    }
    markProblem();
    emit cppChanged();
    emit problemChanged();
}

QString Workspace::pageToShow() const
{
    if (!m_previewed.isEmpty() && m_previewed.startsWith(m_folder + '/') && QFileInfo::exists(m_previewed))
        return m_previewed;
    QString page;
    for (const QString &n : m_names)
        if (n.endsWith("main.qml", Qt::CaseInsensitive))
            return m_folder + '/' + n;
        else if (page.isEmpty() && n.endsWith(".qml"))
            page = m_folder + '/' + n;
    return page;
}

void Workspace::refresh()
{
    m_session.refresh();
    if (m_native.state() != Native::Nothing)
        m_native.changed();
}

QUrl Workspace::url(const QString &path) const { return QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath()); }

bool Workspace::mobile()
{
#ifdef Q_OS_ANDROID
    return true;
#else
    return qEnvironmentVariableIntValue("FACET_MOBILE") != 0;
#endif
}

QString Workspace::sharedPath(const QUrl &picked)
{
    if (picked.host() != "com.android.externalstorage.documents")
        return {};
    // /tree/primary%3ADocuments%2Fapp, /document/1A2B-3C4D%3Aapp%2FMain.qml, or one after the other
    const QStringList parts = picked.path(QUrl::FullyEncoded).split('/', Qt::SkipEmptyParts);
    if (parts.size() < 2)
        return {};
    const QString id = QUrl::fromPercentEncoding(parts.last().toUtf8());
    const qsizetype colon = id.indexOf(':');
    if (colon < 0)
        return {};
    const QString volume = id.left(colon), rest = id.mid(colon + 1);
    return QDir::cleanPath((volume == "primary" ? QStringLiteral("/storage/emulated/0") : "/storage/" + volume) + '/' + rest);
}

bool Workspace::mayReadShared() const
{
#ifdef Q_OS_ANDROID
    return QJniObject::callStaticMethod<jboolean>("io/github/deveshrai/facet/Shared", "allowed", "(Landroid/content/Context;)Z",
                                                  QNativeInterface::QAndroidApplication::context().object());
#else
    return true;
#endif
}

void Workspace::askForShared()
{
#ifdef Q_OS_ANDROID
    QJniObject::callStaticMethod<void>("io/github/deveshrai/facet/Shared", "ask", "(Landroid/content/Context;)V",
                                       QNativeInterface::QAndroidApplication::context().object());
#endif
}

bool Workspace::open(const QUrl &url)
{
    if (url.scheme() == "content" && sharedPath(url).isEmpty()) {
        setProblem(tr("Facet can open files in the device's shared folders and on cards, not from there"));
        return false;
    }
    const QFileInfo info(url.scheme() == "content" ? sharedPath(url) : url.isLocalFile() ? url.toLocalFile() : url.toString());
    if (!info.exists()) {
        setProblem(tr("There is no %1").arg(info.filePath()));
        return false;
    }
    const QString path = info.canonicalFilePath();
    if (info.isDir()) {
        setFolder(path);
        // Main.qml is where most apps start.
        const auto main = std::find_if(m_names.cbegin(), m_names.cend(), [](const QString &n) { return n.endsWith("main.qml", Qt::CaseInsensitive); });
        const auto page = std::find_if(m_names.cbegin(), m_names.cend(), [](const QString &n) { return n.endsWith(".qml", Qt::CaseInsensitive); });
        if (m_names.isEmpty())
            setProblem(tr("There are no QML files in %1").arg(info.fileName()));
        else
            openName(main != m_names.cend() ? *main : page != m_names.cend() ? *page : m_names.first());
        leaveOthers();
        return !m_names.isEmpty();
    }
    if (m_folder.isEmpty() || !path.startsWith(m_folder + '/'))
        setFolder(info.canonicalPath());
    const bool opened = openFile(path);
    leaveOthers();
    return opened;
}

// Files of the folder before this one close, unless there are changes in them.
void Workspace::leaveOthers()
{
    for (File *f : QList<File *>(m_files))
        if (f != m_current && !f->modified() && !f->path().startsWith(m_folder + '/'))
            close(f);
}

void Workspace::openSample()
{
    const QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/Samples");
    dir.mkpath(".");
    const QString path = dir.filePath("Counter.qml");
    if (!QFile::exists(path)) {
        QFile::copy(":/qt/qml/Facet/samples/Counter.qml", path);
        QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner);
    }
    open(QUrl::fromLocalFile(path));
}

void Workspace::setFolder(const QString &path)
{
    if (m_folder == path)
        return;
    if (!m_folder.isEmpty() && !m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    m_folder = path;
    list();
}

void Workspace::list()
{
    // Not into build folders and hidden ones, and not forever, should it be the home folder.
    QStringList names, folders{m_folder};
    for (qsizetype i = 0; i < folders.size() && folders.size() < 200 && names.size() < 2000; ++i) {
        const QDir d(folders[i]);
        for (const QFileInfo &f : d.entryInfoList({"*.qml", "*.js", "*.mjs", "*.h", "*.hpp", "*.hh", "*.hxx", "*.cpp", "*.cc", "*.cxx"}, QDir::Files, QDir::Name))
            names << QDir(m_folder).relativeFilePath(f.filePath());
        for (const QFileInfo &f : d.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name))
            if (!f.fileName().startsWith("build") && !f.fileName().endsWith(".app") && f.fileName() != "node_modules")
                folders << f.filePath();
    }
    m_watcher.addPaths(folders);
    m_names = names;
    QStringList code;
    for (const QString &n : std::as_const(names))
        if (isCpp(n))
            code << m_folder + '/' + n;
    emit folderChanged();
    m_native.setFolder(m_folder, code);
}

void Workspace::openName(const QString &name) { openFile(m_folder + '/' + name); }

File *Workspace::openFile(const QString &path, const Draft *draft)
{
    for (File *f : std::as_const(m_files)) {
        if (f->path() == path) {
            setProblem({});
            if (draft && !f->modified() && f->restore(*draft)) {
                f->isCode() ? m_native.changed() : m_session.setText(path, f->plain());
                if (f == m_current)
                    emit currentChanged(f->cursor);
            }
            show(f);
            return f;
        }
    }
    auto *f = new File(path, this);
    f->text()->setDefaultFont(font());
    if (draft) {
        if (!f->restore(*draft)) {
            delete f; // it was saved after all
            return nullptr;
        }
    } else if (!f->load()) {
        setProblem(tr("Can't open %1: %2").arg(f->name(), f->error()));
        delete f;
        return nullptr;
    }
    setProblem({});
    const auto keep = [this, f] {
        m_edited << f;
        if (!m_keep.isActive()) // not only when the typing pauses
            m_keep.start();
    };
    connect(f, &File::modifiedChanged, this, &Workspace::modifiedChanged);
    connect(f, &File::modifiedChanged, this, keep);
    // A change in several places, or taking one back, can leave lines drawn where they were before.
    connect(f->text(), &QTextDocument::blockCountChanged, this, [this, f] {
        if (f == m_current && m_editor)
            QMetaObject::invokeMethod(m_editor->parent(), "updateWholeDocument", Qt::QueuedConnection);
    });
    connect(f, &File::edited, this, keep);
    if (draft)
        keep();
    connect(f, &File::changed, this, [this, f] {
        if (f->isCode())
            m_native.changed();
        else
            m_session.setText(f->path(), f->plain());
    });
    m_watcher.addPath(path);
    m_files << f;
    if (!f->isCode())
        m_session.setText(path, f->plain());
    else if (draft)
        m_native.changed();
    emit filesChanged();
    show(f);
    return f;
}

void Workspace::show(File *f)
{
    if (f == m_current)
        return;
    m_current = f;
    m_closers.clear();
    if (m_editor && f)
        inEditor(f->text());
    markProblem();
    if (f && f->isCode())
        m_hints.warm(f->path(), f->plain());
    emit currentChanged(f ? f->cursor : 0);
}

void Workspace::close(File *f)
{
    const qsizetype i = m_files.indexOf(f);
    if (i < 0)
        return;
    if (f == m_current) {
        File *next = m_files.size() > 1 ? m_files[i > 0 ? i - 1 : 1] : nullptr;
        if (!next && m_editor)
            inEditor(new QTextDocument(this)); // the editor always needs one
        show(next);
    }
    m_files.removeAt(i);
    m_watcher.removePath(f->path());
    m_edited.remove(f);
    m_drafts.remove(f->path());
    if (f->isCode())
        m_native.changed(); // changes that were thrown away
    else
        m_session.forget(f->path());
    f->disconnect(this); // it may have a last word about its text waiting
    f->deleteLater();
    emit filesChanged();
    emit modifiedChanged();
}

bool Workspace::save(File *f)
{
    if (!f)
        return false;
    if (m_autoTidy) {
        const QString t = f->plain();
        const Scan::Language l = f->isCode() ? Scan::Cpp : Scan::Qml;
        if (Edits::whole(Scan(t, l))) // with a bracket missing, too much would move
            Edits::tidy(f->text(), t, {0, int(t.size())}, l);
    }
    if (!f->save()) {
        setProblem(tr("Can't save %1: %2").arg(f->name(), f->error()));
        return false;
    }
    setProblem({});
    return true;
}

bool Workspace::saveAll()
{
    return std::all_of(m_files.cbegin(), m_files.cend(), [this](File *f) { return !f->modified() || save(f); });
}

void Workspace::preview(File *f, const QRect &geometry)
{
    if (f)
        m_previewed = f->path().endsWith(".qml", Qt::CaseInsensitive) ? f->path() : pageToShow();
    if (m_previewed.isEmpty())
        return;
    emit previewedChanged();
    if (!m_previewed.startsWith(m_folder + '/')) // a file left open from another folder: with what is beside it
        setFolder(QFileInfo(m_previewed).path());
    if (m_native.building() && m_native.library().isEmpty()) {
        m_waiting = true;
        m_waitGeometry = geometry;
        m_waitAgain = !f;
        return;
    }
    m_session.show(m_previewed, geometry, !f);
}

void Workspace::look(int width, int height, int scheme) { m_session.setLook({width, height}, Session::Scheme(scheme)); }

// What can't be shown comes first, then what went wrong in what is shown.
int Workspace::goToProblem()
{
    if (const Message m = compilerMistake(); m.line > 0)
        return goTo(m.file, m.line);
    if (m_session.problemLine() > 0)
        return goTo(m_session.problemFile(), m_session.problemLine());
    return goTo(m_messages.newestMistake().file, m_messages.troubleLine());
}

int Workspace::goToMessage(int row) { return goTo(m_messages.at(row).file, m_messages.at(row).line); }

int Workspace::goTo(const QString &path, int line)
{
    if (line <= 0 || !QFileInfo(path).isFile() || !openFile(path))
        return -1;
    const QTextBlock b = m_current->text()->findBlockByNumber(line - 1);
    return b.isValid() ? b.position() + int(b.text().size() - b.text().trimmed().size()) : 0;
}

void Workspace::rememberCursor(int position)
{
    if (m_current)
        m_current->cursor = position;
}

int Workspace::newLine(int from, int to)
{
    QTextCursor c(m_current->text());
    c.setPosition(from);
    c.setPosition(to, QTextCursor::KeepAnchor);
    const QString before = c.document()->findBlock(from).text().left(from - c.document()->findBlock(from).position());
    qsizetype n = 0;
    while (n < before.size() && before[n].isSpace())
        ++n;
    const QString space = before.left(n);
    const bool opens = before.trimmed().endsWith('{') || before.trimmed().endsWith('[') || before.trimmed().endsWith('(');
    c.beginEditBlock();
    c.insertText('\n' + space + (opens ? "    " : ""));
    const int at = c.position();
    // Between { and }: the } goes to a line of its own.
    if (opens && QStringLiteral("}])").contains(c.document()->characterAt(at)))
        c.insertText('\n' + space);
    c.endEditBlock();
    return at;
}

void Workspace::indent(int from, int to, bool out)
{
    QTextDocument *d = m_current->text();
    QTextCursor c(d);
    c.beginEditBlock();
    const int last = d->findBlock(to > from ? to - 1 : to).blockNumber();
    for (QTextBlock b = d->findBlock(from); b.isValid() && b.blockNumber() <= last; b = b.next()) {
        c.setPosition(b.position());
        if (!out) {
            if (!b.text().trimmed().isEmpty())
                c.insertText("    ");
            continue;
        }
        for (int i = 0; i < 4 && b.text().startsWith(' '); ++i)
            c.deleteChar();
    }
    c.endEditBlock();
}

void Workspace::toggleComment(int from, int to)
{
    QTextDocument *d = m_current->text();
    QList<QTextBlock> blocks;
    const int last = d->findBlock(to > from ? to - 1 : to).blockNumber();
    qsizetype column = 1000;
    bool all = true;
    for (QTextBlock b = d->findBlock(from); b.isValid() && b.blockNumber() <= last; b = b.next()) {
        const QString t = b.text().trimmed();
        if (t.isEmpty())
            continue;
        blocks << b;
        qsizetype n = 0;
        while (b.text()[n].isSpace())
            ++n;
        column = qMin(column, n);
        all = all && t.startsWith("//");
    }
    QTextCursor c(d);
    c.beginEditBlock();
    for (const QTextBlock &b : std::as_const(blocks)) {
        if (all) {
            const qsizetype at = b.text().indexOf("//");
            c.setPosition(b.position() + int(at));
            c.setPosition(c.position() + (b.text().mid(at + 2, 1) == " " ? 3 : 2), QTextCursor::KeepAnchor);
            c.removeSelectedText();
        } else {
            c.setPosition(b.position() + int(column));
            c.insertText("// ");
        }
    }
    c.endEditBlock();
}

// The current text of a component in the folder, whether it's open or not.
QString Workspace::componentText(const QString &path)
{
    for (File *f : std::as_const(m_files))
        if (f->path() == path)
            return f->plain();
    const QDateTime saved = QFileInfo(path).lastModified();
    auto &[when, text] = m_texts[path];
    if (when != saved) {
        QFile f(path);
        text = f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
        when = saved;
    }
    return text;
}

QVariantMap Workspace::offers(int position, const QString &composing, bool asked)
{
    if (!m_current || !(m_current->isCode() || m_current->path().endsWith(".qml")))
        return {};
    QString text = m_current->plain();
    if (position < 0 || position > text.size())
        return {};
    text.insert(position, composing);
    static const char *kinds[] = {"property", "handler", "method", "type", "value", "id", "word", "module", "color"};
    const auto answer = [&](int from, bool sure, bool open, const QList<Offer> &offers) {
        QVariantList list;
        for (const Offer &o : offers)
            list << QVariantMap{{"name", o.name}, {"detail", o.detail}, {"kind", kinds[o.kind]}, {"insert", o.insert}, {"module", o.import}};
        return QVariantMap{{"from", from}, {"sure", sure}, {"open", open}, {"list", list}, {"written", text.sliced(from, position + composing.size() - from)}};
    };
    if (m_current->isCode()) {
        const Hints::Result r = m_hints.at(m_current->path(), text, position + int(composing.size()), asked);
        return answer(r.from, r.sure, r.open, r.offers);
    }
    const QDir dir = QFileInfo(m_current->path()).dir();
    QStringList components;
    for (const QString &n : std::as_const(m_names))
        if (const QFileInfo f(m_folder + '/' + n); f.suffix() == "qml" && f.dir() == dir && f.fileName()[0].isUpper() && f.filePath() != m_current->path())
            components << f.completeBaseName();
    QHash<QString, TypeInfo> own; // in C++
    for (const CppClass &c : m_native.types().all())
        if (!c.qml.isEmpty())
            own.insert(c.qml, m_native.types().info(c));
    Completer completer(text, components, [&](const QString &n) { return componentText(dir.filePath(n + ".qml")); }, own);
    const Completer::Result r = completer.at(position + int(composing.size()), asked);
    return answer(r.from, r.sure, false, r.offers);
}

int Workspace::take(int from, int to, const QVariantMap &offer)
{
    const QString text = m_current->plain();
    QString insert = offer["insert"].toString();
    // Further lines are as far in as this one.
    const QTextBlock b = m_current->text()->findBlock(from);
    qsizetype n = 0;
    while (n < b.text().size() && b.text()[n].isSpace())
        ++n;
    insert.replace('\n', '\n' + b.text().left(n));
    const qsizetype bar = insert.indexOf('|');
    if (bar >= 0)
        insert.remove(bar, 1);
    QTextCursor c(m_current->text());
    c.beginEditBlock();
    c.setPosition(from);
    c.setPosition(to, QTextCursor::KeepAnchor);
    c.insertText(insert);
    const QString module = offer["module"].toString();
    const int more = module.isEmpty() ? 0 : m_current->isCode() ? Edits::include(m_current->text(), Scan(text, Scan::Cpp), module) : insertImports(m_current->text(), text, {module});
    c.endEditBlock();
    return from + more + int(bar >= 0 ? bar : insert.size());
}

QVariantList Workspace::toolbox() const
{
    QVariantList r;
    for (const Tool &t : Tool::all())
        r << QVariantMap{{"group", t.group}, {"name", t.name}, {"about", t.about}, {"index", r.size()}};
    return r;
}

int Workspace::insertComponent(int index, int position)
{
    if (!m_current || index < 0 || index >= Tool::all().size())
        return position;
    const Tool &t = Tool::all()[index];
    return insertCode(m_current->text(), m_current->plain(), position, t.code, t.modules);
}

// The files in pages/. Their pictures are made by tests/pictures.cpp.
static const struct { const char *file, *name, *about; } starters[] = {
    {"Blank", QT_TRANSLATE_NOOP("Workspace", "Blank"), QT_TRANSLATE_NOOP("Workspace", "An empty page")},
    {"AppWindow", QT_TRANSLATE_NOOP("Workspace", "App window"), QT_TRANSLATE_NOOP("Workspace", "A title bar, and pages that open")},
    {"Tabs", QT_TRANSLATE_NOOP("Workspace", "Tabs"), QT_TRANSLATE_NOOP("Workspace", "A bar at the bottom")},
    {"SideMenu", QT_TRANSLATE_NOOP("Workspace", "Side menu"), QT_TRANSLATE_NOOP("Workspace", "Slides in, or stays when wide")},
    {"ListAndDetails", QT_TRANSLATE_NOOP("Workspace", "List and details"), QT_TRANSLATE_NOOP("Workspace", "With a search field")},
    {"Gallery", QT_TRANSLATE_NOOP("Workspace", "Gallery"), QT_TRANSLATE_NOOP("Workspace", "Tiles that fit the width")},
    {"Form", QT_TRANSLATE_NOOP("Workspace", "Form"), QT_TRANSLATE_NOOP("Workspace", "Fields that are checked")},
    {"SignIn", QT_TRANSLATE_NOOP("Workspace", "Sign in"), QT_TRANSLATE_NOOP("Workspace", "Email and password")},
    {"SettingsPage", QT_TRANSLATE_NOOP("Workspace", "Settings"), QT_TRANSLATE_NOOP("Workspace", "Switches in groups")},
    {"Dashboard", QT_TRANSLATE_NOOP("Workspace", "Dashboard"), QT_TRANSLATE_NOOP("Workspace", "Cards with numbers and bars")},
    {"Chat", QT_TRANSLATE_NOOP("Workspace", "Chat"), QT_TRANSLATE_NOOP("Workspace", "Messages and a line to write")},
    {"Welcome", QT_TRANSLATE_NOOP("Workspace", "Welcome"), QT_TRANSLATE_NOOP("Workspace", "Pages to swipe, for the first start")},
};

QVariantList Workspace::pages() const
{
    QVariantList r;
    for (const auto &s : starters)
        r << QVariantMap{{"name", tr(s.name)}, {"about", tr(s.about)}, {"file", s.file},
                         {"picture", QStringLiteral("qrc:/qt/qml/Facet/pages/pictures/%1.png").arg(s.file)}};
    return r;
}

QString Workspace::freeName(const QString &like, const QString &into) const
{
    const QDir dir(into.isEmpty() ? m_folder : m_folder + '/' + into);
    QString n = like;
    for (int i = 2; dir.exists(n + ".qml") || dir.exists(n + ".h") || dir.exists(n + ".cpp"); ++i)
        n = like + QString::number(i);
    return n;
}

QString Workspace::newFile(const QString &name, int page, const QString &into)
{
    static const QRegularExpression good("^[A-Z][A-Za-z0-9_]*$");
    if (!good.match(name).hasMatch())
        return tr("A name begins with a capital letter and has only letters, digits and _");
    const QString folder = into.isEmpty() ? m_folder : m_folder + '/' + into;
    const QString path = folder + '/' + name + ".qml";
    if (!QDir().mkpath(folder))
        return tr("Can't make the folder %1").arg(into);
    if (QFile::exists(path))
        return tr("There is a %1 already").arg(name + ".qml");
    QFile from(QStringLiteral(":/qt/qml/Facet/pages/%1.qml").arg(starters[qBound(0, page, int(std::size(starters)) - 1)].file)), to(path);
    // NewOnly: it may have come about in this moment
    if (!from.open(QIODevice::ReadOnly) || !to.open(QIODevice::WriteOnly | QIODevice::NewOnly))
        return tr("Can't make %1: %2").arg(name + ".qml", to.errorString());
    const QByteArray t = from.readAll();
    const bool written = to.write(t) == t.size() && to.flush();
    to.close();
    if (!written)
        return tr("Can't write %1: %2").arg(name + ".qml", to.errorString());
    list();
    openFile(path);
    return {};
}
