// SPDX-License-Identifier: GPL-3.0-or-later
#include "workspace.h"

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
        for (qsizetype i = 0; i < all.size(); ++i) {
            if (all[i]->isVisible() && all[i]->property("text").toString() == t && all[i]->inherits("QQuickAbstractButton"))
                return all[i];
            all += all[i]->childItems();
        }
        return nullptr;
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

    void previewStarts()
    {
        QVERIFY(tap("Preview"));
        QTRY_VERIFY_WITH_TIMEOUT(work->session()->state() == Session::Running, 15000);
        QVERIFY(tap("Stop"));
        QTRY_VERIFY(!work->running());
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
