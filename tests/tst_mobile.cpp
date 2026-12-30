// SPDX-License-Identifier: GPL-3.0-or-later
#include "workspace.h"

#include <QClipboard>
#include <QDir>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;

// The editor as it is on phones and tablets, on a computer.
class tst_Mobile : public QObject
{
    Q_OBJECT

    QQmlApplicationEngine engine;
    QQuickWindow *window = nullptr;
    Workspace *work = nullptr;

    void picture(const QString &name)
    {
        QTest::qWait(500);
        if (const QString to = qEnvironmentVariable("FACET_PICTURES"); !to.isEmpty())
            window->grabWindow().save(to + '/' + name + ".png"_L1);
    }
    QQuickItem *withText(const QString &t, QQuickItem *in = nullptr) const
    {
        QQuickItem *from = in ? in : window->contentItem()->parentItem() ? window->contentItem()->parentItem() : window->contentItem();
        QList<QQuickItem *> all{window->contentItem()};
        Q_UNUSED(from)
        QQuickItem *found = nullptr; // the furthest in: a drawer's is over the others
        for (qsizetype i = 0; i < all.size(); ++i) {
            if (all[i]->isVisible() && all[i]->property("text").toString() == t && all[i]->inherits("QQuickAbstractButton"))
                found = all[i];
            all += all[i]->childItems();
        }
        return found;
    }
    bool tap(const QString &t)
    {
        QQuickItem *i = withText(t);
        if (!i)
            return false;
        const QPoint p = i->mapToScene({i->width() / 2, i->height() / 2}).toPoint();
        static QPointingDevice *touch = QTest::createTouchDevice();
        QTest::touchEvent(window, touch).press(0, p);
        QTest::touchEvent(window, touch).release(0, p);
        QTest::qWait(400);
        return true;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        qputenv("FACET_NO_TRASH", "1");
        QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/FacetTest"_L1).removeRecursively();
        QCoreApplication::setApplicationName("FacetMobileTest");
        QCoreApplication::setOrganizationName("FacetTest");
        qputenv("FACET_MOBILE", "1");
        if (!qEnvironmentVariableIsSet("FACET_VIEWER"))
            qputenv("FACET_VIEWER", FACET_PROGRAM);
        QQuickStyle::setStyle("Basic");
        engine.loadFromModule("Facet", "Main");
        QVERIFY(!engine.rootObjects().isEmpty());
        window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        work = window->property("work").value<Workspace *>();
        QTest::qWait(500);
    }

    void nothingStartsByItself()
    {
        QVERIFY(work->current()); // the sample
        QVERIFY(!work->running());
        for (QObject *o : window->findChildren<QObject *>()) // nor does a menu open
            if (o->inherits("QQuickPopup"))
                QVERIFY2(!o->property("visible").toBool(), qPrintable(o->objectName() + o->property("title").toString()));
    }

    void phone()
    {
        window->resize(480, 860);
        picture("m-phone"_L1);
        QVERIFY(tap(u"☰"_s));
        picture("m-phone-menu"_L1);
        QVERIFY(withText("Open Folder…"));
        QVERIFY(tap("Files of Samples"));
        picture("m-phone-files"_L1);
        QVERIFY(tap("Counter.qml"));
    }

    void toolbox()
    {
        auto *text = window->property("editor").value<QQuickItem *>();
        text->setProperty("cursorPosition", text->property("text").toString().indexOf("    Column {"_L1) - 1);
        QVERIFY(tap("+"));
        picture("m-phone-tools"_L1);
        QVERIFY(tap("Buttons"));
        QVERIFY(tap("Switch"));
        QTest::qWait(400);
        QVERIFY2(text->property("text").toString().contains("    Switch {\n        text: \"Wi-Fi\""_L1), qPrintable(text->property("text").toString()));
        picture("m-phone-inserted"_L1);
        QVERIFY(QMetaObject::invokeMethod(text, "undo"));
    }

