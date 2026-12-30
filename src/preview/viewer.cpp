// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewer.h"
#include "message.h"
#include "state.h"

#include <private/qqmlmetatype_p.h>
#include <private/qv4engine_p.h>
#include <private/qv4stackframe_p.h>
#include <private/qv4compileddata_p.h>

#include <QCommandLineParser>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLibrary>
#include <QLocalSocket>
#include <QMutex>
#include <QQmlAbstractUrlInterceptor>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSslSocket>
#include <QStyleHints>
#include <QThread>
#include <QTimer>
#include <qqmldebug.h>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <functional>
#include <thread>
#include <utility>
#ifdef Q_OS_UNIX
#include <unistd.h>
#endif

using namespace Qt::StringLiterals;

namespace {

// The file, running. A changed file gets a new one of these, which takes over when it works.
struct App
{
    std::unique_ptr<QQmlEngine> engine = std::make_unique<QQmlEngine>();
    std::unique_ptr<QQmlComponent> component;
    QPointer<QObject> root;
    QList<QObject *> singletons; // the folder's own
    State::Values begins;        // its state when it was new
    int stacked = 0;

    ~App()
    {
        delete root;
        component.reset();
        engine.reset();
    }
    QQuickWindow *window() const { return qobject_cast<QQuickWindow *>(root); }
    QQuickItem *item() const { return qobject_cast<QQuickItem *>(root); }
};

// In an app that is built, qrc:/qt/qml/Shop/icons/bag.svg is icons/bag.svg beside its CMakeLists.txt, and
// the module Shop is described in a file there. Here, the editor describes it.
class Resources : public QQmlAbstractUrlInterceptor
{
public:
    static inline QString module, folder;
    QUrl intercept(const QUrl &url, DataType type) override
    {
        if (module.isEmpty() || url.scheme() != "qrc"_L1)
            return url;
        const QString in = "/qt/qml/"_L1 + QString(module).replace('.'_L1, '/'_L1) + '/'_L1, path = url.path();
        if (!path.startsWith(in) || QFile::exists(':'_L1 + path))
            return url;
        return QUrl::fromLocalFile(folder + '/'_L1 + (type == QmldirFile && path == in + "qmldir"_L1 ? u"facet-qmldir"_s : path.sliced(in.size())));
    }
};

// Collects what the page says, for the editor. It goes to the terminal, or Android's log, as well.
class Ears
{
public:
    static constexpr int most = 200; // at a time; of more, the last

    void listen()
    {
        s_ears = this;
        s_before = qInstallMessageHandler(&Ears::heard);
    }
    ~Ears()
    {
        if (s_ears != this)
            return;
        qInstallMessageHandler(s_before);
        s_ears = nullptr;
    }

    // Only this one counts. The one before may go on for a moment after a change.
    void to(QQmlEngine *engine) { m_engine = engine; }

    // Mistakes come from here and not from Qt's own output, which doesn't tell whose they are.
    void follow(QQmlEngine *engine, const QUrl &folder)
    {
        engine->setOutputWarningsToStandardError(false);
        QObject::connect(engine, &QQmlEngine::warnings, engine, [this, engine, folder](const QList<QQmlError> &all) {
            for (const QQmlError &e : all)
                mistake(engine, e, folder);
        }, Qt::DirectConnection);
    }
    void mistake(QQmlEngine *engine, const QQmlError &e, const QUrl &folder)
    {
        s_deaf = true; // it comes by here again
        QMessageLogger(e.url().toString().toUtf8().constData(), e.line(), nullptr).warning().noquote().nospace() << e.toString();
        s_deaf = false;
        if (engine != m_engine)
            return;
        // "Cannot open: file:///…/kite.png" is clear without the folder, and callLater's remark says nothing.
        add({e.description().remove(folder.toString()).remove(" (exception occurred during delayed function evaluation)"_L1), place(e.url()), qMax(0, e.line()), 1,
             e.messageType() != QtDebugMsg && e.messageType() != QtInfoMsg});
    }

