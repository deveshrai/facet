// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "cpp.h"
#include "message.h"

#include <QByteArray>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QTimer>

#include <functional>

class QProcess;

// The C++ in a folder. Builds it into a library that the preview loads, with the Qt and the
// compiler that are on this computer, and without a project: the classes with QML_ELEMENT, and
// what they need. Where that can't be done, there are stand-ins, written in QML.
class Native : public QObject
{
    Q_OBJECT
public:
    // Nothing: no page can use any C++ here. Asking: it may not be built before someone says so.
    enum State { Nothing, Asking, Missing, Building, Ready, Failed };
    Q_ENUM(State)

    // A file as it is in the editor; null if it isn't open there
    using Open = std::function<QByteArray(const QString &path)>;

    explicit Native(Open open, QObject *parent = nullptr);
    ~Native() override;

    void setFolder(const QString &folder, const QStringList &files); // with their paths
    void changed(); // one of them, perhaps. It waits for a pause
    void allow(); // for good, in this folder
    bool allowed() const;
    static void trust(const QString &folder); // as allow(), before it's opened
    void again(); // forgets what it knows of this computer's tools

    State state() const { return m_state; }
    bool building() const { return m_state == Building; }
    const QString &library() const { return m_library; } // the last one that could be built
    const QString &module() const { return m_module; } // as CMakeLists.txt calls it, if there is one
    const QString &tools() const { return m_missing; } // what is missing here
    const QList<Message> &said() const { return m_said; } // by the compiler
    Message mistake() const; // the first
    const QString &folder() const { return m_folder; }
    const QString &plugins() const { return m_kit.plugins; }

    const CppTypes &types(); // as the files are now
    // The stand-ins by their names, and "A singleton" for a singleton
    QHash<QString, QByteArray> standIns();
    Message inHeader(const Message &m); // a message from a stand-in, with the place it stands for

    struct Kit
    {
        QString libs, headers, tools, metatypes, plugins; // folders
        QString compiler;
        QString missing;
    };
    static Kit findKit();
    // Qt's modules that these files need: Quick, Sql, ... `unknown`: what isn't in any
    static QStringList modules(const QStringList &includes);
    static const QString name; // of the module pages get it from

signals:
    void stateChanged();
    void typesChanged();

private:
    struct Source
    {
        QByteArray text;
        CppFile file;
    };
    struct Job
    {
        QString program;
        QStringList arguments;
        QString makes; // it isn't run if that is there
    };
    const Source &source(const QString &path);
    QByteArray textOf(const QString &path) const;
    QStringList needed(QStringList *headers); // the .cpp files; with the headers for moc
    QStringList closure(const QString &path);
    QString included(const QString &from, const QString &what) const;
    QString shadow(const QString &path) const;
    void build();
    void compile(const QStringList &sources, const QStringList &headers);
    void run(const QList<Job> &jobs, std::function<void()> then);
    void next();
    void stop();
    void fail(const QString &what);
    void done(State s);
    void read(const QByteArray &output);
    void setState(State s);

    const Open m_open;
    QString m_folder, m_place, m_library, m_module, m_missing;
    QStringList m_files;
    QHash<QString, Source> m_sources;
    CppTypes m_types;
    QByteArray m_known; // which types those are
    State m_state = Nothing;
    QList<Message> m_said;
    QTimer m_pause;
    Kit m_kit;
    bool m_looked = false;
    bool m_once = false; // allowed

    QList<Job> m_jobs;
    QList<QProcess *> m_running;
    QSet<QString> m_made;
    std::function<void()> m_then;
    bool m_wrong = false;
};
