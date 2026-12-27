// SPDX-License-Identifier: GPL-3.0-or-later
#include "workspace.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFontInfo>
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

Workspace::Workspace(QObject *parent) : QObject(parent), m_session(program())
{
    connect(&m_session, &Session::stateChanged, this, &Workspace::runningChanged);
    connect(&m_session, &Session::problemChanged, this, [this] { markProblem(); emit problemChanged(); });
    connect(&m_session, &Session::crashedAndBack, this, &Workspace::crashedAndBack);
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
        e->setTextDocument(m_current->text());
    emit editorChanged();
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

QString Workspace::problemName() const { return m_problem.isEmpty() ? QFileInfo(m_session.problemFile()).fileName() : QString(); }

void Workspace::markProblem()
{
    for (File *f : std::as_const(m_files))
        f->setWrongLine(f->path() == m_session.problemFile() ? m_session.problemLine() : 0);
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
        if (m_names.isEmpty())
            setProblem(tr("There are no QML files in %1").arg(info.fileName()));
        else
            openName(main != m_names.cend() ? *main : m_names.first());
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
        for (const QFileInfo &f : d.entryInfoList({"*.qml", "*.js", "*.mjs"}, QDir::Files, QDir::Name))
            names << QDir(m_folder).relativeFilePath(f.filePath());
        for (const QFileInfo &f : d.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name))
            if (!f.fileName().startsWith("build") && !f.fileName().endsWith(".app") && f.fileName() != "node_modules")
                folders << f.filePath();
    }
    m_watcher.addPaths(folders);
    m_names = names;
    emit folderChanged();
}

void Workspace::openName(const QString &name) { openFile(m_folder + '/' + name); }

File *Workspace::openFile(const QString &path)
{
    for (File *f : std::as_const(m_files)) {
        if (f->path() == path) {
            setProblem({});
            show(f);
            return f;
        }
    }
    auto *f = new File(path, this);
    f->text()->setDefaultFont(font());
    if (!f->load()) {
        setProblem(tr("Can't open %1: %2").arg(f->name(), f->error()));
        delete f;
        return nullptr;
    }
    setProblem({});
    connect(f, &File::modifiedChanged, this, &Workspace::modifiedChanged);
    connect(f, &File::changed, this, [this, f] { m_session.setText(f->path(), f->plain()); });
    m_watcher.addPath(path);
    m_files << f;
    m_session.setText(path, f->plain());
    emit filesChanged();
    show(f);
    return f;
}

void Workspace::show(File *f)
{
    if (f == m_current)
        return;
    m_current = f;
    if (m_editor && f)
        m_editor->setTextDocument(f->text());
    markProblem();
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
            m_editor->setTextDocument(new QTextDocument(this)); // the editor always needs one
        show(next);
    }
    m_files.removeAt(i);
    m_watcher.removePath(f->path());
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
        m_previewed = f->path();
    if (m_previewed.isEmpty())
        return;
    emit previewedChanged();
    m_session.show(m_previewed, geometry, !f);
}

void Workspace::look(int width, int height, int scheme) { m_session.setLook({width, height}, Session::Scheme(scheme)); }

int Workspace::goToProblem()
{
    const int line = m_session.problemLine();
    if (line == 0 || !openFile(m_session.problemFile()))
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

int Workspace::find(const QString &what, int from, bool back) const
{
    if (what.isEmpty() || !m_current)
        return -1;
    const QTextDocument::FindFlags flags = back ? QTextDocument::FindBackward : QTextDocument::FindFlags();
    QTextCursor c = m_current->text()->find(what, from, flags);
    if (c.isNull()) // around the end
        c = m_current->text()->find(what, back ? m_current->text()->characterCount() - 1 : 0, flags);
    return c.isNull() ? -1 : c.selectionStart();
}
