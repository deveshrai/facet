// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.h"

#include <QElapsedTimer>
#include <QFileInfo>
#include <QProcess>
#include <QJsonValue>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

// Runs the real viewer in its own process and asks it what it shows.
class tst_Preview : public QObject
{
    Q_OBJECT

    const QString page = uR"(import QtQuick
Rectangle {
    id: page
    property int count: 0
    property string shade: "" + color
    property alias label: t
    width: 200; height: 200
    color: "#ff0000"
    Text { id: t; text: "n " + page.count }
}
)"_s;
    QTemporaryDir dir;
    QString file;
    std::unique_ptr<Session> s;

    QJsonValue ask(const QString &e)
    {
        QSignalSpy spy(s.get(), &Session::answered);
        s->ask(e);
        return spy.wait(3000) ? spy.first().first().toJsonValue() : QJsonValue("(no answer)"_L1);
    }
    // How long until the expression has that value, or -1.
    qint64 until(const QString &e, const QJsonValue &v, int most = 5000)
    {
        QElapsedTimer t;
        for (t.start(); t.elapsed() < most && s->state() == Session::Running; QTest::qWait(3))
            if (ask(e) == v)
                return t.elapsed();
        qWarning() << e << "is" << ask(e) << "not" << v << "; problem:" << s->problem();
        return -1;
    }
    QString with(const QString &a, const QString &b) const { return QString(page).replace(a, b); }

