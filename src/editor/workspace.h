// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "drafts.h"
#include "edits.h"
#include "file.h"
#include "hints.h"
#include "messages.h"
#include "native.h"
#include "session.h"

#include <QFileSystemWatcher>
#include <QDateTime>
#include <QFont>
#include <QPoint>
#include <QTextCursor>
#include <QQuickTextDocument>
#include <QUrl>
#include <QVariant>

// A folder, the files open from it, and the preview of one of them.
class Workspace : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument *editor READ editor WRITE setEditor NOTIFY editorChanged)
    Q_PROPERTY(QString folder READ folder NOTIFY folderChanged)
    Q_PROPERTY(QStringList names READ names NOTIFY folderChanged) // files, relative to the folder
    Q_PROPERTY(QList<File *> files READ files NOTIFY filesChanged)
    Q_PROPERTY(File *current READ current NOTIFY currentChanged)
    Q_PROPERTY(bool modified READ modified NOTIFY modifiedChanged)
    Q_PROPERTY(QString previewed READ previewed NOTIFY previewedChanged)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(bool hidden READ hidden NOTIFY runningChanged) // it runs, but out of sight
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)
    Q_PROPERTY(QString problemName READ problemName NOTIFY problemChanged)
    Q_PROPERTY(int problemLine READ problemLine NOTIFY problemChanged)
    Q_PROPERTY(Messages *messages READ messages CONSTANT) // from the page while it runs
    // One window at a time, and touch: Android. FACET_MOBILE=1 shows it so on a computer.
    Q_PROPERTY(bool mobile READ mobile CONSTANT)
    Q_PROPERTY(bool canTrash READ canTrash CONSTANT) // or files are deleted for good
    Q_PROPERTY(QFont font READ font NOTIFY fontChanged)
    Q_PROPERTY(QVariantList toolbox READ toolbox CONSTANT) // components to insert: group, name, about
    Q_PROPERTY(QVariantList pages READ pages CONSTANT) // to begin a new file with: name, about, picture
    // The C++ in the folder. cpp says how it is: see Native::State. cppMissing: why it can't be built
    Q_PROPERTY(int cpp READ cpp NOTIFY cppChanged)
    Q_PROPERTY(QString cppMissing READ cppMissing NOTIFY cppChanged)
    Q_PROPERTY(bool standIns READ standIns NOTIFY cppChanged) // the preview has them in place of the C++
    // What the toolbox has for this file besides: the classes of the folder, or what a class can get
    Q_PROPERTY(QVariantList ownTools READ ownTools NOTIFY ownToolsChanged)
    Q_PROPERTY(QVariantList classes READ classes CONSTANT) // to begin a new class with: name, about, picture
    // What the editor does by itself
    Q_PROPERTY(bool autoClose MEMBER m_autoClose) // the other bracket or quotation mark
    Q_PROPERTY(bool autoTidy MEMBER m_autoTidy) // on saving, on pasting, and at a bracket that closes
    Q_PROPERTY(qreal textSize READ textSize WRITE setTextSize NOTIFY fontChanged) // more or less than the usual