    // An on-screen keyboard composes a word, and only hands it over later.
    void composing()
    {
        auto *text = window->property("editor").value<QQuickItem *>();
        auto *list = window->findChild<QObject *>("suggestions"_L1);
        const QString before = text->property("text").toString();
        const int at = int(before.indexOf("    Column {"_L1));
        text->forceActiveFocus();
        text->setProperty("cursorPosition", at);
        for (const auto &t : {"A"_L1, "An"_L1, "Ani"_L1}) {
            QInputMethodEvent e(t, {});
            QCoreApplication::sendEvent(window->activeFocusItem() ? window->activeFocusItem() : text, &e);
            QTest::qWait(60);
        }
        QCOMPARE(text->property("text").toString(), before); // nothing is in it yet
        QTRY_VERIFY(list->property("visible").toBool());
        const QVariantList offers = list->property("offers").toList();
        QCOMPARE(offers.value(0).toMap()["name"_L1].toString().left(3), "Ani"_L1);
        picture("m-phone-composing"_L1);
        // The platform's keyboard commits when asked to; here nothing does, so it's done first.
        QInputMethodEvent e;
        e.setCommitString("Ani"_L1);
        QCoreApplication::sendEvent(text, &e);
        QTRY_VERIFY(list->property("visible").toBool());
        const QSize wide = window->size();
        window->resize(300, wide.height());
        QTRY_VERIFY(list->property("x").toReal() + list->property("width").toReal() <= 300);
        window->resize(wide);
        QTest::qWait(100);
        // By a tap on the second one. The text below must not take it for one of its own.
        auto *content = list->property("contentItem").value<QQuickItem *>();
        const QPoint p = content->mapToScene({60, 60}).toPoint();
        static QPointingDevice *touch = QTest::createTouchDevice();
        QTest::touchEvent(window, touch).press(0, p);
        QTest::touchEvent(window, touch).release(0, p);
        QTest::qWait(200);
        const QString after = text->property("text").toString();
        QVERIFY2(after.sliced(at).startsWith(offers.value(1).toMap()["name"_L1].toString() + " {"_L1), qPrintable(after));
        while (text->property("canUndo").toBool() && text->property("text").toString() != before)
            QMetaObject::invokeMethod(text, "undo");
    }

    void cursorStaysInSight()
    {
        auto *text = window->property("editor").value<QQuickItem *>();
        const QSize before = window->size();
        const auto line = [text] { return text->mapToScene(text->property("cursorRectangle").toRectF().center()).y(); };
        text->forceActiveFocus();
        text->setProperty("cursorPosition", 0);
        text->setProperty("cursorPosition", int(text->property("text").toString().indexOf("count += 1"_L1)));
        QTest::qWait(100);
        QVERIFY(line() > 330);
        window->resize(before.width(), 330); // as a keyboard does it
        QTRY_VERIFY2(line() > 50 && line() < 300, qPrintable(QString::number(line())));
        window->resize(before);
        QTest::qWait(200);
    }

    void longPress()
    {
        window->resize(480, 860);
        auto *text = window->property("editor").value<QQuickItem *>();
        QObject *menu = window->findChild<QObject *>("editMenu"_L1);
        static QPointingDevice *touch = QTest::createTouchDevice();
        const auto press = [&](const QString &word) {
            QRectF r;
            QMetaObject::invokeMethod(text, "positionToRectangle", Q_RETURN_ARG(QRectF, r), Q_ARG(int, int(text->property("text").toString().indexOf(word)) + 1));
            const QPoint p = text->mapToScene(r.center()).toPoint();
            QTest::touchEvent(window, touch).press(0, p);
            QTest::qWait(1100);
            QTest::touchEvent(window, touch).release(0, p);
            QTest::qWait(300);
        };
        QVERIFY(!menu->property("visible").toBool());
        press(u"count: 0"_s);
        QVERIFY(menu->property("opened").toBool());
        picture("m-phone-long-press"_L1);
        QCOMPARE(text->property("selectedText").toString(), "count"_L1);
        picture("m-phone-long-press"_L1);
        QVERIFY(withText("Cut") && withText("All") && withText("Rename “count”…"));
        QVERIFY(tap("Copy"));
        QTRY_VERIFY(!menu->property("visible").toBool());
        QCOMPARE(QGuiApplication::clipboard()->text(), "count"_L1);

        // A tap beside the menu closes it, and nothing else
        press(u"spacing"_s);
        QVERIFY(menu->property("opened").toBool());
        QTest::touchEvent(window, touch).press(0, {460, 700});
        QTest::touchEvent(window, touch).release(0, {460, 700});
        QTRY_VERIFY(!menu->property("visible").toBool());
        QTest::qWait(200);
        QCOMPARE(text->property("selectedText").toString(), "spacing"_L1);

        // The keyboard comes with a tap on the text, and only with that
        QVERIFY(!text->property("activeFocusOnPress").toBool());
        window->contentItem()->forceActiveFocus();
        QRectF line;
        QMetaObject::invokeMethod(text, "positionToRectangle", Q_RETURN_ARG(QRectF, line), Q_ARG(int, 0));
        const QPoint first = text->mapToScene(line.center()).toPoint();
        QTest::touchEvent(window, touch).press(0, first);
        QVERIFY(text->property("activeFocusOnPress").toBool());
        QTest::touchEvent(window, touch).release(0, first);
        QTRY_VERIFY(text->hasActiveFocus());
        QTRY_VERIFY(!text->property("activeFocusOnPress").toBool());

        // It begins at its top, wherever it was left
        press(u"spacing"_s);
        auto *list = menu->property("contentItem").value<QQuickItem *>();
        const qreal top = list->property("contentY").toReal();
        QMetaObject::invokeMethod(list, "positionViewAtEnd");
        QVERIFY(list->property("contentY").toReal() > top);
        QMetaObject::invokeMethod(menu, "close");
        QTRY_VERIFY(!menu->property("visible").toBool());
        press(u"spacing"_s);
        QCOMPARE(list->property("contentY").toReal(), top);
        QMetaObject::invokeMethod(menu, "close");
        QTRY_VERIFY(!menu->property("visible").toBool());

        // Within what is selected: that stays
        const QString all = text->property("text").toString();
        const int from = int(all.indexOf("width: 360"_L1)), to = int(all.indexOf("    color:"_L1));
        QMetaObject::invokeMethod(text, "select", Q_ARG(int, from), Q_ARG(int, to));
        press(u"height: 640"_s);
        QVERIFY(menu->property("opened").toBool());
        QCOMPARE(text->property("selectionStart").toInt(), from);
        QCOMPARE(text->property("selectionEnd").toInt(), to);
        QVERIFY(tap("Lines"));
        QTRY_VERIFY(withText("Move Up"));
        picture("m-phone-lines"_L1);
        QVERIFY(tap("Move Up"));
        QTRY_VERIFY(text->property("text").toString().contains("    width: 360\n    height: 640\n    property int count: 0\n"_L1));
        QMetaObject::invokeMethod(text, "undo");
        QCOMPARE(text->property("text").toString(), all);
        QVERIFY(!menu->property("visible").toBool());
    }

