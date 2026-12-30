// SPDX-License-Identifier: GPL-3.0-or-later
#include "workspace.h"

#include <QElapsedTimer>
#include <QProcess>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#ifdef Q_OS_UNIX
#include <signal.h>
#endif

using namespace Qt::StringLiterals;

// The whole editor, with keys and clicks, and the real preview beside it. With FACET_PICTURES set
// to a folder it leaves pictures of both there.
class tst_Editor : public QObject
{
    Q_OBJECT

    QTemporaryDir dir;
    std::unique_ptr<QQmlApplicationEngine> engine;
    QQuickWindow *window = nullptr;
    Workspace *work = nullptr;
    QQuickItem *text = nullptr;
    int freshOnes = 0;

    QString path(const QString &name) const { return QFileInfo(dir.path()).canonicalFilePath() + '/' + name; }
    void write(const QString &name, const QByteArray &t)
    {
        QFile f(path(name));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(t);
    }
    QByteArray read(const QString &name)
    {
        QFile f(path(name));
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    QString shown() const { return text->property("text").toString(); }
    void cursorTo(const QString &what, bool after = true)
    {
        const qsizetype at = shown().indexOf(what);
        QVERIFY2(at >= 0, qPrintable(what));
        text->setProperty("cursorPosition", int(at + (after ? what.size() : 0)));
    }
    void type(const QString &t)
    {
        for (QChar c : t)
            QTest::keyClick(window, c == '\n' ? Qt::Key_Return : Qt::Key(QKeySequence(c)[0].key()), Qt::NoModifier), void();
    }
    void put(const QString &t) // as typed, whatever the characters
    {
        for (QChar c : t) {
            QKeyEvent press(QEvent::KeyPress, 0, Qt::NoModifier, QString(c)), release(QEvent::KeyRelease, 0, Qt::NoModifier, QString(c));
            QCoreApplication::sendEvent(window, &press);
            QCoreApplication::sendEvent(window, &release);
        }
    }
    QJsonValue ask(const QString &e)
    {
        QSignalSpy spy(work->session(), &Session::answered);
        work->session()->ask(e);
        return work->running() && spy.wait(1000) ? spy.first().first().toJsonValue() : QJsonValue("(no answer)"_L1);
    }
    void picture(const QString &name)
    {
        const QString to = qEnvironmentVariable("FACET_PICTURES");
        if (to.isEmpty())
            return;
        QTest::qWait(400);
        QVERIFY(window->grabWindow().save(to + '/' + name + ".png"_L1));
        QSignalSpy spy(work->session(), &Session::answered);
        work->session()->picture(to + '/' + name + "-preview.png"_L1);
        spy.wait(3000);
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        qputenv("FACET_NO_TRASH", "1");
        QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/FacetTest"_L1).removeRecursively();
        QCoreApplication::setApplicationName("FacetTest");
        QCoreApplication::setOrganizationName("FacetTest");
        if (!qEnvironmentVariableIsSet("FACET_VIEWER"))
            qputenv("FACET_VIEWER", FACET_PROGRAM);
        QQuickStyle::setStyle("Basic");
        write("Main.qml"_L1, "import QtQuick\n\nRectangle {\n    id: page\n    property int count: 0\n    width: 390; height: 844\n    color: \"#204060\"\n\n    Badge {\n        anchors.centerIn: parent\n        label: \"Hello\"\n    }\n}\n");
        write("Badge.qml"_L1, "import QtQuick\n\nRectangle {\n    property alias label: t.text\n    width: 160; height: 60; radius: 30\n    color: \"#4fb8d8\"\n    Text { id: t; anchors.centerIn: parent; font.pixelSize: 24 }\n}\n");
        engine = std::make_unique<QQmlApplicationEngine>();
        engine->loadFromModule("Facet", "Main");
        QVERIFY(!engine->rootObjects().isEmpty());
        window = qobject_cast<QQuickWindow *>(engine->rootObjects().first());
        work = window->property("work").value<Workspace *>();
        text = window->property("editor").value<QQuickItem *>();
        QVERIFY(work && text);
        work->session()->testing = true;
        QVERIFY(QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(dir.path()))));
        QTRY_COMPARE_WITH_TIMEOUT(work->session()->state(), Session::Running, 15000);
        QVERIFY2(work->problem().isEmpty(), qPrintable(work->session()->problemFile() + work->problem() + work->previewed()));
        window->requestActivate();
        text->forceActiveFocus();
    }

    void opensTheFolder()
    {
        QCOMPARE(work->names(), QStringList({"Badge.qml", "Main.qml"}));
        QCOMPARE(work->current()->name(), "Main.qml"_L1);
        QCOMPARE(work->previewed(), path("Main.qml"_L1));
        picture("1-start"_L1);
    }

    void typingShowsInThePreview()
    {
        QCOMPARE(ask("count = 3; count"_L1), QJsonValue(3));
        cursorTo("#204060"_L1);
        for (int i = 0; i < 6; ++i)
            QTest::keyClick(window, Qt::Key_Backspace);
        put("7a2048"_L1);
        QVERIFY(work->current()->modified());
        QTRY_COMPARE_WITH_TIMEOUT(ask("\"\" + color"_L1), QJsonValue("#7a2048"_L1), 3000);
        QCOMPARE(ask("count"_L1), QJsonValue(3));
        QVERIFY(read("Main.qml"_L1).contains("#204060")); // not saved, and yet shown
        picture("2-changed"_L1);
    }

    void undoIsOffered() // found on Android: it stayed grey in the menu
    {
        // What the menu goes by: a binding, so the changes have to be announced too.
        QQmlComponent c(engine.get());
        c.setData("import QtQml\nQtObject { required property var work; property bool undo: work.current.canUndo; property bool redo: work.current.canRedo }", {});
        std::unique_ptr<QObject> menu(c.createWithInitialProperties({{"work", QVariant::fromValue(work)}}));
        QVERIFY2(menu.get(), qPrintable(c.errorString()));
        QVERIFY(menu->property("undo").toBool());
        QVERIFY(!menu->property("redo").toBool());
        while (menu->property("undo").toBool())
            QVERIFY(QMetaObject::invokeMethod(text, "undo"));
        QVERIFY(shown().contains("#204060"_L1));
        QVERIFY(menu->property("redo").toBool());
        while (menu->property("redo").toBool())
            QVERIFY(QMetaObject::invokeMethod(text, "redo"));
        QVERIFY(shown().contains("#7a2048"_L1));
        QVERIFY(menu->property("undo").toBool());
    }

    void otherFileSameUndo()
    {
        work->openName("Badge.qml"_L1);
        QCOMPARE(work->files().size(), 2);
        cursorTo("#4fb8d8"_L1);
        for (int i = 0; i < 6; ++i)
            QTest::keyClick(window, Qt::Key_Backspace);
        put("ffd166"_L1);
        QTRY_COMPARE_WITH_TIMEOUT(ask("\"\" + children[0].color"_L1), QJsonValue("#ffd166"_L1), 3000);
        QCOMPARE(ask("count"_L1), QJsonValue(3));
        picture("3-component"_L1);
        // Each file keeps its own text and undo history.
        work->show(work->files().at(0));
        QVERIFY(shown().contains("#7a2048"_L1));
        QMetaObject::invokeMethod(text, "undo");
        QVERIFY(!shown().contains("#7a2048"_L1));
        QMetaObject::invokeMethod(text, "redo");
        QVERIFY(shown().contains("#7a2048"_L1));
        work->show(work->files().at(1));
        QVERIFY(shown().contains("#ffd166"_L1));
    }

    void mistakes()
    {
        work->show(work->files().at(0));
        cursorTo("label: \"Hello\""_L1);
        put("\n"_L1);
        QMetaObject::invokeMethod(text, "insert", Q_ARG(int, text->property("cursorPosition").toInt()), Q_ARG(QString, "\n        lable: \"Oops\""_L1));
        QTRY_VERIFY_WITH_TIMEOUT(work->problemLine() > 0, 3000);
        QCOMPARE(work->problemName(), "Main.qml"_L1);
        picture("4-mistake"_L1);
        const int at = work->goToProblem();
        QVERIFY(shown().mid(at).startsWith("lable"_L1));
        while (shown().contains("lable"_L1) || shown().contains("\"Hello\"\n\n"_L1))
            QMetaObject::invokeMethod(text, "undo");
        QTRY_COMPARE_WITH_TIMEOUT(work->problem(), QString(), 3000);
        QCOMPARE(ask("count"_L1), QJsonValue(3));
    }

    void newLines()
    {
        cursorTo("    Badge {"_L1);
        QTest::keyClick(window, Qt::Key_Return);
        put("z: 5"_L1);
        QVERIFY2(shown().contains("    Badge {\n        z: 5\n"_L1), qPrintable(shown()));
        QTRY_COMPARE_WITH_TIMEOUT(ask("children[0].z"_L1), QJsonValue(5), 3000);
        // between braces
        cursorTo("        z: 5"_L1);
        QTest::keyClick(window, Qt::Key_Return);
        put("Item {}"_L1);
        QTest::keyClick(window, Qt::Key_Left);
        QTest::keyClick(window, Qt::Key_Return);
        put("x: 1"_L1);
        QVERIFY2(shown().contains("        Item {\n            x: 1\n        }\n"_L1), qPrintable(shown()));
    }

    void commentsAndIndents()
    {
        const QString before = shown();
        const int from = int(before.indexOf("        Item {"_L1)), to = int(before.indexOf("        }\n"_L1, from)) + 10;
        work->toggleComment(from, to);
        QVERIFY2(shown().contains("        // Item {\n        //     x: 1\n        // }\n"_L1), qPrintable(shown()));
        work->toggleComment(from, to + 9);
        QCOMPARE(shown(), before);
        work->indent(from, to, false);
        QVERIFY(shown().contains("            Item {\n                x: 1\n            }\n"_L1));
        work->indent(from, to + 12, true);
        QCOMPARE(shown(), before);
    }

    void finding()
    {
        const auto field = [this](const char *name) { return window->findChild<QQuickItem *>(QLatin1StringView(name)); };
        const auto said = [&] { return field("found")->property("text").toString(); };
        const auto selected = [this] { return text->property("selectionStart").toInt(); };
        const int first = int(shown().indexOf("parent"_L1));
        QCOMPARE(work->matches("PARENT"_L1, false, false).value(0).toInt(), first);
        QVERIFY(work->matches("PARENT"_L1, true, false).isEmpty());
        QVERIFY(work->matches("paren"_L1, false, true).isEmpty());
        QMetaObject::invokeMethod(window->findChild<QObject *>("finder"_L1), "show", Q_ARG(QVariant, true));
        text->setProperty("cursorPosition", 0);
        field("findWhat")->setProperty("text", u"e"_s);
        const QVariantList all = work->matches(u"e"_s, false, false);
        QMetaObject::invokeMethod(window, "findNext", Q_ARG(QVariant, false));
        QCOMPARE(selected(), all[0].toInt());
        QMetaObject::invokeMethod(window, "findNext", Q_ARG(QVariant, false));
        QCOMPARE(selected(), all[1].toInt());
        QCOMPARE(said(), "2 of %1"_L1.arg(QString::number(all.size())));
        QMetaObject::invokeMethod(window, "findNext", Q_ARG(QVariant, true));
        QMetaObject::invokeMethod(window, "findNext", Q_ARG(QVariant, true)); // around the beginning
        QCOMPARE(selected(), all.last().toInt());
        QMetaObject::invokeMethod(window, "findNext", Q_ARG(QVariant, false)); // and the end
        QCOMPARE(selected(), all[0].toInt());

        // Replacing: one, then the rest, and Undo
        const QString before = shown();
        field("findWhat")->setProperty("text", u"anchors"_s);
        field("replaceWith")->setProperty("text", u"$1\\n"_s); // as it is
        text->setProperty("cursorPosition", 0);
        QMetaObject::invokeMethod(window, "replaceOne"); // only finds it
        QCOMPARE(shown(), before);
        QMetaObject::invokeMethod(window, "replaceOne");
        QCOMPARE(shown(), QString(before).replace(before.indexOf("anchors"_L1), 7, u"$1\\n"_s));
        QMetaObject::invokeMethod(text, "undo");
        QCOMPARE(shown(), before);
        QMetaObject::invokeMethod(window, "replaceAll");
        QCOMPARE(shown(), QString(before).replace("anchors"_L1, "$1\\n"_L1));
        QMetaObject::invokeMethod(text, "undo");
        QCOMPARE(shown(), before);
        field("findWhat")->setProperty("text", u"nowhere"_s);
        QMetaObject::invokeMethod(window, "findNext", Q_ARG(QVariant, false));
        QCOMPARE(said(), "Not found"_L1);
        QMetaObject::invokeMethod(window->findChild<QObject *>("finder"_L1), "hide");
    }

    void saving()
    {
        QVERIFY(work->modified());
        QVERIFY(work->saveAll());
        QVERIFY(!work->modified());
        QCOMPARE(QString::fromUtf8(read("Main.qml"_L1)), shown());
        QVERIFY(read("Badge.qml"_L1).contains("#ffd166"));
    }

    void changedByAnotherProgram()
    {
        QByteArray t = read("Main.qml"_L1);
        write("Main.qml"_L1, t.replace("#7a2048", "#0a5c36"));
        QTRY_VERIFY_WITH_TIMEOUT(shown().contains("#0a5c36"_L1), 5000);
        QTRY_COMPARE_WITH_TIMEOUT(ask("\"\" + color"_L1), QJsonValue("#0a5c36"_L1), 3000);
        QVERIFY(!work->modified());
    }

    void closingAFileDropsItsChanges()
    {
        work->openName("Badge.qml"_L1);
        cursorTo("#ffd166"_L1);
        for (int i = 0; i < 6; ++i)
            QTest::keyClick(window, Qt::Key_Backspace);
        put("ffffff"_L1);
        QTRY_COMPARE_WITH_TIMEOUT(ask("\"\" + children[0].color"_L1), QJsonValue("#ffffff"_L1), 3000);
        work->close(work->current());
        QCOMPARE(work->files().size(), 1);
        QCOMPARE(work->current()->name(), "Main.qml"_L1);
        QTRY_COMPARE_WITH_TIMEOUT(ask("\"\" + children[0].color"_L1), QJsonValue("#ffd166"_L1), 3000);
    }

    void aBrokenFileLeftBehind_data()
    {
        QTest::addColumn<int>("wait");
        QTest::newRow("at once") << 0;
        QTest::newRow("while it starts") << 60;
        QTest::newRow("when it's there") << 900;
    }
    void aBrokenFileLeftBehind()
    {
        QFETCH(int, wait);
        QTemporaryDir other;
        QFile f(other.filePath("Bad.qml"_L1));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("\n  lable: \"Oops\"\nimport QtQuick\nItem {}\n");
        f.close();
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(other.path())));
        QTest::qWait(wait);
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(dir.path())));
        QTest::qWait(700);
        QTRY_COMPARE_WITH_TIMEOUT(work->session()->state(), Session::Running, 15000);
        QVERIFY2(work->problem().isEmpty(), qPrintable(work->session()->problemFile() + ' ' + work->problem()));
        QCOMPARE(work->files().size(), 1);
        QCOMPARE(ask("\"\" + color"_L1), QJsonValue("#0a5c36"_L1));
    }

    void filesComeBackAsTheyWere_data()
    {
        QTest::addColumn<QByteArray>("bytes");
        QTest::newRow("windows lines") << QByteArray("import QtQuick\r\nItem {\r\n}\r\n");
        QTest::newRow("no last line") << QByteArray("import QtQuick\nItem {}");
        QTest::newRow("empty") << QByteArray();
        QTest::newRow("hard space") << QByteArray("import QtQuick\nText { text: \"5\xc2\xa0km\" }\n");
        QTest::newRow("line separator") << QByteArray("import QtQuick\nText { text: \"a\xe2\x80\xa8" "b\" }\n");
        QTest::newRow("byte order mark") << QByteArray("\xef\xbb\xbfimport QtQuick\nItem {}\n");
        QTest::newRow("emoji and tabs") << QByteArray("import QtQuick\n\tText { text: \"\xf0\x9f\x98\x80\t\xe2\x82\xac\" }\n");
    }
    void filesComeBackAsTheyWere()
    {
        QFETCH(QByteArray, bytes);
        write("Bytes.qml"_L1, bytes);
        work->openName("Bytes.qml"_L1);
        QVERIFY(!work->current()->modified());
        text->setProperty("cursorPosition", 0);
        put("//"_L1);
        QVERIFY(work->save(work->current()));
        const bool mark = bytes.startsWith("\xef\xbb\xbf");
        QCOMPARE(read("Bytes.qml"_L1), mark ? bytes.first(3) + "//" + bytes.sliced(3) : "//" + bytes);
        work->close(work->current());
        QFile::remove(path("Bytes.qml"_L1));
    }

    void notText()
    {
        write("Latin.qml"_L1, "import QtQuick\nText { text: \"caf\xe9\" }\n");
        const qsizetype before = work->files().size();
        work->openName("Latin.qml"_L1); // saving it would ruin the é, so it isn't opened
        QCOMPARE(work->files().size(), before);
        QVERIFY(!work->problem().isEmpty());
        QFile::remove(path("Latin.qml"_L1));
        work->openName("Main.qml"_L1);
        QVERIFY(work->problem().isEmpty());
    }

    void oddNames()
    {
        for (const QString &n : {"With space.qml"_L1.toString(), u"Ünï #1 100%.qml"_s}) {
            write(n, "import QtQuick\nRectangle { property string me: \"odd\"; width: 50; height: 50 }\n");
            QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(path(n))));
            QTRY_COMPARE_WITH_TIMEOUT(work->session()->state(), Session::Running, 15000);
            QVERIFY2(work->problem().isEmpty(), qPrintable(work->problem()));
            QTRY_COMPARE_WITH_TIMEOUT(ask("me"_L1), QJsonValue("odd"_L1), 3000);
            QString t = shown();
            text->setProperty("cursorPosition", int(t.indexOf("odd"_L1)));
            put("very "_L1);
            QTRY_COMPARE_WITH_TIMEOUT(ask("me"_L1), QJsonValue("very odd"_L1), 3000);
            work->close(work->current());
            QFile::remove(path(n));
        }
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(dir.path())));
        QTRY_COMPARE_WITH_TIMEOUT(work->session()->state(), Session::Running, 15000);
    }

    void changedHereAndThere()
    {
        // Saved by another program while there are changes here: neither may be lost unasked.
        work->openName("Badge.qml"_L1);
        const QByteArray was = read("Badge.qml"_L1);
        text->setProperty("cursorPosition", 0);
        put("// mine\n"_L1);
        write("Badge.qml"_L1, "// theirs\n" + was);
        QTest::qWait(500);
        QVERIFY(shown().startsWith("// mine"_L1));
        QVERIFY(!work->save(work->current()));
        QVERIFY(read("Badge.qml"_L1).startsWith("// theirs"));
        QVERIFY(!work->problem().isEmpty());
        QVERIFY(work->save(work->current())); // the second time means it
        QVERIFY(read("Badge.qml"_L1).startsWith("// mine"));
        write("Badge.qml"_L1, was);
        QTRY_VERIFY_WITH_TIMEOUT(!shown().contains("mine"_L1), 5000);
    }

    void deletedOnDisk()
    {
        write("Gone.qml"_L1, "import QtQuick\nItem {}\n");
        QTRY_VERIFY_WITH_TIMEOUT(work->names().contains("Gone.qml"_L1), 5000);
        work->openName("Gone.qml"_L1);
        QFile::remove(path("Gone.qml"_L1));
        QTRY_VERIFY_WITH_TIMEOUT(!work->names().contains("Gone.qml"_L1), 5000);
        QVERIFY(shown().contains("Item {}"_L1));
        QTRY_VERIFY(work->current()->modified()); // it's only here now
        QVERIFY(work->save(work->current()));
        QVERIFY(!read("Gone.qml"_L1).isEmpty());
        work->close(work->current());
        QFile::remove(path("Gone.qml"_L1));
    }

    void androidAddresses_data()
    {
        QTest::addColumn<QString>("url");
        QTest::addColumn<QString>("path");
        const QString p = "content://com.android.externalstorage.documents/"_L1;
        QTest::newRow("folder") << p + "tree/primary%3ADocuments%2Fmy%20app"_L1 << "/storage/emulated/0/Documents/my app";
        QTest::newRow("whole storage") << p + "tree/primary%3A"_L1 << "/storage/emulated/0";
        QTest::newRow("file") << p + "document/primary%3ADownload%2FMain.qml"_L1 << "/storage/emulated/0/Download/Main.qml";
        QTest::newRow("file in a folder") << p + "tree/primary%3ADoc/document/primary%3ADoc%2F%C3%9C%23.qml"_L1 << u"/storage/emulated/0/Doc/Ü#.qml"_s;
        QTest::newRow("card") << p + "tree/1A2B-3C4D%3Aqml"_L1 << "/storage/1A2B-3C4D/qml";
        QTest::newRow("downloads list") << "content://com.android.providers.downloads.documents/document/msf%3A33" << "";
        QTest::newRow("cloud") << "content://com.google.android.apps.docs.storage/document/acc%3D1" << "";
    }
    void androidAddresses()
    {
        QFETCH(QString, url);
        QFETCH(QString, path);
        QCOMPARE(Workspace::sharedPath(QUrl(url)), path);
    }

    void thePreviewIsClosed_data()
    {
        QTest::addColumn<QByteArray>("root");
        QTest::newRow("window") << QByteArray("ApplicationWindow { visible: true; ");
        QTest::newRow("item") << QByteArray("Rectangle { ");
    }
    void thePreviewIsClosed() // by hand; found on Android, where Back does it
    {
        QFETCH(QByteArray, root);
        write("Closing.qml"_L1, "import QtQuick\nimport QtQuick.Controls.Basic\n" + root + "width: 200; height: 200 }\n");
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(path("Closing.qml"_L1))));
        QTRY_COMPARE_WITH_TIMEOUT(work->session()->state(), Session::Running, 15000);
        QTest::qWait(300);
        for (int changed = 0; changed < 2; ++changed) { // also after a change, when it's another window
            work->session()->setText(path("Closing.qml"_L1), QString::fromUtf8("import QtQuick\nimport QtQuick.Controls.Basic\n" + root + "width: 210; height: 200 }\n"));
            QTest::qWait(500);
        }
        work->session()->closeWindow();
        QTRY_COMPARE_WITH_TIMEOUT(work->session()->state(), Session::Stopped, 3000);
        QVERIFY(work->problem().isEmpty());
        work->close(work->current());
        QFile::remove(path("Closing.qml"_L1));
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(dir.path())));
        QTRY_COMPARE_WITH_TIMEOUT(work->session()->state(), Session::Running, 15000);
    }

    void theAppQuits()
    {
        ask("Qt.quit(); 1"_L1);
        QTRY_COMPARE_WITH_TIMEOUT(work->session()->state(), Session::Stopped, 3000);
        QVERIFY(work->problem().isEmpty());
        QMetaObject::invokeMethod(window, "preview", Q_ARG(QVariant, QVariant()));
        QTRY_COMPARE_WITH_TIMEOUT(work->session()->state(), Session::Running, 15000);
    }

    void longFile()
    {
        QByteArray t = "import QtQuick\nItem {\n    property int n: 1\n";
        for (int i = 0; i < 4000; ++i)
            t += "    property real p" + QByteArray::number(i) + ": Math.sin(" + QByteArray::number(i) + ") * 2 // a line\n";
        write("Long.qml"_L1, t + "}\n");
        QElapsedTimer time;
        time.start();
        work->openName("Long.qml"_L1);
        window->grabWindow();
        qInfo() << "4000 lines open in" << time.restart() << "ms";
        QVERIFY(time.elapsed() < 3000);
        cursorTo("n: 1"_L1);
        time.restart();
        put("234"_L1);
        for (int i = 0; i < qEnvironmentVariableIntValue("FACET_KEYS"); ++i)
            put("5"_L1);
        window->grabWindow();
        qInfo() << "three keys in" << time.elapsed() << "ms";
        QVERIFY(time.elapsed() < 1500); // with the picture
        work->close(work->current());
        QFile::remove(path("Long.qml"_L1));
    }

    // Real apps, from their sources: FACET_APPS has their folders, separated by colons.
    void realApps()
    {
        const QStringList apps = qEnvironmentVariable("FACET_APPS").split(':', Qt::SkipEmptyParts);
        if (apps.isEmpty())
            QSKIP("FACET_APPS isn't set");
        for (const QString &a : apps) {
            QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(a)));
            QTest::qWait(2500);
            const bool up = ask("1"_L1) == QJsonValue(1);
            qInfo().noquote() << QFileInfo(a).fileName() << (up ? "shows" : "doesn't show") << work->problemName() << work->problem();
            picture("app-"_L1 + QFileInfo(a).fileName());
        }
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(dir.path())));
    }

    QObject *list() const { return window->findChild<QObject *>("suggestions"_L1); }
    QStringList offered() const
    {
        QStringList n;
        if (list() && list()->property("visible").toBool())
            for (const QVariant &o : list()->property("offers").toList())
                n << o.toMap()["name"_L1].toString();
        return n;
    }
    void fresh(const QString &body)
    {
        const QString name = QString("Fresh%1.qml"_L1).arg(++freshOnes);
        write(name, "import QtQuick\n\nRectangle {\n    id: page\n    width: 300; height: 300\n"_ba + body.toUtf8() + "}\n"_ba);
        QVERIFY(QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(path(name)))));
        QTRY_COMPARE(work->current()->name(), name);
        for (File *f : work->files()) // with what the test before has left
            if (f != work->current())
                work->close(f);
        text->forceActiveFocus();
    }

    void suggestions()
    {
        fresh("    \n"_L1);
        cursorTo("height: 300\n    "_L1);
        put("Te"_L1);
        QTRY_COMPARE(offered().value(0), "Text"_L1);
        picture("s-1-type"_L1);
        QTest::keyClick(window, Qt::Key_Return); // takes it, and the cursor is inside
        QVERIFY2(shown().contains("    Text {\n        \n    }\n}"_L1), qPrintable(shown()));
        put("anch"_L1);
        QTRY_COMPARE(offered().value(0), "anchors"_L1);
        QTest::keyClick(window, Qt::Key_Tab);
        QTRY_COMPARE(offered().value(0), "fill"_L1); // goes on after the dot
        picture("s-2-group"_L1);
        QTest::keyClick(window, Qt::Key_Down);
        QTest::keyClick(window, Qt::Key_Return);
        QVERIFY(shown().contains("        anchors.centerIn: \n"_L1));
        put("pa"_L1);
        QTRY_COMPARE(offered().value(0), "parent"_L1);
        QTest::keyClick(window, Qt::Key_Return);
        QTest::qWait(100);
        QTest::keyClick(window, Qt::Key_Return); // there's nothing more to take: a new line
        QVERIFY2(shown().contains("        anchors.centerIn: parent\n        \n"_L1), qPrintable(shown()));
        put("text: \"hi\""_L1);
        QTest::qWait(100);
        QCOMPARE(offered(), QStringList());
        QTest::keyClick(window, Qt::Key_Return);
        put("horizontalAlignment: "_L1);
        QTRY_COMPARE(offered().value(0), "Text.AlignLeft"_L1);
        picture("s-3-values"_L1);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_COMPARE(offered(), QStringList());
        // Return doesn't take what nobody has chosen
        QTest::keyClick(window, Qt::Key_Backspace);
        put(" "_L1);
        QTRY_VERIFY(!offered().isEmpty());
        QTest::keyClick(window, Qt::Key_Return);
        QVERIFY(shown().contains("horizontalAlignment: \n"_L1));
        QTRY_COMPARE(offered(), QStringList());
        // Going elsewhere closes it
        put("wi"_L1);
        QTRY_COMPARE(offered().value(0), "width"_L1);
        QTest::keyClick(window, Qt::Key_Left);
        QTRY_COMPARE(offered(), QStringList());
        // One step back is one step
        const QString before = shown();
        cursorTo("    wi"_L1);
        QMetaObject::invokeMethod(list(), "suggest", Q_ARG(QVariant, true)); // Ctrl+Space
        QTRY_VERIFY(!offered().isEmpty());
        QTest::keyClick(window, Qt::Key_Return);
        QVERIFY(shown() != before);
        QMetaObject::invokeMethod(text, "undo");
        QCOMPARE(shown(), before);
    }

    // What is drawn is what a window drawn from nothing shows, also when typing goes on at once after
    // another file was opened. Qt left the old file's text below the new one's.
    void drawnAfresh_data()
    {
        QTest::addColumn<int>("wait");
        QTest::newRow("at once") << 0;
        QTest::newRow("after a frame") << 100;
    }
    void drawnAfresh()
    {
        QFETCH(int, wait);
        QTest::keyClick(window, Qt::Key_Escape);
        fresh(QString("    // a long line of another file, over all of the width\n"_L1).repeated(12));
        QTest::qWait(300);
        fresh("    \n"_L1);
        if (wait)
            QTest::qWait(wait);
        cursorTo("height: 300\n    "_L1);
        put("x"_L1);
        QTest::qWait(300);
        QTest::keyClick(window, Qt::Key_Escape);
        const auto shot = [&] {
            QTest::qWait(100);
            const QRectF r = text->mapRectToScene(QRectF(60, 160, 500, 160)); // below its last line
            const qreal k = window->effectiveDevicePixelRatio();
            return window->grabWindow().copy(QRectF(r.topLeft() * k, r.size() * k).toRect());
        };
        const QImage i = shot();
        const QColor paper = i.pixelColor(i.width() - 2, i.height() - 2);
        int other = 0;
        for (int y = 0; y < i.height(); y += 2)
            for (int x = 0; x < i.width(); x += 2)
                other += i.pixelColor(x, y) != paper;
        if (const QString to = qEnvironmentVariable("FACET_PICTURES"); !to.isEmpty())
            window->grabWindow().save(to + "/drawn-"_L1 + QTest::currentDataTag() + ".png"_L1);
        QCOMPARE(other, 0);
    }

    void suggestsWithAnImport()
    {
        fresh("    \n"_L1);
        cursorTo("height: 300\n    "_L1);
        put("Slid"_L1);
        QTRY_COMPARE(offered().value(0), "Slider"_L1);
        QTest::keyClick(window, Qt::Key_Return);
        QVERIFY2(shown().startsWith("import QtQuick\nimport QtQuick.Controls\n\nRectangle {"_L1), qPrintable(shown()));
        put("value: 0.5"_L1); // where the cursor is
        QVERIFY2(shown().contains("    Slider {\n        value: 0.5\n    }"_L1), qPrintable(shown()));
        QTRY_VERIFY2(work->problem().isEmpty(), qPrintable(work->problem() + work->problemName()));
    }

    void byMouse()
    {
        fresh("    \n"_L1);
        cursorTo("height: 300\n    "_L1);
        put("Rec"_L1);
        QTRY_COMPARE(offered().value(0), "Rectangle"_L1);
        auto *content = list()->property("contentItem").value<QQuickItem *>();
        QTest::mouseClick(window, Qt::LeftButton, {}, content->mapToScene({60, 12}).toPoint());
        QTRY_VERIFY2(shown().contains("    Rectangle {\n        \n    }"_L1), qPrintable(shown()));
        QVERIFY(text->hasActiveFocus());
        put("co"_L1); // goes on inside it
        QVERIFY(shown().contains("        co\n"_L1));
        QTRY_COMPARE(offered().value(0), "color"_L1);
        // Elsewhere in the text: closed, and the cursor is there
        QTest::mouseClick(window, Qt::LeftButton, {}, text->mapToScene({300, 15}).toPoint());
        QTRY_COMPARE(offered(), QStringList());
        QVERIFY(text->property("cursorPosition").toInt() <= 14);
    }

    void atTheEdges() // the list stays in the window
    {
        QString lines;
        for (int i = 0; i < 60; ++i)
            lines += QString("    property int a%1: %1 // %2\n"_L1).arg(i).arg(QString(90, u'x'));
        fresh(lines + "    \n"_L1);
        cursorTo("a59: 59 // "_L1 + QString(90, u'x') + "\n    "_L1);
        put("w"_L1);
        QTRY_VERIFY(!offered().isEmpty());
        picture("s-4-below"_L1);
        auto *area = list()->property("parent").value<QQuickItem *>();
        QVERIFY(list()->property("y").toReal() >= 0 && list()->property("x").toReal() >= 0);
        QVERIFY(list()->property("y").toReal() + list()->property("height").toReal() <= area->height());
        QTest::keyClick(window, Qt::Key_Escape);
    }

    void toolbox()
    {
        fresh(""_L1);
        cursorTo("height: 300"_L1);
        QMetaObject::invokeMethod(window, "openTools");
        QTest::qWait(200);
        picture("t-1-toolbox"_L1);
        const auto insert = [this](const QString &name) {
            for (const QVariant &t : work->toolbox())
                if (t.toMap()["name"_L1] == name)
                    QMetaObject::invokeMethod(window, "insertTool", Q_ARG(QVariant, t.toMap()["index"_L1]));
        };
        insert(u"Button"_s);
        insert(u"Slider"_s); // below the first
        QVERIFY2(shown().contains("height: 300\n    Button {"_L1) && shown().indexOf("Slider {"_L1) > shown().indexOf("Button {"_L1), qPrintable(shown()));
        QTRY_VERIFY2_WITH_TIMEOUT(work->running() && work->problem().isEmpty(), qPrintable(work->problem() + work->problemName()), 5000);
        QTRY_COMPARE(ask("page.children.length"_L1), QJsonValue(2));
        picture("t-2-inserted"_L1);
        QMetaObject::invokeMethod(text, "undo");
        QVERIFY(!shown().contains("Slider"_L1) && shown().contains("Button"_L1)); // all of one at once
    }

    void icons()
    {
        auto *icons = engine->singletonInstance<QObject *>("Facet", "Icons");
        QVERIFY(icons);
        const QVariantMap paths = icons->property("paths").value<QJSValue>().toVariant().toMap();
        QSet<QString> seen;
        seen << "== C++"_L1; // the group of ownTools()
        for (const QVariant &v : work->toolbox()) {
            const QVariantMap t = v.toMap();
            for (const QString &name : {t["name"_L1].toString(), "== "_L1 + t["group"_L1].toString()}) {
                QVERIFY2(paths.contains(name), qPrintable("No picture for "_L1 + name));
                const QStringList p = paths[name].toStringList();
                QCOMPARE(p.size(), 2);
                QVERIFY2(!p.join(QString()).isEmpty() && !p.join(QString()).contains("NaN"_L1), qPrintable(name));
                seen << name;
            }
        }
        QStringList all;
        for (const QString &name : std::as_const(seen))
            all << paths[name].toStringList().join('|'_L1);
        QCOMPARE(QSet<QString>(all.cbegin(), all.cend()).size(), all.size()); // each its own
        // Every line of every menu has one, too
        const QVariantMap menu = icons->property("menu").value<QJSValue>().toVariant().toMap();
        QSet<QString> used;
        int lines = 0;
        for (QObject *o : window->findChildren<QObject *>()) {
            if (!o->inherits("QQuickMenuItem") || !o->property("tint").isValid())
                continue;
            ++lines;
            const QStringList p = o->property("paths").value<QJSValue>().toVariant().toStringList();
            QVERIFY2(p.size() == 2 && !p.join(QString()).isEmpty(), qPrintable("No picture for "_L1 + o->property("text").toString()));
            used << p.join('|'_L1);
        }
        QVERIFY(lines > 60);
        for (auto i = menu.cbegin(); i != menu.cend(); ++i)
            QVERIFY2(!i.value().toStringList().join(QString()).contains("NaN"_L1), qPrintable(i.key()));
        for (auto i = paths.cbegin(); i != paths.cend(); ++i)
            QVERIFY2(seen.contains(i.key()) || i.key() == "Item"_L1 || i.key().startsWith('.'_L1) || i.key().startsWith("folder"_L1), qPrintable(i.key()));
    }

    void folders()
    {
        const auto row = [this](const QString &t) {
            QList<QQuickItem *> all{window->contentItem()};
            for (qsizetype i = 0; i < all.size(); ++i) {
                if (all[i]->isVisible() && all[i]->inherits("QQuickAbstractButton") && all[i]->property("text").toString() == t && all[i]->mapToScene({}).x() < 220)
                    return all[i];
                all += all[i]->childItems();
            }
            return static_cast<QQuickItem *>(nullptr);
        };
        const auto click = [&](const QString &t) {
            QQuickItem *i = row(t);
            QVERIFY(i);
            QTest::mouseClick(window, Qt::LeftButton, {}, i->mapToScene({i->width() / 2, i->height() / 2}).toPoint());
        };
        QVERIFY(QDir(dir.path()).mkpath("pages/parts"_L1));
        write("pages/One.qml"_L1, "import QtQuick\n\nItem {}\n");
        write("pages/parts/Knob.qml"_L1, "import QtQuick\n\nItem {}\n");
        write("pages/parts/sums.js"_L1, "function add(a, b) { return a + b }\n");
        work->refresh();
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(path("pages/One.qml"_L1))));
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(dir.path())));
        click(u"Files"_s);
        QTRY_VERIFY(row(u"pages"_s) && row(u"parts"_s) && row(u"Knob.qml"_s) && row(u"sums.js"_s));
        picture("i-1-folders"_L1);
        click(u"parts"_s);
        QTRY_VERIFY(!row(u"Knob.qml"_s) && row(u"One.qml"_s));
        click(u"pages"_s);
        QTRY_VERIFY(!row(u"parts"_s) && !row(u"One.qml"_s));
        click(u"pages"_s);
        QTRY_VERIFY(row(u"parts"_s) && !row(u"Knob.qml"_s)); // as it was left
        click(u"parts"_s);
        QTRY_VERIFY(row(u"Knob.qml"_s));
        click(u"Knob.qml"_s);
        QTRY_COMPARE(work->current()->path(), path("pages/parts/Knob.qml"_L1));
    }

    // A button, a line of a menu, or anything else with that text, the last one of those that show.
    QQuickItem *with(const QString &t) const
    {
        QQuickItem *found = nullptr;
        QList<QQuickItem *> all{window->contentItem()->parentItem() ? window->contentItem()->parentItem() : window->contentItem()};
        all << window->contentItem();
        for (qsizetype i = 0; i < all.size(); ++i) {
            if (all[i]->isVisible() && all[i]->height() > 0 && all[i]->inherits("QQuickAbstractButton") && all[i]->property("text").toString() == t)
                found = all[i];
            all += all[i]->childItems();
        }
        return found;
    }
    void click(QQuickItem *i, Qt::MouseButton b = Qt::LeftButton)
    {
        QVERIFY(i);
        QTest::mouseClick(window, b, {}, i->mapToScene({i->width() / 2, i->height() / 2}).toPoint());
        QTest::qWait(250);
    }
    void clickInText(const QString &word, Qt::MouseButton b)
    {
        QRectF r;
        QMetaObject::invokeMethod(text, "positionToRectangle", Q_RETURN_ARG(QRectF, r), Q_ARG(int, int(shown().indexOf(word)) + 1));
        QTest::mouseClick(window, b, {}, text->mapToScene(r.center()).toPoint());
        QTest::qWait(250);
    }

    void menus()
    {
        write("Menus.qml"_L1, "import QtQuick\n\nRectangle {\n    id: page\n    property int total: 0\n    width: 300; height: 300\n    color: \"#204060\"\n    Card { note: \"x\" }\n"
                              "    Text { text: page.total }\n}\n");
        write("Card.qml"_L1, "import QtQuick\n\nItem {\n    property string note\n}\n");
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(path("Menus.qml"_L1))));
        QTRY_COMPARE(work->current()->name(), "Menus.qml"_L1);
        QTest::qWait(300);
        const QString before = shown();
        QObject *menu = window->findChild<QObject *>("editMenu"_L1);
        QVERIFY(menu);

        clickInText(u"total }"_s, Qt::RightButton);
        QTRY_VERIFY(menu->property("opened").toBool());
        picture("k-1-menu"_L1);
        QVERIFY(with(u"Go to “total”"_s) && with(u"Rename “total”…"_s) && with(u"Put Text into"_s) && with(u"Help on Text"_s));
        QVERIFY(!with(u"Change Color…"_s));
        QVERIFY(!with(u"Copy"_s)->isEnabled());
        picture("k-1-menu"_L1);
        click(with(u"Go to “total”"_s));
        QTRY_VERIFY(!menu->property("visible").toBool());
        QCOMPARE(text->property("cursorPosition").toInt(), shown().indexOf("total: 0"_L1));

        // What is selected stays, if the click is in it
        const int from = int(shown().indexOf("Card"_L1));
        QMetaObject::invokeMethod(text, "select", Q_ARG(int, from), Q_ARG(int, from + 4));
        clickInText(u"Card"_s, Qt::RightButton);
        QTRY_VERIFY(menu->property("opened").toBool());
        QCOMPARE(text->property("selectedText").toString(), "Card"_L1);
        QVERIFY(with(u"Copy"_s)->isEnabled());
        click(with(u"Go to “Card”"_s));
        QTRY_COMPARE(work->current()->name(), "Card.qml"_L1);
        work->openName("Menus.qml"_L1);

        clickInText(u"204060"_s, Qt::RightButton);
        QTRY_VERIFY(with(u"Change Color…"_s));
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!menu->property("visible").toBool());
        QCOMPARE(work->at(int(shown().indexOf("204060"_L1)))["color"_L1].value<QColor>(), QColor("#204060"_L1));

        // Into another object, from the submenu
        clickInText(u"Text {"_s, Qt::RightButton);
        QTRY_VERIFY(with(u"Put Text into"_s));
        click(with(u"Put Text into"_s));
        QTRY_VERIFY(with(u"ColumnLayout"_s));
        QTest::qWait(300);
        picture("k-2-submenu"_L1);
        click(with(u"ColumnLayout"_s));
        QTRY_VERIFY(shown().contains("import QtQuick.Layouts\n"_L1) && shown().contains("    ColumnLayout {\n        Text { text: page.total }\n    }\n"_L1));
        QMetaObject::invokeMethod(text, "undo");
        QCOMPARE(shown(), before);
        // and is drawn like that: the same as after opening it again
        QTest::qWait(300);
        text->setProperty("cursorPosition", 0);
        const auto drawn = [this] { QTest::qWait(200); return window->grabWindow().copy(QRect(260, 90, 400, 250)); };
        text->setProperty("cursorVisible", false);
        const QImage undone = drawn();
        work->openName("Card.qml"_L1);
        work->openName("Menus.qml"_L1);
        text->setProperty("cursorPosition", 0);
        text->setProperty("cursorVisible", false);
        QCOMPARE(undone, drawn());

        // Renaming asks for the name
        clickInText(u"total }"_s, Qt::RightButton);
        QTRY_VERIFY(with(u"Rename “total”…"_s));
        click(with(u"Rename “total”…"_s));
        QQuickItem *field = nullptr;
        QTRY_VERIFY((field = window->findChild<QQuickItem *>("askField"_L1)) && field->isVisible());
        QTRY_VERIFY(field->hasActiveFocus());
        picture("k-3-rename"_L1);
        field->setProperty("text", u"page"_s);
        click(with(u"Rename"_s));
        QVERIFY(field->isVisible()); // there's a page already
        field->setProperty("text", u"sum"_s);
        click(with(u"Rename"_s));
        QTRY_VERIFY(!field->isVisible());
        QCOMPARE(shown(), QString(before).replace("total"_L1, "sum"_L1));
        QMetaObject::invokeMethod(text, "undo");

        // By the keys
        cursorTo("width: 300"_L1);
        QMetaObject::invokeMethod(window, "askForLine");
        QTRY_VERIFY(field->isVisible());
        field->setProperty("text", u"99"_s);
        click(with(u"Go"_s));
        QVERIFY(field->isVisible());
        field->setProperty("text", u"3"_s);
        click(with(u"Go"_s));
        QTRY_COMPARE(text->property("cursorPosition").toInt(), shown().indexOf("Rectangle"_L1));

        // Files
        click(with(u"Files"_s));
        click(with(u"Card.qml"_s), Qt::RightButton);
        QTRY_VERIFY(with(u"Duplicate…"_s));
        picture("k-4-file"_L1);
        click(with(u"Duplicate…"_s));
        QTRY_VERIFY(field->isVisible());
        QCOMPARE(field->property("text").toString(), "Card2.qml"_L1);
        click(with(u"Duplicate"_s));
        QTRY_VERIFY(work->names().contains("Card2.qml"_L1));
        QCOMPARE(work->current()->name(), "Card2.qml"_L1);
        QVERIFY(work->removeFile("Card2.qml"_L1).isEmpty());

        QMetaObject::invokeMethod(window->findChild<QObject *>("searchAll"_L1), "show", Q_ARG(QVariant, u"note"_s));
        QTest::qWait(300);
        picture("k-5-search"_L1);
        QMetaObject::invokeMethod(window->findChild<QObject *>("searchAll"_L1), "pick", Q_ARG(QVariant, 0));
        QTRY_COMPARE(work->current()->name(), "Card.qml"_L1);
        work->openName("Menus.qml"_L1);
        QMetaObject::invokeMethod(window->findChild<QObject *>("finder"_L1), "show", Q_ARG(QVariant, true));
        picture("k-6-replace"_L1);
        QMetaObject::invokeMethod(window->findChild<QObject *>("finder"_L1), "hide");
    }

    void returnInALongFile()
    {
        QByteArray t = "import QtQuick\n\nItem {\n";
        for (int i = 0; i < 1500; ++i)
            t += "    Text {\n        text: \"a line of some length, " + QByteArray::number(i) + "\"\n    }\n";
        write("Long.qml"_L1, t + "}\n");
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(path("Long.qml"_L1))));
        QTRY_COMPARE(work->current()->name(), "Long.qml"_L1);
        cursorTo("length, 700\""_L1);
        window->grabWindow();
        QElapsedTimer clock;
        clock.start();
        for (int i = 0; i < 10; ++i) {
            QTest::keyClick(window, Qt::Key_Return);
            QCoreApplication::processEvents();
            window->grabWindow();
        }
        qInfo("Return in 4,500 lines: %lld ms, with the drawing", clock.elapsed() / 10);
        QVERIFY(clock.elapsed() < 8000);
        for (int i = 0; i < 10; ++i)
            QMetaObject::invokeMethod(text, "undo");
        work->close(work->current());
    }

    void exporting()
    {
        QTemporaryDir to;
        QObject *dialog = window->findChild<QObject *>("exportDialog"_L1);
        QVERIFY(dialog);
        QMetaObject::invokeMethod(dialog, "show");
        QTRY_VERIFY(dialog->property("opened").toBool());
        dialog->setProperty("where", to.path());
        window->findChild<QQuickItem *>("exportName"_L1)->setProperty("text", u"My first app"_s);
        QTest::qWait(300);
        picture("k-7-export"_L1);
        click(with(u"Export"_s));
        QVERIFY2(dialog->property("wrong").toString().isEmpty(), qPrintable(dialog->property("wrong").toString()));
        QTRY_COMPARE(dialog->property("done").toString(), to.path() + "/MyFirstApp"_L1);
        picture("k-8-exported"_L1);
        for (const auto &f : {"CMakeLists.txt"_L1, "main.cpp"_L1, "README.md"_L1, ".gitignore"_L1, "qml/Main.qml"_L1})
            QVERIFY2(QFile::exists(to.path() + "/MyFirstApp/"_L1 + f), f.data());
        click(with(u"Open in Facet"_s));
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QTRY_VERIFY(work->folder().endsWith("/MyFirstApp/qml"_L1));
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(dir.path())));
    }

    void messages()
    {
        const auto status = [this] { return window->property("said").toString(); };
        const auto rows = [this] { return window->findChild<QQuickItem *>("messageRows"_L1); };
        const int before = int(work->files().size());
        write("Said.qml"_L1, "import QtQuick\n\nRectangle {\n    id: page\n    width: 390; height: 300\n    function go(n) {\n        console.log(\"going to\", n)\n"
                             "        page.widht.toFixed()\n    }\n    function many() { for (let i = 0; i < 700; ++i) console.log(i) }\n    Aside { id: aside }\n}\n");
        write("Aside.qml"_L1, "import QtQuick\n\nItem {\n    function there() { return nothing }\n}\n");
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(path("Said.qml"_L1))));
        QTRY_COMPARE_WITH_TIMEOUT(ask("typeof go"_L1), QJsonValue("function"_L1), 15000);
        QCOMPARE(work->messages()->count(), 0);
        ask("Qt.callLater(go, 7); 1"_L1);
        QTRY_COMPARE(work->messages()->count(), 2);
        QCOMPARE(status(), "Said.qml, line 8: TypeError: Cannot call method 'toFixed' of undefined"_L1);
        QVERIFY(work->problem().isEmpty()); // it's shown, after all
        picture("r-1-status"_L1);
        text->setProperty("cursorPosition", 0);
        QTest::mouseClick(window, Qt::LeftButton, {}, {window->width() / 2, window->height() - 14}); // the line itself
        QCOMPARE(text->property("cursorPosition").toInt(), shown().indexOf("page.widht"_L1));

        QTest::mouseClick(window, Qt::LeftButton, {}, {window->width() - 40, window->height() - 14}); // Messages: 2
        QTRY_VERIFY(rows() && rows()->isVisible());
        ask("Qt.callLater(aside.there); 1"_L1);
        QTRY_COMPARE(work->messages()->count(), 3);
        for (int i = 0; i < 4; ++i)
            ask("Qt.callLater(go, 7); 1"_L1);
        QTest::qWait(300);
        QCOMPARE(work->messages()->count(), 3);
        picture("r-2-list"_L1);
        const auto click = [&](int row) {
            QQuickItem *i = nullptr;
            QMetaObject::invokeMethod(rows(), "itemAtIndex", Q_RETURN_ARG(QQuickItem *, i), Q_ARG(int, row));
            QVERIFY(i);
            QTest::mouseClick(window, Qt::LeftButton, {}, i->mapToScene({60, i->height() / 2}).toPoint());
        };
        click(2); // in another file
        QTRY_COMPARE(work->current()->name(), "Aside.qml"_L1);
        QCOMPARE(text->property("cursorPosition").toInt(), shown().indexOf("function there"_L1));
        click(0);
        QTRY_COMPARE(work->current()->name(), "Said.qml"_L1);
        QCOMPARE(text->property("cursorPosition").toInt(), shown().indexOf("console.log"_L1));
        QVERIFY(text->hasActiveFocus());

        // More than fits: the newest stays in sight
        ask("Qt.callLater(many); 1"_L1);
        QTRY_VERIFY(work->messages()->count() > 100);
        QTRY_VERIFY(rows()->property("atYEnd").toBool());
        picture("r-3-many"_L1);
        // Repaired: nothing left to say
        cursorTo("page.widht"_L1);
        for (int i = 0; i < 5; ++i)
            QTest::keyClick(window, Qt::Key_Backspace);
        put("width"_L1);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_COMPARE(work->messages()->count(), 0);
        QTRY_VERIFY(status().contains("is in the preview"_L1));
        picture("r-4-none"_L1);
        QMetaObject::invokeMethod(rows()->parentItem()->parentItem(), "closed");
        QTRY_VERIFY(!rows()->isVisible());
        while (work->files().size() > before)
            work->close(work->files().last());
        QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(path("Main.qml"_L1))));
        QTRY_COMPARE_WITH_TIMEOUT(work->session()->state(), Session::Running, 15000);
    }

    void newFile()
    {
        QMetaObject::invokeMethod(window->findChild<QObject *>("starters"_L1), "show", Q_ARG(QVariant, QString()), Q_ARG(QVariant, false));
        QTest::qWait(300);
        picture("n-1-new"_L1);
        put("Shop"_L1);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(work->current()->name(), "Shop.qml"_L1);
        QVERIFY(QFile::exists(path("Shop.qml"_L1)));
        QTRY_COMPARE(work->previewed(), path("Shop.qml"_L1));
        QTRY_VERIFY(text->hasActiveFocus());
    }

    // Killed, so it can't say goodbye. The preview was left behind, waiting for it.
    void editorIsKilled_data()
    {
        QTest::addColumn<int>("times");
        for (int i = 0; i < 3; ++i)
            QTest::addRow("%d", i) << i;
    }
    void editorIsKilled()
    {
#ifdef Q_OS_UNIX
        QTemporaryDir home; // the settings are to stay those of the person
        QProcess editor;
        QProcessEnvironment e = QProcessEnvironment::systemEnvironment();
        e.insert("CFFIXED_USER_HOME"_L1, home.path());
        e.insert("XDG_CONFIG_HOME"_L1, home.path());
        editor.setProcessEnvironment(e);
        editor.start(FACET_PROGRAM, {path("Main.qml"_L1)});
        QVERIFY(editor.waitForStarted());
        const auto previews = [&](const QStringList &how) {
            QProcess p;
            p.start("pgrep"_L1, how);
            p.waitForFinished();
            return QString::fromLatin1(p.readAll()).split('\n'_L1, Qt::SkipEmptyParts);
        };
        QStringList found;
        QTRY_VERIFY_WITH_TIMEOUT(!(found = previews({"-P"_L1, QString::number(editor.processId())})).isEmpty(), 10000);
        QTest::qWait(1500);
        editor.kill();
        editor.waitForFinished();
        const pid_t p = found.first().toInt();
        QTRY_VERIFY_WITH_TIMEOUT(kill(p, 0) != 0, 4000);
#endif
    }

    void unsavedChangesStopTheClosing()
    {
        work->openName("Main.qml"_L1);
        text->setProperty("cursorPosition", 0);
        put(" "_L1);
        QVERIFY(work->modified());
        QVERIFY(!window->close());
        QVERIFY(window->isVisible());
    }

    void cleanupTestCase() { engine.reset(); }
};

QTEST_MAIN(tst_Editor)
#include "tst_editor.moc"