public:
    explicit Workspace(QObject *parent = nullptr);
    ~Workspace() override;

    QQuickTextDocument *editor() const { return m_editor; }
    void setEditor(QQuickTextDocument *e);
    QString folder() const { return m_folder; }
    QStringList names() const { return m_names; }
    QList<File *> files() const { return m_files; }
    File *current() const { return m_current; }
    bool modified() const;
    QString previewed() const { return m_previewed; }
    bool running() const { return m_session.state() != Session::Stopped; }
    bool hidden() const { return m_session.hidden(); }
    QString problem() const;
    QString problemName() const;
    int problemLine() const;
    enum Cpp { NoCpp = Native::Nothing, AskCpp = Native::Asking, CppMissing = Native::Missing, CppBuilding = Native::Building, CppReady = Native::Ready, CppFailed = Native::Failed, CppPreparing = Native::Preparing };
    Q_ENUM(Cpp)
    int cpp() const { return m_native.state(); }
    QString cppMissing() const { return m_native.tools(); }
    bool standIns() const { return m_standIns; }
    Native *native() { return &m_native; }
    Q_INVOKABLE void allowCpp() { m_native.allow(); }
    Q_INVOKABLE void buildCpp() { m_native.again(); }
    Q_INVOKABLE static bool isCode(const QString &path) { return isCpp(path); } // C++
    QVariantList classes() const;
    Q_INVOKABLE QString newClass(const QString &name, int kind, const QString &into = {}); // .h and .cpp
    QVariantList ownTools() const;
    Q_INVOKABLE int insertClass(const QString &name, int position); // a first use of it, in the page
    // A property, a function or a signal for the class in the editor: see members.h. In the answer is
    // what's wrong, or the place for the cursor.
    Q_INVOKABLE QVariantMap addMember(int kind, const QString &written, bool set);
    Q_INVOKABLE QString classHere(int position) const; // the one that would get it
    Q_INVOKABLE bool hasOther() const; // the .cpp of a .h, and the other way round
    Q_INVOKABLE bool openOther();
    Messages *messages() { return &m_messages; }
    static bool mobile();
    QFont font() const;
    qreal textSize() const { return m_textSize; }
    void setTextSize(qreal s);
    Session *session() { return &m_session; }

    Q_INVOKABLE QUrl url(const QString &path) const; // of a path as given on the command line
    // Android's pickers give addresses instead of paths. This is the path of one in the shared
    // folders or on a card; empty for others.
    static QString sharedPath(const QUrl &picked);
    // Whether Facet may open files in the shared folders. If not, Android can be asked.
    Q_INVOKABLE bool mayReadShared() const;
    Q_INVOKABLE void askForShared();
    Q_INVOKABLE bool open(const QUrl &fileOrFolder);
    Q_INVOKABLE void openSample();
    Q_INVOKABLE void openName(const QString &name);
    Q_INVOKABLE void show(File *f);
    Q_INVOKABLE void close(File *f); // whatever isn't saved is lost: ask first
    Q_INVOKABLE bool save(File *f);
    Q_INVOKABLE bool saveAll();

    // Opens the files with changes that weren't saved when Facet was ended, and shows the one that was
    // written in last. Returns their names.
    Q_INVOKABLE QStringList restore();
    Q_INVOKABLE void discard(); // the changes in all files, as Facet closes

    Q_INVOKABLE void preview(File *f, const QRect &geometry); // null: the same one again
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void showPreview() { m_session.bringToFront(); }
    Q_INVOKABLE void stopPreview() { m_waiting = false; m_session.stop(); }
    Q_INVOKABLE void look(int width, int height, int scheme);

    // Moves to what's wrong and returns the place for the cursor, or -1.
    Q_INVOKABLE int goToProblem();
    Q_INVOKABLE int goToMessage(int row);
    Q_INVOKABLE void rememberCursor(int position);
    // For the editor. They return where the cursor goes, or a place to select.
    Q_INVOKABLE int newLine(int from, int to);
    Q_INVOKABLE void indent(int from, int to, bool out);
    Q_INVOKABLE void toggleComment(int from, int to);
    Q_INVOKABLE void paste();
    bool eventFilter(QObject *o, QEvent *e) override; // what is typed: typing.cpp
    // What could be meant at the cursor: from (where it would go), sure and list. The text that an
    // on-screen keyboard is still composing isn't in the document yet.
    Q_INVOKABLE QVariantMap offers(int position, const QString &composing, bool asked);
    Q_INVOKABLE int take(int from, int to, const QVariantMap &offer);
    QVariantList toolbox() const;
    Q_INVOKABLE int insertComponent(int index, int position);
    // New files. The name comes without .qml; the answer is what's wrong with it, if anything.
    QVariantList pages() const;
    Q_INVOKABLE QString freeName(const QString &like, const QString &into = {}) const;
    Q_INVOKABLE QString newFile(const QString &name, int page, const QString &into = {}); // into: a folder in the folder

    // The rest is in commands.cpp. A QPoint is a part of the text: from x to y.
    Q_INVOKABLE QPoint duplicateLines(int from, int to);
    Q_INVOKABLE QPoint deleteLines(int from, int to);
    Q_INVOKABLE QPoint moveLines(int from, int to, bool up);
    Q_INVOKABLE int tidy(int from, int to); // all of it if from is to. Returns how many lines changed
    Q_INVOKABLE QPoint larger(int from, int to) const;
    Q_INVOKABLE int lineStart(int line) const;
    Q_INVOKABLE int lineAt(int position) const;
    Q_INVOKABLE int lineCount() const;
    // What a menu for this place can offer: word, uses, color, object, type, known (where it's from)
    Q_INVOKABLE QVariantMap at(int position) const;
    Q_INVOKABLE int goToDefinition(int position); // the place for the cursor, or -1
    Q_INVOKABLE QString renameWord(int position, const QString &to); // everywhere in the file
    Q_INVOKABLE QPoint wrap(int position, const QString &type); // the object there
    Q_INVOKABLE int replaceAt(int from, int to, const QString &with); // the end of it
    Q_INVOKABLE QString componentCode(int index) const;
    Q_INVOKABLE int setColor(int from, int to, const QColor &color);
    Q_INVOKABLE QString helpFor(const QString &type) const; // an address, or nothing

    Q_INVOKABLE QVariantList matches(const QString &what, bool exact, bool words) const; // where they begin
    Q_INVOKABLE int replaceAll(const QString &what, const QString &with, bool exact, bool words);
    Q_INVOKABLE QVariantList search(const QString &what) const; // in all files: name, line, text
    Q_INVOKABLE int goToLine(const QString &name, int line);

    // Files and folders by their names in the folder. The answer is what's wrong, if anything.
    static bool canTrash();
    Q_INVOKABLE QString relative(const QString &path) const;
    Q_INVOKABLE QString pathOf(const QUrl &picked) const;
    Q_INVOKABLE QStringList usersOf(const QString &name) const; // files that use its component
    Q_INVOKABLE QString renameFile(const QString &name, const QString &to, bool users);
    Q_INVOKABLE QString duplicateFile(const QString &name, const QString &to);
    Q_INVOKABLE QString nameForCopy(const QString &name) const;
    Q_INVOKABLE QString saveAs(File *f, const QUrl &where);
    Q_INVOKABLE int filesIn(const QString &name) const;
    Q_INVOKABLE QString removeFile(const QString &name); // to the trash, if there is one. Closes it
    Q_INVOKABLE void closeOthers(File *f); // but for those with changes
    Q_INVOKABLE QString badName(const QString &name) const;
    Q_INVOKABLE void copyText(const QString &text) const;
    Q_INVOKABLE void showInFolder(const QString &path) const;
    Q_INVOKABLE QString keys(const QVariant &sequence) const; // as they're written on this system

    // A Qt project of the pages
    Q_INVOKABLE QVariantMap exportStart() const; // what to offer first
    Q_INVOKABLE QString exportFolder(const QString &name) const;
    Q_INVOKABLE QString exportId(const QString &name, const QString &before) const;
    Q_INVOKABLE QVariantMap exportPlan(const QString &page, bool everything) const;
    Q_INVOKABLE QVariantMap exportProject(const QString &page, bool everything, const QString &name, const QString &id, const QString &where) const;

