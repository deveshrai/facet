// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.h"

#include <QElapsedTimer>
#include <QFileInfo>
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
        for (t.start(); t.elapsed() < most; QTest::qWait(3))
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
        QSignalSpy again(s.get(), &Session::loadedAgain);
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
        QCOMPARE(again.count(), 0);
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
    void editorSurvivesACrash()
    {
        s->crash();
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Stopped, 5000);
        QVERIFY(!s->problem().isEmpty());
        s->setText(file, with("#ff0000"_L1, "#00ff00"_L1));
        QTRY_COMPARE_WITH_TIMEOUT(s->state(), Session::Running, 15000);
        QCOMPARE(s->problem(), QString());
        QCOMPARE(ask("shade"_L1), QJsonValue("#00ff00"_L1));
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