    QList<Message> take()
    {
        QMutexLocker lock(&m_mutex);
        return std::exchange(m_said, {});
    }
    static inline QString sources; // the folder with the C++
    std::function<void()> some; // there is something to take. From any thread

private:
    static QString place(const QUrl &u) { return u.isLocalFile() ? u.toLocalFile() : u.toString(); }

    static void heard(QtMsgType type, const QMessageLogContext &c, const QString &text)
    {
        if (s_before)
            s_before(type, c, text);
        if (s_deaf || !s_ears)
            return;
        s_deaf = true; // whatever sending it brings up
        s_ears->hear(type, c, text);
        s_deaf = false;
    }
    void hear(QtMsgType type, const QMessageLogContext &c, const QString &text)
    {
        const bool wrong = type != QtDebugMsg && type != QtInfoMsg;
        if (const QString path = QString::fromUtf8(c.file); !sources.isEmpty() && path.startsWith(sources + '/'_L1)) { // qDebug() in the C++ of the folder
            add({text, path, c.line, 1, wrong});
            return;
        }
        const auto from = QUrl(QString::fromUtf8(c.file));
        if (from.scheme() != "file"_L1 && from.scheme() != "qrc"_L1) { // not by QML
            const QLatin1StringView category(c.category);
            if (wrong && !text.startsWith("Facet:"_L1) && !windowGone(text) && !category.startsWith("qt.qpa."_L1)) // about the system's windows and fonts
                add({text, {}, 0, 1, true});
            return;
        }
        // console.log in the page before. Only an engine that is in a function right now can call it.
        if (QThread::isMainThread() && !text.startsWith(QLatin1StringView(c.file)) && (!m_engine || !m_engine->handle()->currentStackFrame))
            return;
        add({text, place(from), c.line, 1, wrong});
    }
    // Android takes the window away while Qt still draws: on Back, on Stop, when it goes to the
    // background. Nothing the page has done.
    static bool windowGone(const QString &text)
    {
        return text.startsWith("makeCurrent(): no EGLSurface"_L1) || text.startsWith("QRhiGles2: Failed to make context current"_L1)
            || text == "Failed to start frame"_L1 || text.startsWith("This plugin does not support "_L1); // raise(), on Wayland
    }
    void add(Message m)
    {
        constexpr int longest = 4000;
        if (m.text.size() > longest)
            m.text = m.text.left(longest) + u'…';
        {
            QMutexLocker lock(&m_mutex);
            if (const qsizetype i = Message::find(m_said, m); i >= 0)
                ++m_said[i].times;
            else
                m_said << m;
            if (m_said.size() > most)
                m_said.removeFirst();
        }
        if (some)
            some();
    }

    static inline Ears *s_ears = nullptr;
    static inline QtMessageHandler s_before = nullptr;
    static inline thread_local bool s_deaf = false;
    QQmlEngine *m_engine = nullptr;
    QMutex m_mutex;
    QList<Message> m_said;
};

class Viewer : public QObject
{
public:
    Viewer(const QUrl &url, const QString &control, int run, bool testing, const QRect &geometry)
        : m_url(url), m_run(run), m_testing(testing), m_geometry(geometry)
    {
        connect(&m_control, &QLocalSocket::readyRead, this, &Viewer::listen);
        // Without an editor there is nothing to show.
        // Not at once: before the program runs, quit() does nothing.
        connect(&m_control, &QLocalSocket::disconnected, qApp, &QCoreApplication::quit, Qt::QueuedConnection);
        connect(&m_control, &QLocalSocket::errorOccurred, qApp, &QCoreApplication::quit, Qt::QueuedConnection);
        m_control.connectToServer(control);
        tell({{"is"_L1, "here"_L1}, {"pid"_L1, double(QCoreApplication::applicationPid())}});
        m_control.waitForBytesWritten(1000);
        if (m_control.waitForReadyRead(1000)) // how it should look, and where it was
            listen();
        m_note.setSingleShot(true);
        m_note.setInterval(250);
        connect(&m_note, &QTimer::timeout, this, &Viewer::noteState);
        m_pass.setSingleShot(true);
        m_pass.setInterval(50);
        connect(&m_pass, &QTimer::timeout, this, &Viewer::passOn);
        m_place.setSingleShot(true);
        m_place.setInterval(200);
        connect(&m_place, &QTimer::timeout, this, [this] { // should there be another preview, it goes there
            if (const QWindow *w = window(); w && w->isVisible() && !(w->windowStates() & Qt::WindowMinimized))
                tell({{"is"_L1, "moved"_L1}, {"x"_L1, w->x()}, {"y"_L1, w->y()}, {"width"_L1, w->width()}, {"height"_L1, w->height()}});
        });
        m_ears.some = [this] {
            if (!QThread::isMainThread())
                QMetaObject::invokeMethod(&m_pass, qOverload<>(&QTimer::start), Qt::QueuedConnection);
            else if (!m_loading && (!m_passed.isValid() || m_passed.elapsed() > 200))
                passOn(); // at once: perhaps it's in a loop, or about to crash
            else if (!m_pass.isActive())
                m_pass.start();
        };
        m_ears.listen();
        if (m_control.state() != QLocalSocket::UnconnectedState) // Android can bring the window back without the editor
            load();
        if (m_app)
            State::restore(m_app->root, m_app->singletons, m_saved);
        qApp->installEventFilter(this);
        // Sent to the background on Android, or minimized. Nothing runs there, so say it now.
        connect(qApp, &QGuiApplication::applicationStateChanged, this, &Viewer::noteVisible);
    }

