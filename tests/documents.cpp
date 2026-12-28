// SPDX-License-Identifier: GPL-3.0-or-later
// Loads QML files and says what's wrong with them, for tools/check-docs.py: documents <jobs.json>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStyleHints>
#include <QTest>

static QStringList said;

static void listen(QtMsgType type, const QMessageLogContext &, const QString &message)
{
    // The Mac's own style says the first of controls that are changed; they work all the same. The second is a
    // drawer that isn't in a window yet, but will be in a moment.
    if (type != QtDebugMsg && type != QtInfoMsg && !message.contains("current style does not support customization")
        && !message.contains("TypeError: Cannot read property 'height' of null"))
        said << message;
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName("FacetDocuments"); // for Settings
    QCoreApplication::setOrganizationName("FacetTest");
    app.setQuitOnLastWindowClosed(false);
    if (!qEnvironmentVariableIsSet("QT_QUICK_CONTROLS_STYLE"))
        QQuickStyle::setStyle("Material"); // as on Android
    QFile f(app.arguments().at(1));
    if (!f.open(QIODevice::ReadOnly))
        return 2;
    const QJsonArray jobs = QJsonDocument::fromJson(f.readAll()).array();
    qInstallMessageHandler(listen);
    int wrong = 0;
    for (const QJsonValue &v : jobs) {
        const QJsonObject job = v.toObject();
        said.clear();
        app.styleHints()->setColorScheme(job["dark"].toBool() ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
        {
            QQmlEngine engine;
            QQmlComponent c(&engine, QUrl::fromLocalFile(job["file"].toString()));
            std::unique_ptr<QObject> o(c.create());
            if (!o)
                said << c.errorString().trimmed();
            QQuickWindow own, *w = qobject_cast<QQuickWindow *>(o.get());
            if (auto *item = qobject_cast<QQuickItem *>(o.get())) {
                w = &own;
                item->setParentItem(own.contentItem());
                const QSize size(job["width"].toInt(390), job["height"].toInt(844));
                own.resize(size);
                item->setSize(size);
            } else if (w && job.contains("width")) {
                w->resize(job["width"].toInt(), job["height"].toInt());
            }
            if (w) {
                w->show();
                QTest::qWait(job["picture"].isString() ? 500 : 30);
            }
            if (const QString what = job["do"].toString(); o && !what.isEmpty()) {
                QQmlExpression e(qmlContext(o.get()), o.get(), what);
                e.evaluate();
                if (e.hasError())
                    said << e.error().toString();
                QTest::qWait(job["wait"].toInt(700));
            }
            if (w && job["picture"].isString() && !w->grabWindow().save(job["picture"].toString()))
                said << "no picture";
        }
        for (const QString &s : std::as_const(said))
            fprintf(stderr, "%s: %s\n", qPrintable(job["name"].toString()), qPrintable(s));
        wrong += !said.isEmpty();
    }
    fprintf(stderr, "%d of %d are right\n", int(jobs.size()) - wrong, int(jobs.size()));
    return wrong ? 1 : 0;
}
