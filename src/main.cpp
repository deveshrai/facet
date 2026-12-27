// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewer.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    if (isViewer(argc, argv))
        return runViewer(argc, argv);

    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName("Facet");
    QCoreApplication::setOrganizationName("Facet");
    QCoreApplication::setApplicationVersion(FACET_VERSION);
#ifndef Q_OS_MACOS // it has the one of the bundle, with others for small sizes
    app.setWindowIcon(QIcon(":/icons/facet.png"));
#endif
    QQuickStyle::setStyle("Basic");
    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Facet", "Main");
    return app.exec();
}
