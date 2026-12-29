// SPDX-License-Identifier: GPL-3.0-or-later
#include "previewlink.h"

#include <private/qqmldebugconnection_p.h>
#include <private/qqmlpreviewclient_p.h>

#include <QFileInfo>

PreviewLink::PreviewLink(const QString &socket, Files files, Folders folders, QObject *parent)
    : QObject(parent), m_socket(socket), m_files(std::move(files)), m_folders(std::move(folders)),
      m_connection(std::make_unique<QQmlDebugConnection>()),
      m_client(std::make_unique<QQmlPreviewClient>(m_connection.get()))
{
    connect(m_connection.get(), &QQmlDebugConnection::connected, this, [this] {
        m_client->sendConfiguration({true});
        emit connected();
    });
    connect(m_connection.get(), &QQmlDebugConnection::disconnected, this, &PreviewLink::disconnected);
    connect(m_client.get(), &QQmlPreviewClient::request, this, &PreviewLink::serve);
    connect(m_client.get(), &QQmlPreviewClient::error, this, &PreviewLink::problem);
    connect(m_client.get(), &QQmlPreviewClient::hotReloadFailure, this, &PreviewLink::cannotApply);
    connect(m_client.get(), &QQmlPreviewClient::confirmation, this,
            [this](const QQmlPreviewClient::Settings &s) {
                if (s.enableInPlaceUpdates)
                    emit hotReloadOn();
            });
    m_connection->startLocalServer(m_socket);
}

PreviewLink::~PreviewLink()
{
    m_connection->disconnect(this);
    m_client.reset();
}

QString PreviewLink::argument() const
{
    // "block": it waits for us before it loads anything.
    return "-qmljsdebugger=file:" + m_socket + ",block,services:QmlPreview";
}

bool PreviewLink::isConnected() const { return m_connection->isConnected(); }

void PreviewLink::send(const QString &path, const QByteArray &contents) { m_client->sendFile(path, contents); }

void PreviewLink::sendFolder(const QString &path, const QStringList &entries) { m_client->sendDirectory(path, entries); }

void PreviewLink::apply() { m_client->triggerLoad(QUrl()); }

void PreviewLink::serve(const QString &path)
{
    QByteArray contents;
    if (!path.startsWith(':') && (QFileInfo(path).isDir() || path.endsWith("/facet-cpp")))
        if (QStringList names; m_folders(path, &names))
            m_client->sendDirectory(path, names);
        else
            m_client->sendError(path);
    else if (!path.startsWith(':') && m_files(path, &contents))
        m_client->sendFile(path, contents);
    else
        m_client->sendError(path); // it looks for itself, in its own resources for instance
}