    ~Viewer() override
    {
        passOn();
        m_ears.some = {};
        m_ears.to(nullptr);
        m_control.disconnect();
        m_old.reset();
        m_message.reset();
        m_app.reset();
        delete m_host;
    }

    bool eventFilter(QObject *o, QEvent *e) override
    {
        switch (e->type()) {
        case QEvent::Expose: case QEvent::Hide: case QEvent::WindowStateChange:
            QTimer::singleShot(0, this, &Viewer::noteVisible);
            break;
        case QEvent::Move: case QEvent::Resize:
            if (o == window())
                m_place.start();
            break;
        case QEvent::MouseButtonRelease: case QEvent::TouchEnd: case QEvent::KeyRelease: case QEvent::Wheel:
            m_note.start(); // someone did something
            break;
        default:
            break;
        }
        return false;
    }

private:
    QList<QObject *> singletons(QQmlEngine *engine) const
    {
        const QString folder = QFileInfo(m_url.toLocalFile()).path();
        QFile f(folder + "/qmldir"_L1);
        QStringList names;
        if (f.open(QIODevice::ReadOnly))
            for (const QByteArray &line : f.readAll().split('\n'))
                if (const auto words = line.simplified().split(' '); words.size() >= 3 && words[0] == "singleton")
                    names << QString::fromUtf8(words[1]);
        if (names.isEmpty())
            return {};
        QQmlComponent c(engine);
        c.setData(QByteArray("import QtQml\nQtObject { property var all: [" + names.join(',').toUtf8() + "] }"), m_url.resolved(QUrl("facet-all.qml"_L1)));
        const std::unique_ptr<QObject> o(c.create());
        QList<QObject *> all;
        if (o)
            for (const QVariant &v : o->property("all").toList())
                if (QObject *s = v.value<QObject *>())
                    all << s;
        return all;
    }

    // Qt remembers the types of each file for the whole process, not for each engine, and takes the
    // new file for the old one: a component written into it since then "is not a type". Hot reload
    // makes it forget the same way.
    void forgetTypes()
    {
        const QDir folder(QFileInfo(m_url.toLocalFile()).path());
        for (const QString &name : folder.entryList({"*.qml"_L1, "*.js"_L1, "*.mjs"_L1}, QDir::Files))
            while (const auto unit = QQmlMetaType::obtainCompilationUnit(QUrl::fromLocalFile(folder.filePath(name))))
                QQmlMetaType::deepClearCompositeType(unit);
    }

