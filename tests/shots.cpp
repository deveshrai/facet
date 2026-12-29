// SPDX-License-Identifier: GPL-3.0-or-later
// Makes the manual's pictures of Facet: shots <folder with the samples> <folder for the pictures>
#include "workspace.h"

#include <QDir>
#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

static QQuickWindow *window;
static Workspace *work;
static QQuickItem *text;
static QString to;

static void wait(int ms = 500) { QTest::qWait(ms); }

static QString shown() { return text->property("text").toString(); }

static void cursorAfter(const QString &what)
{
    const qsizetype at = shown().indexOf(what);
    if (at < 0)
        qFatal("There is no %s", qPrintable(what));
    text->forceActiveFocus();
    text->setProperty("cursorPosition", int(at + what.size()));
}

static void put(const QString &t)
{
    for (QChar c : t) {
        if (c == '\n'_L1) {
            QTest::keyClick(window, Qt::Key_Return);
            continue;
        }
        QKeyEvent press(QEvent::KeyPress, 0, Qt::NoModifier, QString(c)), release(QEvent::KeyRelease, 0, Qt::NoModifier, QString(c));
        QCoreApplication::sendEvent(window, &press);
        QCoreApplication::sendEvent(window, &release);
        QTest::qWait(20);
    }
}

static QImage preview()
{
    const QString file = QDir::temp().filePath("facet-shot.png"_L1);
    QFile::remove(file);
    QSignalSpy spy(work->session(), &Session::answered);
    work->session()->picture(file);
    if (!spy.wait(4000) || !QFile::exists(file))
        qFatal("No picture of the preview");
    return QImage(file);
}

static QImage editor()
{
    wait();
    return window->grabWindow();
}

// Beside one another, as they are on the screen, with room around them.
static void save(const QString &name, const QList<QImage> &images, int height = 0)
{
    const int gap = 28;
    int w = gap, h = 0;
    QList<QImage> all;
    for (QImage i : images) {
        i.setDevicePixelRatio(1);
        if (height && i.height() > height)
            i = i.scaledToHeight(height, Qt::SmoothTransformation);
        all << i;
        w += i.width() + gap;
        h = qMax(h, i.height());
    }
    QImage r(w, h + 2 * gap, QImage::Format_RGB32);
    r.fill(QColor("#39424c"));
    QPainter p(&r);
    p.setRenderHint(QPainter::Antialiasing);
    int x = gap;
    for (const QImage &i : all) {
        QPainterPath path;
        path.addRoundedRect(QRectF(x, gap, i.width(), i.height()), 14, 14);
        p.setClipPath(path);
        p.drawImage(x, gap, i);
        x += i.width() + gap;
    }
    p.end();
    r.scaledToWidth(qMin(w, 1800), Qt::SmoothTransformation).save(to + '/' + name + ".png"_L1);
}

// Numbers on things, for a list below the picture.
static void number(QImage *i, const QList<QPointF> &places)
{
    const qreal k = window->effectiveDevicePixelRatio();
    i->setDevicePixelRatio(1);
    QPainter p(i);
    p.setRenderHint(QPainter::Antialiasing);
    QFont f = QGuiApplication::font();
    f.setPixelSize(int(15 * k));
    f.setBold(true);
    p.setFont(f);
    for (int n = 0; n < places.size(); ++n) {
        const QRectF r(places[n].x() * k - 13 * k, places[n].y() * k - 13 * k, 26 * k, 26 * k);
        p.setPen(QPen(Qt::white, 2 * k));
        p.setBrush(QColor("#d9480f"));
        p.drawEllipse(r);
        p.setPen(Qt::white);
        p.drawText(r, Qt::AlignCenter, QString::number(n + 1));
    }
}

static QQuickItem *withText(const QString &t)
{
    QList<QQuickItem *> all{window->contentItem()};
    QQuickItem *found = nullptr;
    for (qsizetype i = 0; i < all.size(); ++i) {
        if (all[i]->isVisible() && all[i]->property("text").toString() == t && all[i]->inherits("QQuickAbstractButton"))
            found = all[i];
        all += all[i]->childItems();
    }
    return found;
}

static QPointF middle(const QString &t, qreal dx = 0, qreal dy = 0)
{
    QQuickItem *i = withText(t);
    if (!i)
        qFatal("There is no %s", qPrintable(t));
    return i->mapToScene({i->width() / 2 + dx, i->height() / 2 + dy});
}