private slots:
    void init()
    {
        file = dir.filePath("Page.qml"_L1);
        s = std::make_unique<Session>(qEnvironmentVariable("FACET_VIEWER", QStringLiteral(FACET_PROGRAM)));
        s->testing = true;
        s->setText(file, page);
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(page.toUtf8());
        f.close();
        s->show(file);
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        QCOMPARE(s->problem(), QString());
        QCOMPARE(ask("shade"_L1), QJsonValue("#ff0000"_L1));
    }
    void cleanup() { s.reset(); }

    void changeKeepsTheState()
    {
        QCOMPARE(ask("count = 5; count"_L1), QJsonValue(5));
        qint64 worst = 0;
        const QStringList colors{"#00ff00"_L1, "#0000ff"_L1, "#123456"_L1, "#abcdef"_L1, "#ff00ff"_L1};
        for (const QString &c : colors) {
            s->setText(file, with("#ff0000"_L1, c));
            const qint64 ms = until("shade"_L1, c);
            QVERIFY(ms >= 0);
            worst = qMax(worst, ms);
        }
        qInfo() << "slowest change:" << worst << "ms";
        QVERIFY(worst < 1000);
        QCOMPARE(ask("count"_L1), QJsonValue(5));
    }

    void changedBinding()
    {
        ask("count = 3; count"_L1);
        s->setText(file, with("\"n \" + page.count"_L1, "\"now \" + page.count * 2"_L1));
        QVERIFY(until("label.text"_L1, "now 6"_L1) >= 0);
        QCOMPARE(ask("count"_L1), QJsonValue(3));
    }

    void newItem()
    {
        ask("count = 2; count"_L1);
        s->setText(file, with("    Text { id: t;"_L1, "    Rectangle { objectName: \"new\"; width: 9; height: 9 }\n    Text { id: t;"_L1));
        QVERIFY(until("children.length"_L1, 2) >= 0);
        qInfo() << "after adding an item, count is" << ask("count"_L1);
        // and it goes on following
        s->setText(file, with("#ff0000"_L1, "#00ff00"_L1));
        QVERIFY(until("shade"_L1, "#00ff00"_L1) >= 0);
        QVERIFY(until("children.length"_L1, 1) >= 0);
    }

    void halfTypedTextIsHeldBack()
    {
        ask("count = 4; count"_L1);
        s->setText(file, with("color: \"#ff0000\""_L1, "color: \"#00ff0"_L1));
        QVERIFY(!s->problem().isEmpty());
        QCOMPARE(s->problemLine(), 9); // the string goes on into the next line
        QCOMPARE(ask("shade"_L1), QJsonValue("#ff0000"_L1));
        s->setText(file, with("#ff0000"_L1, "#00ff00"_L1));
        QVERIFY(until("shade"_L1, "#00ff00"_L1) >= 0);
        QCOMPARE(s->problem(), QString());
        QCOMPARE(ask("count"_L1), QJsonValue(4));
    }

    void unknownNameThenRight()
    {
        ask("count = 7; count"_L1);
        s->setText(file, with("color: \"#ff0000\""_L1, "colour: \"#00ff00\""_L1));
        QTRY_VERIFY_WITH_TIMEOUT(!s->problem().isEmpty(), 3000);
        qInfo() << "line" << s->problemLine() << s->problem();
        QCOMPARE(s->problemLine(), 8);
        s->setText(file, with("#ff0000"_L1, "#00ff00"_L1));
        QVERIFY(until("shade"_L1, "#00ff00"_L1) >= 0);
        QCOMPARE(s->problem(), QString());
        QCOMPARE(ask("count"_L1), QJsonValue(7));
    }

    void startsWithAMistake()
    {
        s = std::make_unique<Session>(qEnvironmentVariable("FACET_VIEWER", QStringLiteral(FACET_PROGRAM)));
        s->testing = true;
        s->setText(file, with("color: \"#ff0000\""_L1, "colour: \"#ff0000\""_L1));
        s->show(file);
        QTRY_VERIFY_WITH_TIMEOUT(!s->problem().isEmpty(), 15000);
        // It says so in a window, instead of having none.
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 5000);
        QSignalSpy spy(s.get(), &Session::answered);
        s->picture(dir.filePath("message.png"_L1));
        QVERIFY(spy.wait(3000));
        QCOMPARE(spy.first().first().toJsonValue(), QJsonValue(true));
        if (const QString to = qEnvironmentVariable("FACET_PICTURES"); !to.isEmpty())
            QFile::copy(dir.filePath("message.png"_L1), to + "/message.png"_L1);
        s->setText(file, page);
        QTRY_COMPARE_WITH_TIMEOUT(s->problem(), QString(), 5000);
        QVERIFY(until("shade"_L1, "#ff0000"_L1) >= 0);
    }

    void anotherFileOfTheFolder()
    {
        // A component and a singleton beside the page, which nothing but `pragma Singleton` declares.
        const QString part = dir.filePath("Part.qml"_L1), look = dir.filePath("Look.qml"_L1);
        const auto write = [](const QString &p, const QString &t) { QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(t.toUtf8()); };
        const QString partText = "import QtQuick\nText { property int n: 1; color: Look.ink }\n"_L1;
        const QString lookText = "pragma Singleton\nimport QtQuick\nQtObject { property color ink: \"#010203\" }\n"_L1;
        write(part, partText);
        write(look, lookText);
        s->setText(file, with("    Text {"_L1, "    property alias part: p\n    Part { id: p }\n    Text {"_L1));
        s->show(file);
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        QCOMPARE(s->problem(), QString());
        QCOMPARE(ask("\"\" + part.color"_L1), QJsonValue("#010203"_L1));
        ask("count = 9; count"_L1);
        s->setText(part, QString(partText).replace("n: 1"_L1, "n: 2"_L1));
        QVERIFY(until("part.n"_L1, 2) >= 0);
        QCOMPARE(ask("count"_L1), QJsonValue(9));
        s->setText(look, QString(lookText).replace("#010203"_L1, "#040506"_L1));
        const qint64 ms = until("\"\" + part.color"_L1, "#040506"_L1);
        qInfo() << "a changed singleton:" << ms << "ms, count" << ask("count"_L1) << s->problem();
        QVERIFY(ms >= 0);
        // A mistake there is reported there.
        s->setText(part, "import QtQuick\nText { nonsense: 1 }\n"_L1);
        QTRY_COMPARE_WITH_TIMEOUT(QFileInfo(s->problemFile()).fileName(), "Part.qml"_L1, 3000);
        QFile::remove(part);
        QFile::remove(look);
    }

    void names_data()
    {
        QTest::addColumn<QString>("name");
        for (const QString &n : {u"Main.qml"_s, u"lower.qml"_s, u"With space.qml"_s, u"Ünï.qml"_s, u"Hash#1.qml"_s,
                                 u"Per%20cent.qml"_s, u"with-dash.qml"_s, u"Two.ui.qml"_s, u"1st.qml"_s})
            QTest::newRow(qPrintable(n)) << n;
    }
    void names()
    {
        QFETCH(QString, name);
        file = dir.filePath(name);
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(page.toUtf8());
        f.close();
        s->setText(file, page);
        s->show(file);
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        QCOMPARE(s->problem(), QString());
        QCOMPARE(ask("count = 5; count"_L1), QJsonValue(5));
        for (int i = 1; i <= 9; ++i) {
            const QString c = u"#0a0b0%1"_s.arg(i);
            s->setText(file, with("#ff0000"_L1, c));
            QVERIFY(until("shade"_L1, c, 1500) >= 0);
        }
        QCOMPARE(ask("count"_L1), QJsonValue(5));
    }

    void sizeAndScheme()
    {
        s->setLook({390, 700}, Session::Dark);
        QVERIFY(until("width"_L1, 390) >= 0);
        QVERIFY(until("height"_L1, 700) >= 0);
        QVERIFY(until("Application.styleHints.colorScheme === Qt.ColorScheme.Dark"_L1, true) >= 0);
        s->show(file); // it stays so
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        QVERIFY(until("width"_L1, 390) >= 0);
    }

    // The reason for a process of its own.
    void outOfSight() // found on Android, where Back does it
    {
        QCOMPARE(ask("count = 8; count"_L1), QJsonValue(8));
        QVERIFY(!s->hidden());
        s->hideWindow();
        QTRY_VERIFY_WITH_TIMEOUT(s->hidden(), 3000);
        QCOMPARE(s->state(), Session::Running);
        s->setText(file, with("#ff0000"_L1, "#00ff00"_L1)); // it goes on following
        QVERIFY(until("shade"_L1, "#00ff00"_L1) >= 0);
        s->bringToFront();
        QTRY_VERIFY_WITH_TIMEOUT(!s->hidden(), 3000);
        QCOMPARE(ask("count"_L1), QJsonValue(8));
    }

    void backAfterACrash()
    {
        QCOMPARE(ask("count = 6; count"_L1), QJsonValue(6));
        QTest::qWait(500);
        QSignalSpy back(s.get(), &Session::crashedAndBack);
        s->crash();
        QTRY_COMPARE_WITH_TIMEOUT(back.count(), 1, 5000);
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        QCOMPARE(ask("count"_L1), QJsonValue(6)); // where it was
        QCOMPARE(s->problem(), QString());
    }

    void crashesAllTheTime()
    {
        for (int i = 0; i < 3; ++i) {
            QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
            QSignalSpy changes(s.get(), &Session::stateChanged);
            s->crash();
            QTRY_VERIFY_WITH_TIMEOUT(!changes.isEmpty(), 5000);
        }
        QTest::qWait(1000);
        QCOMPARE(s->state(), Session::Stopped); // enough
        QVERIFY(!s->problem().isEmpty());
        s->setText(file, with("#ff0000"_L1, "#00ff00"_L1));
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        QCOMPARE(s->problem(), QString());
        QCOMPARE(ask("shade"_L1), QJsonValue("#00ff00"_L1));
    }

    // A long evening's work. Set FACET_LONG for it.
    void memory()
    {
        if (!qEnvironmentVariableIsSet("FACET_LONG"))
            QSKIP("FACET_LONG isn't set");
        const auto size = [] {
            QProcess ps;
            ps.start("sh", {"-c", "ps -axo rss,command | grep -e '--viewer' | grep -v grep | sort -rn | head -1 | awk '{print $1}'"});
            ps.waitForFinished();
            return ps.readAll().trimmed().toInt() / 1024;
        };
        for (int i = 0; i <= 1500; ++i) {
            const QString c = u"#%1"_s.arg(i, 6, 16, QChar('0'));
            s->setText(file, with("#ff0000"_L1, c));
            QVERIFY(until("shade"_L1, c) >= 0);
            if (i % 300 == 0)
                qInfo() << i << "changes," << size() << "MB";
        }
    }

    // What an app has made of itself stays when its file changes.
    void stateStays()
    {
        const QString app = uR"(import QtQuick
import QtQuick.Controls.Basic
ApplicationWindow {
    id: w
    property int count: 1
    property var list: [1, 2]
    property alias bar: tabs; property alias view: view; property alias field: field; property alias pages: pages
    width: 300; height: 400; visible: true
    header: TabBar { id: tabs; TabButton { text: "a" } TabButton { text: "b" } TabButton { text: "c" } }
    StackLayoutLike { id: pages }
    TextField { id: field; width: 200 }
    ListView { id: view; y: 60; width: 200; height: 200; model: 100; delegate: Text { required property int index; text: index; height: 20 } }
    component StackLayoutLike: Item { property int shown: tabs.currentIndex }
}
)"_s;
        s->setText(file, app);
        s->show(file);
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        QCOMPARE(s->problem(), QString());
        ask("count = 5; list = [7, 8, 9]; bar.currentIndex = 2; field.text = 'typed'; view.contentY = 640; 1"_L1);
        s->setText(file, QString(app).replace("text: \"c\""_L1, "text: \"changed\""_L1));
        QVERIFY(until("bar.itemAt(2).text"_L1, "changed"_L1) >= 0);
        QCOMPARE(ask("count"_L1), QJsonValue(5));
        QCOMPARE(ask("list.join()"_L1), QJsonValue("7,8,9"_L1));
        QCOMPARE(ask("bar.currentIndex + pages.shown"_L1), QJsonValue(4));
        QCOMPARE(ask("field.text"_L1), QJsonValue("typed"_L1));
        QVERIFY(until("view.contentY"_L1, 640, 1000) >= 0);
        QCOMPARE(ask("visible"_L1), QJsonValue(true));
        // An edited value wins over the app's.
        s->setText(file, QString(app).replace("count: 1"_L1, "count: 42"_L1));
        QVERIFY(until("count"_L1, 42) >= 0);
        QCOMPARE(ask("field.text"_L1), QJsonValue("typed"_L1));
        // A new item before the others.
        s->setText(file, QString(app).replace("    TextField {"_L1, "    Rectangle { width: 5; height: 5 }\n    TextField {"_L1));
        QTest::qWait(400);
        QCOMPARE(ask("field.text"_L1), QJsonValue("typed"_L1));
    }

    void pagesOnAStackStay()
    {
        const QString app = uR"(import QtQuick
import QtQuick.Controls.Basic
Item {
    property alias stack: stack
    property string mark: "one"
    width: 300; height: 300
    StackView { id: stack; anchors.fill: parent; initialItem: Item {} }
    Component { id: page; Rectangle { property string shade: "" + color; color: "#111111" } }
    function go() { stack.push(page); stack.push(page) }
}
)"_s;
        s->setText(file, app);
        s->show(file);
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        ask("go(); 1"_L1);
        QCOMPARE(ask("stack.depth"_L1), QJsonValue(3));
        s->setText(file, QString(app).replace("#111111"_L1, "#222222"_L1));
        QVERIFY(until("stack.currentItem.shade"_L1, "#222222"_L1) >= 0);
        QCOMPARE(ask("stack.depth"_L1), QJsonValue(3));
    }

    void editorSurvivesAHang()
    {
        s->ask("(function() { while (true) {} })()"_L1);
        QTest::qWait(300);
        QElapsedTimer t;
        t.start();
        s->show(file);
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        qInfo() << "running again after a hang in" << t.elapsed() << "ms";
        QCOMPARE(ask("shade"_L1), QJsonValue("#ff0000"_L1));
    }
};

QTEST_GUILESS_MAIN(tst_Preview)
#include "tst_preview.moc"