    // True if the file could be started. What was there before stays if not.
    bool load(bool keepState = true)
    {
        forgetTypes();
        passOn(); // the last of what's there now
        m_loading = true;
        auto app = std::make_unique<App>();
        // After the app here, so that it runs before that one goes.
        const auto loaded = qScopeGuard([this] {
            if (!m_loading)
                return;
            m_loading = false; // It didn't work, and why is said elsewhere. What was there goes on
            m_ears.take();
            m_ears.to(m_app ? m_app->engine.get() : nullptr);
        });
        const QUrl folder = m_url.adjusted(QUrl::RemoveFilename);
        static Resources resources;
        if (!Resources::module.isEmpty())
            app->engine->addUrlInterceptor(&resources);
        m_ears.follow(app->engine.get(), folder);
        m_ears.to(app->engine.get());
        connect(app->engine.get(), &QQmlEngine::quit, qApp, &QCoreApplication::quit);
        connect(app->engine.get(), &QQmlEngine::exit, qApp, &QCoreApplication::exit);
        app->component = std::make_unique<QQmlComponent>(app->engine.get(), m_url);
        while (app->component->isLoading()) // something from the network
            QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents | QEventLoop::WaitForMoreEvents);
        if (app->component->isReady()) {
            QObject *o = app->component->beginCreate(app->engine->rootContext());
            app->root = o;
            if (o && o->isWindowType()) {
                o->setProperty("visible", false); // until it's ready to take over
                o->setProperty("_q_showWithoutActivating", true); // the keyboard stays with the editor
            }
            app->component->completeCreate();
        }
        if (!app->root) {
            tell({{"is"_L1, m_app && keepState ? "refused"_L1 : "failed"_L1}, {"why"_L1, app->component->errorString()}});
            if (!keepState)
                m_app.reset(); // that was another file
            if (!m_app)
                sayWhy(app->component->errorString());
            return false;
        }
        const QList<QQmlError> complaints = app->component->errors();
        for (const QQmlError &e : complaints)
            m_ears.mistake(app->engine.get(), e, folder); // it shows all the same: a property that is required, for instance
        app->singletons = singletons(app->engine.get());
        app->begins = State::read(app->root, app->singletons);
        app->stacked = State::stacked(app->root);
        if (m_app && keepState) {
            const State::Values now = State::read(m_app->root, m_app->singletons), before = m_app->begins;
            State::restore(app->root, app->singletons, before, now, app->begins);
            // Again when it has its size: how far something is scrolled depends on that.
            QTimer::singleShot(0, app->root, [a = app.get(), before, now] {
                State::restore(a->root, a->singletons, before, now, a->begins);
            });
        }
        takeOver(std::move(app));
        tell({{"is"_L1, "loaded"_L1}});
        m_loading = false;
        passOn();
        return true;
    }

    // What the page has said, to the editor.
    void passOn()
    {
        if (m_loading)
            return;
        if (m_control.bytesToWrite() > 1000000) { // the editor is busy, or Android has stopped it
            m_pass.start();
            return;
        }
        const QList<Message> said = m_ears.take();
        if (said.isEmpty())
            return;
        QJsonArray all;
        for (const Message &m : said)
            all << m.toJson();
        tell({{"is"_L1, "said"_L1}, {"all"_L1, all}});
        m_passed.start();
    }

    // Nothing to show yet. A window that says so, not an empty place: on Android that would look
    // as if the preview hung, and after a while Android would take it for that, too.
    void sayWhy(const QString &errors)
    {
        const QStringList lines = errors.split('\n', Qt::SkipEmptyParts);
        const QString folder = m_url.adjusted(QUrl::RemoveFilename).toString();
        const QString why = lines.isEmpty() ? QString() : QString(lines.last()).remove(folder);
        if (m_message) {
            m_message->root->setProperty("why", why);
            m_message->window()->setTitle(m_url.fileName());
            return;
        }
        auto message = std::make_unique<App>();
        message->component = std::make_unique<QQmlComponent>(message->engine.get());
        message->component->setData(R"(import QtQuick
Window {
    property string why
    width: 390; height: 640
    color: "#12181f"
    Column {
        anchors.centerIn: parent
        width: Math.min(parent.width - 40, 420)
        spacing: 12
        Text { width: parent.width; text: qsTr("This can't be shown yet"); color: "#e3e8ee"; font.pixelSize: 20; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap }
        Text { width: parent.width; text: why; color: "#ff8a80"; font.pixelSize: 14; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap }
    }
})", m_url.resolved(QUrl("facet-message.qml"_L1)));
        message->root = message->component->createWithInitialProperties({{"why"_L1, why}});
        QQuickWindow *w = message->window();
        if (!w) {
            qWarning().noquote() << "Facet:" << message->component->errorString();
            return;
        }
        w->setTitle(m_url.fileName());
        w->setProperty("_q_showWithoutActivating", true);
        m_message = std::move(message);
        present(w);
    }