    void backClosesWindows()
    {
        QObject *dialog = window->findChild<QObject *>("exportDialog"_L1);
        QMetaObject::invokeMethod(dialog, "show");
        QTRY_VERIFY(dialog->property("opened").toBool());
        QCOMPARE(window->findChild<QQuickItem *>("exportName"_L1)->property("text").toString(), "Counter"_L1); // not Samples
        QTest::keyClick(window, Qt::Key_Escape); // on Android, Back
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QVERIFY(window->isVisible());
    }

    void starterPages()
    {
        QVERIFY(tap(u"☰"_s));
        QVERIFY(tap(u"New…"_s));
        picture("m-phone-new"_L1);
        QVERIFY(tap("Create"));
        QTRY_COMPARE(work->current()->name(), "Page.qml"_L1);
        QVERIFY(tap("Counter.qml"));
        QTRY_COMPARE(work->current()->name(), "Counter.qml"_L1);
    }

    void previewStarts()
    {
        QVERIFY(tap("Preview"));
        QTRY_VERIFY_WITH_TIMEOUT(work->session()->state() == Session::Running, 15000);
        // What the page says stays to be read when it's gone, as after Back
        emit work->session()->said({{"added"_L1, work->current()->path(), 12, 3, false},
                                    {"TypeError: Cannot read property 'count' of undefined, which is long enough for two lines here"_L1, work->current()->path(), 20, 1, true}});
        picture("m-phone-status"_L1);
        QVERIFY(tap("Messages: 2"));
        picture("m-phone-messages"_L1);
        QVERIFY(tap("Stop"));
        QTRY_VERIFY(!work->running());
        QCOMPARE(work->messages()->count(), 2);

        // A keyboard leaves half of the window, or less: there's always code to see
        const QSize before = window->size();
        auto *text = window->findChild<QQuickItem *>("messageRows"_L1);
        QVERIFY(text && text->isVisible());
        window->resize(before.width(), 330);
        QTRY_VERIFY(text->height() < 120);
        QVERIFY(text->isVisible());
        picture("m-phone-messages-keyboard"_L1);
        window->resize(before.width(), 220);
        QTRY_VERIFY(!text->isVisible());
        QVERIFY(withText("Messages: 2"));
        window->resize(before);
        QTRY_VERIFY(text->isVisible());

        QVERIFY(tap("Clear"));
        QCOMPARE(work->messages()->count(), 0);
        QVERIFY(tap("Close"));
        QVERIFY(!withText("Close"));
    }

    void tablet()
    {
        window->resize(1400, 860);
        picture("m-tablet"_L1);
        QVERIFY(tap(u"☰"_s));
        picture("m-tablet-menu"_L1);
        QVERIFY(!withText("Files of Samples")); // they're at the side
    }
};

QTEST_MAIN(tst_Mobile)
#include "tst_mobile.moc"
