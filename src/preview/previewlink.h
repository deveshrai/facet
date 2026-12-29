// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QObject>
#include <QUrl>

#include <functional>
#include <memory>

class QQmlDebugConnection;
class QQmlPreviewClient;

// The editor's end of Qt's QML preview service. The other end is in every program started with
// arguments(); it takes changed files and applies the difference to what is running.
class PreviewLink : public QObject
{
    Q_OBJECT
public:
    // What a file holds now; false if there is no such file. And what is in a folder.
    using Files = std::function<bool(const QString &path, QByteArray *contents)>;
    using Folders = std::function<bool(const QString &path, QStringList *names)>;

    PreviewLink(const QString &socket, Files files, Folders folders, QObject *parent = nullptr);
    ~PreviewLink() override;

    QString argument() const; // for the program's command line
    bool isConnected() const;

    void send(const QString &path, const QByteArray &contents);
    void sendFolder(const QString &path, const QStringList &entries);
    void apply(); // the files sent since the last time

signals:
    void connected();
    void disconnected();
    void hotReloadOn();                      // it will change in place, not load again
    void problem(const QString &message);    // the new files don't work; the old ones go on running
    void cannotApply(const QString &reason); // the change needs the program to load its QML again

private:
    void serve(const QString &path);

    const QString m_socket;
    const Files m_files;
    const Folders m_folders;
    std::unique_ptr<QQmlDebugConnection> m_connection;
    std::unique_ptr<QQmlPreviewClient> m_client;
};