    void present(QQuickWindow *w, bool minimized = false)
    {
#ifdef Q_OS_ANDROID
        w->showMaximized();
#else
        if (m_geometry.isValid())
            w->setGeometry(m_geometry);
        if (!m_size.isEmpty())
            w->resize(m_size);
        if (minimized)
            w->showMinimized(); // where the one before was
        else
            w->show();
#endif
    }

    void takeOver(std::unique_ptr<App> app)
    {
        m_old = m_message ? std::move(m_message) : std::move(m_app); // one that is still waiting there goes now
        m_app = std::move(app);
        QQuickWindow *before = m_old && m_old->window() ? m_old->window() : m_host.data();
        if (before && before->isVisible())
            m_geometry = before->geometry();
        const bool active = before && before->isActive();
        const bool minimized = before && before->windowStates() & Qt::WindowMinimized;
        QQuickWindow *w = m_app->window();
        if (QQuickItem *item = m_app->item()) {
            const bool first = !m_host;
            if (first) {
                m_host = new QQuickWindow;
                m_host->setProperty("_q_showWithoutActivating", true);
                m_host->setTitle(m_url.fileName());
                connect(m_host, &QQuickWindow::widthChanged, this, &Viewer::fit);
                connect(m_host, &QQuickWindow::heightChanged, this, &Viewer::fit);
            }
            w = m_host;
            m_host->setTitle(m_url.fileName());
            if (first && item->width() > 0 && item->height() > 0)
                w->resize(item->size().toSize());
            item->setParentItem(m_host->contentItem());
            m_old.reset();
        } else if (w && m_host) {
            m_host->deleteLater();
            m_host = nullptr;
        }
        if (!w) {
            m_old.reset();
            return; // something without a window: nothing to see, and nothing wrong
        }
        present(w, minimized);
        fit();
        if (active)
            w->requestActivate();
        if (m_old) // it stays until the new one has something to show
            connect(w, &QQuickWindow::frameSwapped, this, [this] { m_old.reset(); },
                    Qt::ConnectionType(Qt::QueuedConnection | Qt::SingleShotConnection));
        QTimer::singleShot(400, w, [this, a = m_app.get()] {
            if (a == m_app.get())
                m_old.reset(); // a window nobody sees draws nothing
        });
    }

    void fit()
    {
        if (QQuickItem *i = m_app ? m_app->item() : nullptr; i && m_host)
            i->setSize(m_host->size());
    }

    QQuickWindow *window() const
    {
        return m_message ? m_message->window() : m_app && m_app->window() ? m_app->window() : m_host.data();
    }

    // The changed files come another way than the message about them. This one comes last.
    void waitForFiles(const QJsonObject &o)
    {
        const QString path = o["stamp"_L1].toString();
        const int wanted = o["number"_L1].toInt();
        QElapsedTimer t;
        for (t.start(); t.elapsed() < 2000; QThread::msleep(1)) {
            QFile f(path);
            if (f.open(QIODevice::ReadOnly) && f.readAll().toInt() >= wanted)
                return; // or a later one already: then its message is on the way too
        }
        qWarning("Facet: the changed files are late");
    }

    void noteVisible()
    {
        const QWindow *w = window();
        const Qt::ApplicationState s = qApp->applicationState();
        const bool hidden = w && (w->windowStates() & Qt::WindowMinimized
                                  || (m_mobile && (s == Qt::ApplicationHidden || s == Qt::ApplicationSuspended)));
        if (hidden == m_hidden)
            return;
        m_hidden = hidden;
        tell({{"is"_L1, hidden ? "hidden"_L1 : "shown"_L1}});
    }

