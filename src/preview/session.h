// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "message.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QHash>
#include <QJsonObject>
#include <QLocalServer>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QSize>
#include <QTimer>

#include <memory>

class PreviewLink;
class QLocalSocket;
class Starter;

// One preview: a viewer in its own process that shows a QML file and follows changes to it.
class Session : public QObject
{
    Q_OBJECT
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)
    Q_PROPERTY(int problemLine READ problemLine NOTIFY problemChanged)
    Q_PROPERTY(QString problemFile READ problemFile NOTIFY problemChanged)
public:
    enum State { Stopped, Starting, Running };
    Q_ENUM(State)

    explicit Session(const QString &program, QObject *parent = nullptr);
    ~Session() override;

    State state() const { return m_state; }
    bool hidden() const { return m_hidden; } // it runs, but nobody sees it
    void bringToFront();
    QString problem() const { return m_problem; } // empty: what is shown is what is written
    bool unreadable() const { return !m_unreadable.isEmpty(); } // that's it, and not something the preview said
    int problemLine() const { return m_line; }
    QString problemFile() const { return m_where; }
    QString file() const { return m_file; }

    // In the viewer that runs, if there is one; `again`: in a new one all the same.
    void show(const QString &file, const QRect &geometry = {}, bool again = false);
    void refresh(bool apply = true); // looks whether files have changed on disk
    void stop();
    // What a file holds now, saved or not. Shows up in the preview at once.
    void setText(const QString &file, const QString &text);
    void moved(const QString &file); // the one that is shown has another name now
    void forget(const QString &file); // it is closed: what's on disk counts again
    // How the preview looks at things. An empty size leaves the window as it is.
    enum Scheme { AsSystem, Light, Dark };
    Q_ENUM(Scheme)
    void setLook(const QSize &size, Scheme scheme);

    // The C++ that goes with the pages: a library to load, and the module its types are in; or else
    // stand-ins in QML by their names, with " singleton" after those that are. `also`: another name
    // that pages may import it by. If any of it is different, the preview starts again, where it was.
    struct Native
    {
        QString library, module, also, plugins, folder;
        QHash<QString, QByteArray> standIns;
        QStringList pages; // the QML files of the module `also`, from the folder
        bool operator==(const Native &o) const
        {
            return library == o.library && also == o.also && folder == o.folder && standIns == o.standIns; // the pages go to the preview like any change
        }
    };
    void setNative(const Native &n);
    static const QString standInFolder, moduleFile; // which aren't there

    // For tests: the value of an expression in the running file.
    void ask(const QString &expression);
    void crash();
    void closeWindow(); // as its close button does
    void hideWindow();
    void picture(const QString &file); // answered when it's there
    bool testing = false;

signals:
    void stateChanged();
    void problemChanged();
    void answered(const QJsonValue &value);
    void crashedAndBack();
    void silent(); // it begins anew: what was said before is about another version
    void said(const QList<Message> &all);

private:
    void setState(State s);
    void setProblem(const QString &message);
    void check();
    void sendLook(bool withState = false);
    void sendChange();
    QStringList entries(const QString &folder) const;
    QByteArray qmldir(const QString &folder) const;
    QByteArray moduleLines() const, nativeStandIns() const;
    QByteArray nativeLines(const QString &folder) const;
    void restart();
    void fromViewer(const QJsonObject &o);
    void tell(const QJsonObject &o);
    bool contents(const QString &path, QByteArray *out) const;
    bool serve(const QString &path, QByteArray *out);
    bool servesFolder(const QString &path) const;

    std::unique_ptr<Starter> m_starter;
    std::unique_ptr<PreviewLink> m_link;
    QLocalServer m_server;
    QPointer<QLocalSocket> m_viewer;
    QHash<QString, QByteArray> m_texts; // by path, of the files being edited
    QHash<QString, QString> m_unreadable; // files with a syntax error, and which
    QString m_file, m_problem, m_where, m_fromViewer;
    QRect m_geometry;
    Native m_native;
    QSize m_size;
    Scheme m_scheme = AsSystem;
    int m_line = 0;
    int m_pid = 0; // of the viewer
    int m_run = 0; // counts the viewers started
    int m_stamp = 0; // and the changes sent
    int m_crashes = 0; // one after the other
    QElapsedTimer m_since; // the start
    QString m_base; // of the names of this viewer's sockets
    QJsonObject m_kept; // what the app has made of itself, for after a crash
    State m_state = Stopped;
    bool m_hidden = false;
    bool m_lastWords = false; // what it said before it crashed stays
    bool m_loaded = false; // the viewer has something on screen
    QHash<QString, QByteArray> m_served; // files the preview asked for, as it got them
    QHash<QString, QDateTime> m_read; // others in the folder that it has read by itself, such as pictures
    QHash<QString, QStringList> m_folders; // and what was in the folders
    void sendFolders();
    QTimer m_restart, m_answer;
};
