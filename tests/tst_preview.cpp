// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.h"

#include <QDir>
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
        for (t.start(); t.elapsed() < most && s->state() != Session::Stopped; QTest::qWait(3))
            if (ask(e) == v)
                return t.elapsed();
        qWarning() << e << "is" << ask(e) << "not" << v << "; problem:" << s->problem();
        return -1;
    }
    // What the page has said since it last began.
    QList<Message> said;
    void listen()
    {
        said.clear();
        connect(s.get(), &Session::said, this, [this](const QList<Message> &all) {
            for (const Message &m : all)
                if (const qsizetype i = Message::find(said, m); i >= 0)
                    said[i].times += m.times;
                else
                    said << m;
        });
        connect(s.get(), &Session::silent, this, [this] { said.clear(); });
    }
    static QStringList sorted(QStringList l) { l.sort(); return l; }
    QStringList texts() const
    {
        QStringList l;
        for (const Message &m : said)
            l << QFileInfo(m.file).fileName() + ':' + QString::number(m.line) + (m.wrong ? "! "_L1 : " "_L1) + m.text;
        return l;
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

    void messages()
    {
        listen();
        s->setText(file, with("    Text { id"_L1, uR"(    function go() { console.log("n", count, [1, 2]); console.warn("hm"); nothing.there = 1 }
    Component.onCompleted: console.info("new")
    Image { source: "no such.png" }
    Text { id)"_s));
        QTRY_COMPARE_WITH_TIMEOUT(sorted(texts()), QStringList({"Page.qml:10 new", "Page.qml:11! QML Image: Cannot open: no such.png"}), 5000);
        ask("Qt.callLater(go); 1"_L1);
        QTRY_COMPARE(texts().mid(2), QStringList({"Page.qml:9 n 0 [1,2]", "Page.qml:9! hm", "Page.qml:9! ReferenceError: nothing is not defined"}));
        QCOMPARE(said.last().file, file);
        ask("Qt.callLater(go); 1"_L1);
        QTRY_COMPARE(said.last().times, 2);
        QCOMPARE(said.size(), 5);
        // Text that can't be shown leaves them as they are, and the right one begins anew
        s->setText(file, with("color:"_L1, "colour:"_L1));
        QTRY_VERIFY(!s->problem().isEmpty());
        QCOMPARE(said.size(), 5);
        s->setText(file, page);
        QTRY_VERIFY(s->problem().isEmpty());
        QTRY_COMPARE(texts(), QStringList());
    }

    // The page before goes on until the new one has drawn something. What it says then isn't for the new one.
    void messagesOfThePageBefore()
    {
        const QString body = "import QtQuick\nWindow { visible: true; width: 200; height: 200\nFrameAnimation { running: true; onTriggered: { %1 } }\n}"_L1;
        listen();
        for (int i = 0; i < 6; ++i) {
            s->setText(file, body.arg("console.log(\"old\"); gone()"_L1));
            QTRY_VERIFY(texts().contains("Page.qml:3 old"_L1) && texts().contains("Page.qml:3! ReferenceError: gone is not defined"_L1));
            QTRY_VERIFY(said.last().times > 5); // one line, however often
            QCOMPARE(said.size(), 2);
            QSignalSpy begun(s.get(), &Session::silent);
            s->setText(file, body.arg("frameTime"_L1));
            QVERIFY(begun.wait(3000));
            QTest::qWait(600);
            QCOMPARE(texts(), QStringList());
        }
    }

    void manyMessages()
    {
        listen();
        s->setText(file, with("    Text { id"_L1, "    function go() { for (let i = 0; i < 200000; ++i) console.log(\"line\", i) }\n    Text { id"_L1));
        QTRY_VERIFY(ask("typeof go"_L1) == QJsonValue("function"_L1));
        QElapsedTimer t;
        t.start();
        ask("Qt.callLater(go); 1"_L1);
        QTRY_VERIFY_WITH_TIMEOUT(!said.isEmpty() && said.last().text == "line 199999"_L1, 20000);
        qInfo() << "200000 lines:" << t.elapsed() << "ms," << said.size() << "arrived";
        QCOMPARE(ask("count"_L1), QJsonValue(0));
    }

    void lastWordsBeforeACrash()
    {
        listen();
        s->setText(file, with("    Text { id"_L1, "    Timer { interval: 300; running: page.count === 1; onTriggered: { page.count = 2; console.log(\"now\"); console.log(\"and then\") } }\n    Text { id"_L1));
        QTRY_VERIFY(ask("count = 1; count"_L1) == QJsonValue(1));
        QTRY_COMPARE(texts().size(), 2);
        QSignalSpy back(s.get(), &Session::crashedAndBack);
        s->crash();
        QTRY_COMPARE_WITH_TIMEOUT(back.size(), 1, 15000);
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        QCOMPARE(texts().value(1), "Page.qml:9 and then"_L1);
        s->setText(file, page);
        QTRY_COMPARE(texts(), QStringList());
    }

    void requiredButNotThere()
    {
        listen();
        s->setText(file, with("    property int count: 0"_L1, "    property int count: 0\n    required property string title"_L1));
        QTRY_VERIFY2(texts().size() == 1 && texts().first().contains("title was not initialized"_L1), qPrintable(texts().join('\n'_L1)));
    }

    // What comes with Facet has nothing to complain about.
    void ownPages_data()
    {
        QTest::addColumn<QString>("path");
        const QDir root(FACET_SOURCE);
        for (const QString &d : QDir(root.filePath("samples"_L1)).entryList(QDir::Dirs | QDir::NoDotAndDotDot))
            for (const auto &name : {"Main.qml"_L1, "Hello.qml"_L1, "Example.qml"_L1, "qml/Preview.qml"_L1})
                if (const QString p = root.filePath("samples/"_L1 + d + '/' + name); QFile::exists(p) && (name.contains('/'_L1) || QFileInfo(p).dir().entryList({"*.h"_L1}).isEmpty())) // those are in tst_cpp
                    QTest::newRow(qPrintable(d + ' ' + name)) << p;
        QTest::newRow("Counter") << root.filePath("samples/Counter.qml"_L1);
        for (const QString &p : QDir(root.filePath("pages"_L1)).entryList({"*.qml"_L1}))
            QTest::newRow(qPrintable(p)) << root.filePath("pages/"_L1 + p);
    }
    void ownPages()
    {
        QFETCH(QString, path);
        QTemporaryDir copy; // some of them save things
        for (const QFileInfo &i : QFileInfo(path).dir().entryInfoList(QDir::Files))
            QFile::copy(i.filePath(), copy.filePath(i.fileName()));
        listen();
        s->show(copy.filePath(QFileInfo(path).fileName()));
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        QTest::qWait(700);
        QCOMPARE(s->problem(), QString());
        QCOMPARE(texts(), QStringList());
        s->setLook({900, 600}, Session::Dark);
        QTest::qWait(300);
        QCOMPARE(texts(), QStringList());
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

    void anotherFileInTheSameViewer()
    {
        const QString other = dir.filePath("Other.qml"_L1), broken = dir.filePath("Broken.qml"_L1), part = dir.filePath("Piece.qml"_L1);
        const auto write = [](const QString &p, const QByteArray &t) { QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(t); };
        write(other, "import QtQuick\nimport QtQuick.Controls.Basic\nApplicationWindow { property int count: 1; property string shade: \"other\" + p.n; visible: true; Piece { id: p } }\n");
        write(part, "import QtQuick\nItem { property int n: 1 }\n");
        write(broken, "import QtQuick\nItem { nothing: 1 }\n");
        ask("count = 5; count"_L1);
        const auto shows = [&](const QString &p, const QString &e, const QJsonValue &v) {
            QElapsedTimer t;
            t.start();
            s->show(p);
            const bool ok = until(e, v) >= 0;
            qInfo() << QFileInfo(p).fileName() << "after" << t.elapsed() << "ms";
            return ok;
        };
        QVERIFY(shows(other, "shade"_L1, "other1"_L1)); // item, then window
        QCOMPARE(ask("count"_L1), QJsonValue(1)); // the other one's 5 isn't its business
        s->show(broken);
        QTRY_VERIFY_WITH_TIMEOUT(!s->problem().isEmpty(), 3000);
        QVERIFY(shows(file, "shade"_L1, "#ff0000"_L1)); // back, after a message
        QCOMPARE(s->problem(), QString());
        QCOMPARE(ask("count"_L1), QJsonValue(0));
        // changed by another program, and not open here
        write(part, "import QtQuick\nItem { property int n: 2 }\n");
        QVERIFY(shows(other, "shade"_L1, "other2"_L1));
        write(part, "import QtQuick\nItem { property int n: 3 }\n");
        s->refresh();
        QVERIFY(until("shade"_L1, "other3"_L1) >= 0);
        // one that hangs is replaced
        QMetaObject::invokeMethod(s.get(), [this] { s->ask("(function() { while (true) {} })()"_L1); });
        QTest::qWait(200);
        s->show(file);
        QTest::qWait(3200);
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        QVERIFY(until("shade"_L1, "#ff0000"_L1) >= 0);
        for (const QString &p : {other, broken, part})
            QFile::remove(p);
    }

    void inlineComponents()
    {
        ask("count = 5; count"_L1);
        const auto page2 = [&](const QString &def, const QString &use) {
            return with("    Text {"_L1, "    property alias it: it\n    "_L1 + use + " { id: it }\n    "_L1 + def + "\n    Text {"_L1);
        };
        s->setText(file, page2("component One: Item { property int n: 1 }"_L1, "One"_L1)); // a first one
        QVERIFY(until("it.n"_L1, 1) >= 0);
        s->setText(file, page2("component One: Item { property int n: 2 }"_L1, "One"_L1)); // changed
        QVERIFY(until("it.n"_L1, 2) >= 0);
        s->setText(file, page2("component Two: Item { property int n: 3 }"_L1, "Two"_L1)); // another name
        QVERIFY(until("it.n"_L1, 3) >= 0);
        s->setText(file, page2("component Two: Item { property int n: 4 } component One: Two { z: 1 }"_L1, "One"_L1)); // both
        QVERIFY(until("it.n"_L1, 4) >= 0);
        s->setText(file, page); // none
        QVERIFY(until("typeof it"_L1, "undefined"_L1) >= 0);
        QCOMPARE(ask("count"_L1), QJsonValue(5));
        QCOMPARE(s->problem(), QString());
    }

    void newComponentWhileItRuns()
    {
        QCOMPARE(ask("count = 5; count"_L1), QJsonValue(5));
        const QString made = dir.filePath("Made.qml"_L1);
        s->setText(file, with("    Text {"_L1, "    property alias made: m\n    Made { id: m }\n    Text {"_L1));
        QTRY_VERIFY_WITH_TIMEOUT(!s->problem().isEmpty(), 3000); // not there yet
        QFile f(made);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("import QtQuick\nItem { property int n: 7 }\n");
        f.close();
        s->setText(file, with("    Text {"_L1, "    property alias made: m\n    Made { id: m; z: 1 }\n    Text {"_L1));
        QVERIFY(until("made.n"_L1, 7) >= 0);
        QCOMPARE(ask("count"_L1), QJsonValue(5));
        QFile::remove(made);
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

    void staysInSight() // while one window after the other takes its place
    {
        const QString app = "import QtQuick\nWindow { visible: true; width: 200; height: 200; property int n: 0 }\n"_L1;
        s->setText(file, app);
        s->show(file);
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        for (int i = 1; i <= 25; ++i) {
            s->setText(file, QString(app).replace("n: 0"_L1, "n: "_L1 + QString::number(i)));
            if (i % 3)
                QTest::qWait(i * 7 % 50);
        }
        QVERIFY(until("n"_L1, 25) >= 0);
        QTest::qWait(600);
        QVERIFY(!s->hidden());
        QCOMPARE(ask("visibility === Window.Windowed"_L1), QJsonValue(true));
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

    // Qt looks through the system's folders before the first https, and asked the editor about each file.
    void httpsDoesNotWait()
    {
        s->setText(file, with("Text {"_L1, "Component.onCompleted: { const r = new XMLHttpRequest(); r.open('GET', 'https://localhost:1/'); r.send(); count = 7 }\n    Text {"_L1));
        const qint64 ms = until("count"_L1, 7, 15000);
        qInfo() << "with https after" << ms << "ms";
        QVERIFY(ms >= 0 && ms < 2000);
    }

    void editorSurvivesAHang()
    {
        s->ask("(function() { while (true) {} })()"_L1);
        QTest::qWait(300);
        QElapsedTimer t;
        t.start();
        s->show(file, {}, true);
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        qInfo() << "running again after a hang in" << t.elapsed() << "ms";
        QCOMPARE(ask("shade"_L1), QJsonValue("#ff0000"_L1));
    }
};

QTEST_GUILESS_MAIN(tst_Preview)
#include "tst_preview.moc"