    void noteState()
    {
        if (!m_app)
            return;
        const auto changed = State::changes(m_app->begins, State::read(m_app->root, m_app->singletons));
        const QJsonObject o = State::toJson(changed);
        if (o != m_saved)
            tell({{"is"_L1, "state"_L1}, {"values"_L1, o}});
        m_saved = o;
    }

    void listen()
    {
        QList<QJsonObject> all;
        while (m_control.canReadLine()) {
            all << QJsonDocument::fromJson(m_control.readLine()).object();
            m_newest = qMax(m_newest, all.last()["number"_L1].toInt());
        }
        for (const QJsonObject &o : std::as_const(all))
            handle(o);
    }

    void handle(const QJsonObject &o)
    {
        const QString what = o["do"_L1].toString();
        if (what == "change"_L1) {
            waitForFiles(o);
            if (o["number"_L1].toInt() < m_newest)
                return; // the next change has come already, and its files with it
            if (m_app && State::stacked(m_app->root) > m_app->stacked)
                tell({{"is"_L1, "stacked"_L1}}); // starting it again would lose the pages on the stack
            else if (load())
                m_note.start();
        } else if (what == "open"_L1) { // another file
            waitForFiles(o);
            m_url = QUrl::fromEncoded(o["file"_L1].toString().toLatin1());
            m_saved = {};
            if (m_host)
                m_geometry = m_host->geometry();
            load(false);
            if (QWindow *w = window()) {
                w->setProperty("_q_showWithoutActivating", true);
                if (w->windowStates() & Qt::WindowMinimized)
                    w->showNormal();
                w->raise();
            }
        } else if (what == "look"_L1) {
            m_size = {o["width"_L1].toInt(), o["height"_L1].toInt()};
            constexpr Qt::ColorScheme schemes[] = {Qt::ColorScheme::Unknown, Qt::ColorScheme::Light, Qt::ColorScheme::Dark};
            qApp->styleHints()->setColorScheme(schemes[qBound(0, o["scheme"_L1].toInt(), 2)]);
            if (o.contains("state"_L1))
                m_saved = o["state"_L1].toObject();
            if (QWindow *w = window(); w && !m_size.isEmpty() && !m_mobile)
                w->resize(m_size);
        } else if (what == "front"_L1) {
            if (QWindow *w = window()) {
                if (w->windowStates() & Qt::WindowMinimized || !w->isVisible())
                    w->showNormal();
                w->raise();
            }
        } else if (what == "quit"_L1) {
            qApp->quit();
        } else if (!m_testing) {
            return;
        } else if (what == "picture"_L1) {
            QQuickWindow *w = window();
            tell({{"is"_L1, "answer"_L1}, {"value"_L1, w && w->grabWindow().save(o["file"_L1].toString())}});
        } else if (what == "hide"_L1) {
            if (window())
                window()->showMinimized();
        } else if (what == "close"_L1) {
            if (window())
                window()->close();
        } else if (what == "crash"_L1) {
            abort();
        } else if (what == "ask"_L1 && m_app) {
            QQmlContext *c = qmlContext(m_app->root);
            QQmlExpression e(c ? c : m_app->engine->rootContext(), m_app->root, o["what"_L1].toString());
            const QVariant v = e.evaluate();
            m_note.start();
            tell({{"is"_L1, "answer"_L1}, {"value"_L1, e.hasError() ? QJsonValue(e.error().toString()) : QJsonValue::fromVariant(v)}});
        }
    }

    void tell(QJsonObject o)
    {
        o["run"_L1] = m_run;
        m_control.write(QJsonDocument(o).toJson(QJsonDocument::Compact) + '\n');
        m_control.flush();
    }