static void press(const QString &t)
{
    QTest::mouseClick(window, Qt::LeftButton, {}, middle(t).toPoint());
    wait(400);
}

static void open(const QString &path)
{
    QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(path)));
    for (int i = 0; i < 150 && work->session()->state() != Session::Running; ++i)
        wait(100);
    wait(1500);
}

int main(int argc, char *argv[])
{
    qputenv("QT_QUICK_CONTROLS_STYLE", "Material"); // for the previews
    QGuiApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setApplicationName("FacetShots");
    QCoreApplication::setOrganizationName("FacetTest");
    QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/Drafts"_L1).removeRecursively(); // of the last time
    qputenv("FACET_VIEWER", FACET_PROGRAM);
    const QDir samples(app.arguments().at(1));
    to = QDir(app.arguments().at(2)).absolutePath();
    QTemporaryDir dir;
    const auto copy = [&](const QString &from, const QString &name) {
        QDir(dir.path()).mkdir(name);
        const QDir d(samples.filePath(from));
        for (const QString &f : d.entryList(QDir::Files))
            QFile::copy(d.filePath(f), dir.filePath(name + '/' + f));
        return dir.filePath(name);
    };
    const QString recipes = copy("4 Recipe book"_L1, "Recipes"_L1), card = copy("2 Profile card"_L1, "Profile"_L1);
    copy("1 Counter"_L1, "First"_L1);

    const auto start = [&](bool mobile) {
        qputenv("FACET_MOBILE", mobile ? "1" : "0");
        auto *e = new QQmlApplicationEngine;
        e->loadFromModule("Facet", "Main");
        window = qobject_cast<QQuickWindow *>(e->rootObjects().value(0));
        work = window->property("work").value<Workspace *>();
        text = window->property("editor").value<QQuickItem *>();
        work->session()->testing = true;
        work->stopPreview(); // the first one doesn't know that yet
        app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);
        window->requestActivate();
        wait();
        return e;
    };
    QQuickStyle::setStyle("Basic");
    QQmlApplicationEngine *engine = start(false);

    // The whole of it
    window->resize(1000, 760);
    open(recipes);
    press("Phone"_L1);
    while (!withText("Light"_L1)) // it remembers what was chosen
        press(withText("Auto"_L1) ? "Auto"_L1 : "Dark"_L1);
    QTest::mouseMove(window, {500, 600});
    cursorAfter("title: \"Recipes\""_L1);
    QImage e = editor();
    number(&e, {{110, 320}, {390, 22}, middle("Tablet"_L1, 0, 26), middle("Light"_L1, 0, 26), middle("Stop"_L1, 0, 26),
                {700, 420}, {700, 742}});
    save("window"_L1, {e, preview()}, 1520);

    // Both sizes of one page
    const QImage phone = preview();
    press("Tablet"_L1);
    wait(1200);
    save("sizes"_L1, {phone, preview()}, 1100);
    press("Phone"_L1);

    // Suggestions
    window->resize(760, 520);
    open(card);
    work->openName("Avatar.qml"_L1);
    wait();
    cursorAfter("radius: width / 2"_L1);
    put("\nan"_L1);
    wait();
    const QImage one = editor();
    QTest::keyClick(window, Qt::Key_Escape);
    QTest::keyClick(window, Qt::Key_Backspace);
    QTest::keyClick(window, Qt::Key_Backspace);
    put("border.color: \"li"_L1);
    wait();
    save("suggestions"_L1, {one, editor()}, 1040);
    QTest::keyClick(window, Qt::Key_Escape);
    work->close(work->current());

    // A mistake
    work->openName("Main.qml"_L1);
    wait();
    cursorAfter("text: \"Ada Lovelace\""_L1);
    put("\ncolr: \"teal\""_L1);
    wait(1500);
    QTest::keyClick(window, Qt::Key_Escape);
    save("mistake"_L1, {editor()});
    work->close(work->current());

    // What a page says while it runs
    QDir(dir.path()).mkdir("Cart"_L1);
    QFile cart(dir.filePath("Cart/Cart.qml"_L1));
    if (!cart.open(QIODevice::WriteOnly))
        qFatal("No file to write to");
    cart.write(R"(import QtQuick
import QtQuick.Controls.Material

Rectangle {
    id: page
    property var things: ["Tea", "Bread"]
    width: 390
    height: 844
    Material.accent: Material.Teal

    function add(thing) {
        things = [...things, thing]
        console.log("in the cart:", things.join(", "))
        total.text = things.lenght.toFixed()
    }

    Column {
        anchors.centerIn: parent
        spacing: 16

        Label {
            id: total
            text: page.things.length
            font.pixelSize: 64
        }
        Button {
            text: "Add apples"
            highlighted: true
            onClicked: page.add("Apples")
        }
    }
}
)");
    cart.close();
    window->resize(900, 720);
    open(dir.filePath("Cart"_L1));
    for (int i = 0; i < 3; ++i) {
        work->session()->ask("Qt.callLater(add, \"Apples\"); 1"_L1);
        wait(300);
    }
    const QImage noted = editor();
    press("Messages: 4"_L1);
    save("messages"_L1, {noted, editor()}, 1200);
    press("Close"_L1);

    // The menu in the text, and the export
    window->resize(900, 860);
    open(dir.filePath("Cart"_L1));
    {
        QRectF r;
        QMetaObject::invokeMethod(text, "positionToRectangle", Q_RETURN_ARG(QRectF, r), Q_ARG(int, int(shown().indexOf("total\n"_L1)) + 1));
        QTest::mouseClick(window, Qt::RightButton, {}, text->mapToScene(r.center()).toPoint());
        const QImage menu = editor();
        QTest::keyClick(window, Qt::Key_Escape);
        QMetaObject::invokeMethod(window->findChild<QObject *>("editMenu"_L1), "close");
        wait();
        QObject *dialog = window->findChild<QObject *>("exportDialog"_L1);
        QMetaObject::invokeMethod(dialog, "show");
        dialog->setProperty("where", u"/Users/ada/Projects"_s);
        window->findChild<QQuickItem *>("exportName"_L1)->setProperty("text", u"Shopping"_s);
        window->findChild<QQuickItem *>("exportId"_L1)->setProperty("text", u"org.example.shopping"_s);
        save("menu"_L1, {menu, editor()}, 1500);
        QMetaObject::invokeMethod(dialog, "close");
    }

    // The toolbox
    window->resize(900, 640);
    wait();
    open(dir.filePath("First"_L1));
    cursorAfter("font.bold: true\n        }"_L1);
    press("Components"_L1);
    for (const QVariant &t : work->toolbox())
        if (t.toMap()["name"_L1] == "Slider"_L1)
            QMetaObject::invokeMethod(window, "insertTool", Q_ARG(QVariant, t.toMap()["index"_L1]));
    wait(1500);
    save("toolbox"_L1, {editor(), preview()}, 1280);
    press("Files"_L1);

    // C++: a new class, and one with the page that uses it
    window->resize(900, 640);
    open(copy("8 Reading time"_L1, "Reading"_L1));
    work->allowCpp();
    for (int i = 0; i < 300 && !(work->cpp() == Workspace::CppReady && work->session()->state() == Session::Running); ++i)
        wait(100);
    wait(1500);
    preview().save(to + "/t8-end.png"_L1);
    work->openName("TextStats.h"_L1);
    wait();
    {
        const QImage code = editor();
        QMetaObject::invokeMethod(window->findChild<QObject *>("starters"_L1), "show", Q_ARG(QVariant, QString()), Q_ARG(QVariant, true));
        wait(800);
        save("cpp"_L1, {editor(), code}, 1280);
        QMetaObject::invokeMethod(window->findChild<QObject *>("starters"_L1), "close");
    }

    // A new page
    QMetaObject::invokeMethod(window->findChild<QObject *>("starters"_L1), "show", Q_ARG(QVariant, QString()), Q_ARG(QVariant, false));
    wait(800);
    save("new"_L1, {editor()});
    work->stopPreview();
    delete engine;

    // As on a phone. What was changed for the pictures above isn't to come back
    QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/Drafts"_L1).removeRecursively();
    engine = start(true);
    window->resize(480, 860);
    QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(recipes)));
    wait(800);
    QList<QImage> phones{editor()};
    press(u"☰"_s);
    phones << editor();
    press("Files of Recipes"_L1);
    phones << editor();
    press("Main.qml"_L1);
    press("+"_L1);
    press("Lists"_L1);
    phones << editor();
    save("phone"_L1, phones, 1400);
    delete engine;
    return 0;
}
