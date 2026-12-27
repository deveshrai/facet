// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewer.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLocalSocket>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickView>
#include <QStyleHints>
#include <QTimer>
#include <qqmldebug.h>

using namespace Qt::StringLiterals;

namespace {

class Viewer : public QObject
{
public:
    Viewer(const QUrl &url, const QString &control, int run, bool testing, const QRect &geometry)
        : m_url(url), m_run(run), m_testing(testing), m_geometry(geometry)
    {
        connect(&m_control, &QLocalSocket::readyRead, this, [this] {
            while (m_control.canReadLine())
                handle(QJsonDocument::fromJson(m_control.readLine()).object());
        });
        // Without an editor there is nothing to show.
        connect(&m_control, &QLocalSocket::disconnected, qApp, &QCoreApplication::quit);
        connect(&m_control, &QLocalSocket::errorOccurred, qApp, &QCoreApplication::quit);
        m_control.connectToServer(control);
        connect(&m_engine, &QQmlEngine::quit, qApp, &QCoreApplication::quit);
        tell({{"is"_L1, "here"_L1}});
        m_control.waitForBytesWritten(1000);
        if (m_control.waitForReadyRead(1000)) // how it should look
            while (m_control.canReadLine())
                handle(QJsonDocument::fromJson(m_control.readLine()).object());
        load();
    }

    ~Viewer() override { m_control.disconnect(); clear(); }

private:
    void clear()
    {
        delete m_root;
        delete m_view;
    }

    void load()
    {
        if (QWindow *w = window(); w && w->isVisible())
            m_geometry = w->geometry(); // where it was
        clear();
        m_engine.clearSingletons();
        m_engine.clearComponentCache();
        delete m_component;
        m_component = new QQmlComponent(&m_engine, m_url, this);
        if (m_component->isLoading())
            connect(m_component, &QQmlComponent::statusChanged, this, &Viewer::create);
        else
            create();
    }

    void create()
    {
        if (m_component->isLoading())
            return;
        m_root = m_component->isReady() ? m_component->create() : nullptr;
        if (!m_root) {
            tell({{"is"_L1, "failed"_L1}, {"why"_L1, m_component->errorString()}});
            return;
        }
        QQuickWindow *w = qobject_cast<QQuickWindow *>(m_root);
        if (auto *item = qobject_cast<QQuickItem *>(m_root)) {
            m_view = new QQuickView(&m_engine, nullptr);
            m_view->setResizeMode(QQuickView::SizeRootObjectToView);
            m_view->setTitle(m_url.fileName());
            if (item->width() > 0 && item->height() > 0)
                m_view->resize(item->size().toSize());
            m_view->setContent(m_url, m_component, item);
            w = m_view;
        }
        if (w) {
#ifdef Q_OS_ANDROID
            w->showMaximized();
#else
            if (m_geometry.isValid())
                w->setGeometry(m_geometry);
            if (!m_size.isEmpty())
                w->resize(m_size);
            w->show();
#endif
        }
        tell({{"is"_L1, "loaded"_L1}});
    }

    QWindow *window() const { return m_view ? m_view.data() : qobject_cast<QWindow *>(m_root); }

    void handle(const QJsonObject &o)
    {
        const QString what = o["do"_L1].toString();
        if (what == "load"_L1) {
            load();
        } else if (what == "quit"_L1) {
            qApp->quit();
        } else if (what == "look"_L1) {
            m_size = {o["width"_L1].toInt(), o["height"_L1].toInt()};
            constexpr Qt::ColorScheme schemes[] = {Qt::ColorScheme::Unknown, Qt::ColorScheme::Light, Qt::ColorScheme::Dark};
            qApp->styleHints()->setColorScheme(schemes[qBound(0, o["scheme"_L1].toInt(), 2)]);
            if (QWindow *w = window(); w && !m_size.isEmpty())
                w->resize(m_size);
        } else if (what == "picture"_L1 && m_testing) {
            auto *w = qobject_cast<QQuickWindow *>(window());
            tell({{"is"_L1, "answer"_L1}, {"value"_L1, w && w->grabWindow().save(o["file"_L1].toString())}});
        } else if (what == "crash"_L1 && m_testing) {
            abort();
        } else if (what == "ask"_L1 && m_testing && m_root) {
            QQmlContext *c = qmlContext(m_root);
            QQmlExpression e(c ? c : m_engine.rootContext(), m_root, o["what"_L1].toString());
            const QVariant v = e.evaluate();
            tell({{"is"_L1, "answer"_L1}, {"value"_L1, e.hasError() ? QJsonValue(e.error().toString()) : QJsonValue::fromVariant(v)}});
        }
    }

    void tell(QJsonObject o)
    {
        o["run"_L1] = m_run;
        m_control.write(QJsonDocument(o).toJson(QJsonDocument::Compact) + '\n');
        m_control.flush();
    }

    const QUrl m_url;
    const int m_run;
    const bool m_testing;
    QRect m_geometry;
    QSize m_size;
    QLocalSocket m_control;
    QQmlEngine m_engine;
    QPointer<QQmlComponent> m_component;
    QPointer<QObject> m_root;
    QPointer<QQuickView> m_view;
};

} // namespace

bool isViewer(int argc, char *argv[])
{
    for (int i = 1; i < argc; ++i)
        if (qstrcmp(argv[i], "--viewer") == 0)
            return true;
    return false;
}

int runViewer(int argc, char *argv[])
{
    // Only here: the editor itself never takes connections.
    QQmlDebuggingEnabler::enableDebugging(false);
    QGuiApplication app(argc, argv);
    QCommandLineParser p;
    p.addOptions({{"viewer"_L1, {}, "file"_L1}, {"control"_L1, {}, "name"_L1}, {"run"_L1, {}, "n"_L1},
                  {"geometry"_L1, {}, "x,y,w,h"_L1}, {"testing"_L1, {}}});
    p.process(app);
    QRect g;
    if (const auto n = p.value("geometry"_L1).split(','); n.size() == 4)
        g = {n[0].toInt(), n[1].toInt(), n[2].toInt(), n[3].toInt()};
    Viewer v(QUrl::fromLocalFile(p.value("viewer"_L1)), p.value("control"_L1), p.value("run"_L1).toInt(),
             p.isSet("testing"_L1), g);
    return app.exec();
}