signals:
    void editorChanged();
    void folderChanged();
    void filesChanged();
    void currentChanged(int cursor);
    void modifiedChanged();
    void previewedChanged();
    void runningChanged();
    void problemChanged();
    void crashedAndBack();
    void fontChanged();
    void cppChanged();
    void ownToolsChanged();
    void hintsReady(); // offers() has more to say about the same place
    void typed(); // something, which the editor has done in its own way

private:
    bool type(QChar c);
    bool rubOut(); // with Backspace
    Scan::Language language() const { return m_current && isCpp(m_current->path()) ? Scan::Cpp : Scan::Qml; }
    void lookAtCpp();
    Message compilerMistake() const;
    QString pageToShow() const;
    File *openFile(const QString &path, const Draft *draft = nullptr);
    void keepDrafts();
    File *opened(const QString &path) const;
    void moved(File *f, const QString &to);
    std::pair<QString, int> whereFrom(int position) const;
    QList<Edits::Span> usesIn(const QString &user, const QString &path) const;
    void setFolder(const QString &path);
    void list();
    void leaveOthers();
    int goTo(const QString &path, int line);
    void setProblem(const QString &p);
    void markProblem();
    void inEditor(QTextDocument *d);
    QString componentText(const QString &path);

    QPointer<QQuickTextDocument> m_editor;
    QString m_folder, m_previewed, m_problem;
    qreal m_textSize = 0;
    QStringList m_names;
    QList<File *> m_files;
    QPointer<File> m_current;
    QHash<QString, std::pair<QDateTime, QString>> m_texts; // of components that aren't open
    QFileSystemWatcher m_watcher;
    Drafts m_drafts;
    QSet<File *> m_edited; // since the drafts were written
    QTimer m_keep;
    bool m_discarded = false;
    Messages m_messages;
    mutable Native m_native; // it reads the files when it is asked
    Hints m_hints{&m_native};
    bool m_standIns = false;
    bool m_waiting = false; // for the C++, to show the preview
    bool m_waitAgain = false;
    QRect m_waitGeometry;
    bool m_autoClose = true, m_autoTidy = false;
    bool m_leaveCursor = false;
    QString m_wrapped; // what was selected before an on-screen keyboard replaced it
    QList<QTextCursor> m_closers; // brackets that weren't typed: typing them goes past them
    Session m_session;
};