    QUrl m_url;
    const int m_run;
    const bool m_testing;
#ifdef Q_OS_ANDROID
    static constexpr bool m_mobile = true;
#else
    static constexpr bool m_mobile = false;
#endif
    bool m_hidden = false;
    QRect m_geometry;
    QSize m_size;
    QJsonObject m_saved;
    QTimer m_note, m_place;
    int m_newest = 0;
    Ears m_ears;
    QTimer m_pass;
    QElapsedTimer m_passed;
    bool m_loading = false; // what is said then belongs to the new page
    QLocalSocket m_control;
    QPointer<QQuickWindow> m_host; // for files that begin with an item, not a window
    std::unique_ptr<App> m_app, m_old;
    std::unique_ptr<App> m_message; // there instead, as long as the file has never worked
};

// Qt asks the editor for every file and folder in the previewed one, also while it tidies up, and waits
// for the answer. If the editor is gone there won't be one. This ends the process then, from outside.
void endInAnyCase(QCoreApplication *app)
{
    static std::atomic_bool quitting = false;
    QObject::connect(app, &QCoreApplication::aboutToQuit, app, [] { quitting = true; });
#if defined(Q_OS_UNIX) && !defined(Q_OS_ANDROID)
    const auto alone = [parent = getppid()] { return getppid() != parent; };
#else
    const auto alone = [] { return false; }; // Android's editor can't lose it without its connection
#endif
    std::thread([alone] {
        for (int late = 0; late < 5; late += quitting || alone())
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
        std::_Exit(0);
    }).detach();
}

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
    // The text comes from the editor, not from the disk, which the cache on disk goes by.
    qputenv("QML_DISABLE_DISK_CACHE", "1");
    QGuiApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(true);
#ifdef Q_OS_MACOS
    beAccessory();
#endif
    QCommandLineParser p;
    p.addOptions({{"viewer"_L1, {}, "file"_L1}, {"control"_L1, {}, "name"_L1}, {"run"_L1, {}, "n"_L1},
                  {"geometry"_L1, {}, "x,y,w,h"_L1}, {"testing"_L1, {}}});
    p.addOptions({{"library"_L1, {}, "file"_L1}, {"plugins"_L1, {}, "folder"_L1}, {"sources"_L1, {}, "folder"_L1}, {"module"_L1, {}, "name"_L1}, {"top"_L1, {}, "folder"_L1}});
    p.process(app);
    QRect g;
    if (const auto n = p.value("geometry"_L1).split(','); n.size() == 4)
        g = {n[0].toInt(), n[1].toInt(), n[2].toInt(), n[3].toInt()};
    endInAnyCase(&app);
#ifndef Q_OS_MACOS // there the bundle's name does
    // For Settings in the previewed files.
    QCoreApplication::setOrganizationName("Facet"_L1);
    QCoreApplication::setApplicationName("Facet preview"_L1);
#endif
#if QT_CONFIG(ssl)
    // Qt looks through the system's folders for OpenSSL before the first https. Once the preview is
    // connected each file there is a question to the editor, which took 8 seconds.
    QSslSocket::supportsSsl();
#endif
    const auto path = [&p](QLatin1StringView o) { return QUrl::fromPercentEncoding(p.value(o).toLatin1()); };
    if (p.isSet("library"_L1)) {
        if (const QString more = path("plugins"_L1); !more.isEmpty())
            app.setLibraryPaths(app.libraryPaths() << more); // of Qt's modules that Facet itself doesn't have
        Ears::sources = path("sources"_L1);
        QLibrary l(path("library"_L1)); // for as long as this runs
        l.setLoadHints(QLibrary::PreventUnloadHint);
        const auto begin = reinterpret_cast<void (*)()>(l.resolve("facet_register"));
        if (begin)
            begin();
        else
            qWarning().noquote() << "Facet: the C++ can't be loaded:" << l.errorString();
    }
    Resources::module = p.value("module"_L1);
    Resources::folder = path("top"_L1);
    if (p.isSet("module"_L1)) // the types themselves are known without it
        qmlRegisterModule(p.value("module"_L1).toLatin1().constData(), 1, 0);
    // Encoded, because Android takes arguments apart at spaces, and Macs take accents off letters.
    Viewer v(QUrl::fromEncoded(p.value("viewer"_L1).toLatin1()), p.value("control"_L1), p.value("run"_L1).toInt(), p.isSet("testing"_L1), g);
    return app.exec();
}
