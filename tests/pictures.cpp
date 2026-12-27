// SPDX-License-Identifier: GPL-3.0-or-later
// Makes the pictures of the starter pages: pictures <folder with the pages> <folder for the pictures> [style]
#include <QFileInfo>
#include <QDir>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStyleHints>
#include <QTest>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    const QStringList a = app.arguments();
    QQuickStyle::setStyle(a.value(3, "Basic"));
    app.styleHints()->setColorScheme(qEnvironmentVariableIsSet("DARK") ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
    const QSize size(qEnvironmentVariableIntValue("WIDE") ? 1000 : 300, qEnvironmentVariableIntValue("WIDE") ? 700 : 540);
    for (const QFileInfo &f : QDir(a.at(1)).entryInfoList({"*.qml"}, QDir::Files)) {
        QQmlEngine engine;
        QQmlComponent c(&engine, QUrl::fromLocalFile(f.absoluteFilePath()));
        std::unique_ptr<QObject> o(c.create());
        if (!o)
            qFatal("%s", qPrintable(c.errorString()));
        QQuickWindow own, *w = qobject_cast<QQuickWindow *>(o.get());
        auto *item = qobject_cast<QQuickItem *>(o.get());
        if (item) {
            w = &own;
            item->setParentItem(own.contentItem());
        }
        w->resize(size);
        if (item)
            item->setSize(size);
        w->show();
        QTest::qWait(700);
        QImage i = w->grabWindow();
        i.setDevicePixelRatio(1);
        if (!qEnvironmentVariableIsSet("PLAIN")) {
            i = i.convertToFormat(QImage::Format_ARGB32_Premultiplied).scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            QImage round(i.size(), QImage::Format_ARGB32_Premultiplied);
            round.fill(Qt::transparent);
            QPainter p(&round);
            p.setRenderHint(QPainter::Antialiasing);
            QPainterPath path;
            path.addRoundedRect(QRectF(QPointF(.5, .5), QSizeF(i.width() - 1, i.height() - 1)), 18, 18);
            p.fillPath(path, QBrush(i));
            p.setPen(QColor(0x90, 0x9a, 0xa4));
            p.drawPath(path);
            p.end();
            i = round;
        }
        i.save(a.at(2) + '/' + f.completeBaseName() + ".png");
    }
}
