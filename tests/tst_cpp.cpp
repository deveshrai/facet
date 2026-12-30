// SPDX-License-Identifier: GPL-3.0-or-later
#include "members.h"
#include "workspace.h"

#include <QElapsedTimer>
#include <QGuiApplication>
#include <QInputMethodEvent>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTest>

using namespace Qt::StringLiterals;

// C++ in the folder: how it's read, built and shown, and the stand-ins for where it can't be built.
// Also what the editor adds by itself while one types.
class tst_Cpp : public QObject
{
    Q_OBJECT

    QTemporaryDir dir;
    std::unique_ptr<QQmlApplicationEngine> engine;
    QQuickWindow *window = nullptr;
    Workspace *work = nullptr;
    QQuickItem *text = nullptr;
    bool can = false; // build

    QString path(const QString &name) const { return QFileInfo(dir.path()).canonicalFilePath() + '/' + name; }
    void write(const QString &name, const QByteArray &t)
    {
        QDir().mkpath(QFileInfo(path(name)).path());
        QFile f(path(name));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(t);
    }
    QByteArray read(const QString &name) const
    {
        QFile f(path(name));
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    QString shown() const { return text->property("text").toString(); }
    int cursor() const { return text->property("cursorPosition").toInt(); }
    void setText(const QString &t) // with | where the cursor goes
    {
        const int at = int(t.indexOf('|'_L1));
        QMetaObject::invokeMethod(text, "selectAll");
        QMetaObject::invokeMethod(text, "clear");
        QMetaObject::invokeMethod(text, "insert", Q_ARG(int, 0), Q_ARG(QString, QString(t).remove('|'_L1)));
        text->setProperty("cursorPosition", at < 0 ? int(t.size()) : at);
    }
    QString now() const // with the cursor in it
    {
        QString t = shown();
        const int a = text->property("selectionStart").toInt(), b = text->property("selectionEnd").toInt();
        if (a != b)
            return t.insert(b, '>'_L1).insert(a, '<'_L1);
        return t.insert(cursor(), '|'_L1);
    }
    void replace(const QString &what, const QString &with)
    {
        const qsizetype at = shown().indexOf(what);
        QVERIFY2(at >= 0, qPrintable(what));
        work->replaceAt(int(at), int(at + what.size()), with);
    }
    // As Qt hands over what an on-screen keyboard on Android writes: composed first, then for good, then the cursor
    void putAsAndroid(const QString &t)
    {
        for (const QChar c : t) {
            if (c == '\n'_L1 || c == '\b'_L1) {
                put(QString(c), c == '\n'_L1);
                continue;
            }
            const int at = qMin(text->property("selectionStart").toInt(), text->property("selectionEnd").toInt());
            QInputMethodEvent composed(QString(c), {{QInputMethodEvent::Cursor, 1, 1}});
            QCoreApplication::sendEvent(text, &composed);
            QInputMethodEvent done;
            done.setCommitString(QString(c));
            QCoreApplication::sendEvent(text, &done);
            const QTextBlock b = work->current()->text()->findBlock(at);
            QInputMethodEvent cursor({}, {{QInputMethodEvent::Selection, at - b.position() + 1, 0}});
            QCoreApplication::sendEvent(text, &cursor);
            QTest::qWait(1);
        }
    }
    void put(const QString &t, bool byKeyboard = true) // or as a phone does
    {
        for (const QChar c : t) {
            if (c == '\n'_L1) {
                QTest::keyClick(window, Qt::Key_Return);
            } else if (c == '\b'_L1 && byKeyboard) {
                QTest::keyClick(window, Qt::Key_Backspace);
            } else if (byKeyboard) {
                QKeyEvent press(QEvent::KeyPress, 0, Qt::NoModifier, QString(c)), release(QEvent::KeyRelease, 0, Qt::NoModifier, QString(c));
                QCoreApplication::sendEvent(window, &press);
                QCoreApplication::sendEvent(window, &release);
            } else {
                QInputMethodEvent e;
                c == '\b'_L1 ? e.setCommitString({}, -1, 1) : e.setCommitString(c);
                QCoreApplication::sendEvent(text, &e);
            }
        }
    }
    QJsonValue ask(const QString &e)
    {
        QSignalSpy spy(work->session(), &Session::answered);
        work->session()->ask(e);
        return work->running() && spy.wait(2000) ? spy.first().first().toJsonValue() : QJsonValue("(no answer)"_L1);
    }
    void openFolder(const QString &sub)
    {
        QVERIFY(QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(path(sub)))));
        work->preview(work->current(), {});
    }
    QString trouble() const
    {
        QStringList r{work->problemName() + ':'_L1 + QString::number(work->problemLine()) + ' '_L1 + work->problem()};
        for (int i = 0; i < work->messages()->count(); ++i)
            r << work->messages()->textAt(i);
        return r.join('\n'_L1);
    }
    void picture(const QString &name)
    {
        const QString to = qEnvironmentVariable("FACET_PICTURES");
        if (to.isEmpty())
            return;
        QTest::qWait(400);
        window->grabWindow().save(to + '/' + name + ".png"_L1);
    }
    bool ready()
    {
        QTest::qWait(200); // the editor's own pause
        return QTest::qWaitFor([this] { return !work->native()->waiting() && work->cpp() == Workspace::CppReady && work->session()->state() == Session::Running; }, 60000) && work->problem().isEmpty();
    }

    QStringList offered(bool asked = false) // as soon as the compiler has answered
    {
        QSignalSpy spy(work, &Workspace::hintsReady);
        QElapsedTimer t;
        t.start();
        QVariantMap o = work->offers(cursor(), {}, asked);
        if (spy.wait(3000)) // not if it knows already
            o = work->offers(cursor(), {}, asked);
        qInfo().noquote() << now().sliced(qMax(0, cursor() - 14), 15).simplified() << t.elapsed() << "ms," << o["list"_L1].toList().size() << "offers";
        QStringList r;
        for (const QVariant &v : o["list"_L1].toList())
            r << v.toMap()["name"_L1].toString();
        last = o;
        return r;
    }
    QVariantMap last;
    QVariantMap offer(const QString &name) const
    {
        for (const QVariant &v : last["list"_L1].toList())
            if (v.toMap()["name"_L1] == name)
                return v.toMap();
        return {};
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        qputenv("FACET_NO_TRASH", "1");
        QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/FacetTest"_L1).removeRecursively();
        QCoreApplication::setApplicationName("FacetCppTest");
        QCoreApplication::setOrganizationName("FacetTest");
        QSettings().clear();
        QDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation)).removeRecursively();
        if (!qEnvironmentVariableIsSet("FACET_VIEWER"))
            qputenv("FACET_VIEWER", FACET_PROGRAM);
        QQuickStyle::setStyle("Basic");
        can = Native::findKit().missing.isEmpty();
        write("app/Main.qml"_L1, "import QtQuick\n\nRectangle {\n    property int clicks: 0\n    width: 300; height: 400\n}\n");
        engine = std::make_unique<QQmlApplicationEngine>();
        engine->loadFromModule("Facet", "Main");
        QVERIFY(!engine->rootObjects().isEmpty());
        window = qobject_cast<QQuickWindow *>(engine->rootObjects().first());
        work = window->property("work").value<Workspace *>();
        text = window->property("editor").value<QQuickItem *>();
        QVERIFY(work && text);
        work->session()->testing = true;
        openFolder("app"_L1);
        QTRY_COMPARE_WITH_TIMEOUT(work->session()->state(), Session::Running, 15000);
        QCOMPARE(work->cpp(), int(Workspace::NoCpp));
        window->requestActivate();
        text->forceActiveFocus();
    }

    // ---- reading

    void classes()
    {
        QFile in(FACET_SOURCE "/tests/classes.txt"_L1); // moc would take it for a part of this file
        QVERIFY(in.open(QIODevice::ReadOnly));
        const CppFile f = CppFile::read(QString::fromUtf8(in.readAll()));
        QCOMPARE(f.far, QStringList{"QSqlDatabase"_L1});
        QCOMPARE(f.near, QStringList{"Other.h"_L1});
        QVERIFY(f.meta && f.program && f.whole);
        const auto p = std::find_if(f.classes.cbegin(), f.classes.cend(), [](const CppClass &c) { return c.name == "Player"_L1; });
        QVERIFY(p != f.classes.cend());
        for (const CppClass &c : f.classes)
            QVERIFY2(c.name != "Wrong"_L1 && c.name != "Forward"_L1, qPrintable(c.name));
        QCOMPARE(p->qml, "Sound"_L1);
        QCOMPARE(p->bases.first(), "QObject"_L1);
        QCOMPARE(p->children, "parts"_L1);
        QStringList names;
        for (const auto &q : p->properties)
            names << q.name + (q.readOnly ? "!"_L1 : ""_L1) + ' '_L1 + q.type + " = "_L1 + q.value;
        QCOMPARE(names, QStringList({"title QString = \"None \\\"yet\\\"\""_L1, "marks QList<int> = "_L1, "sizes! const QMap<QString,int>& = "_L1, "mode Mode = Sound.Loud"_L1, "level! qreal = 0.5"_L1}));
        QCOMPARE(p->enums.value("Mode"_L1), QStringList({"Quiet"_L1, "Loud = 16"_L1, "Other"_L1}));
        QStringList methods;
        for (const auto &m : p->methods)
            methods << m.type + ' '_L1 + m.name + '('_L1 + m.arguments.join(", "_L1) + ')'_L1;
        QCOMPARE(methods, QStringList({"QVariantList find(what, most, in)"_L1, "bool good()"_L1, "void stop()"_L1}));
        QCOMPARE(p->signals_.size(), 2);
        QCOMPARE(p->signals_[1].arguments, QStringList({"code"_L1, "arg2"_L1}));
        QCOMPARE(p->signals_[1].types, QStringList({"int"_L1, "const QString&"_L1}));
    }

    // Whatever is still being written mustn't end it
    void half()
    {
        for (const auto &k : work->classes()) {
            QFile f(":/qt/qml/Facet/cpp/"_L1 + k.toMap()["file"_L1].toString() + ".h"_L1);
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QString t = QString::fromUtf8(f.readAll());
            for (qsizetype i = 0; i <= t.size(); ++i) {
                CppTypes types(CppFile::read(t.first(i)).classes);
                for (const CppClass &c : types.all())
                    types.standIn(c);
                CppFile::read(t.sliced(i));
            }
            for (qsizetype i = 0; i < t.size(); i += 3)
                CppFile::read(t.first(i) + t.sliced(qMin(i + 7, t.size())));
        }
    }

    // Each stand-in can be loaded, and does what the class would as far as it can
    void standIns()
    {
        QTemporaryDir d;
        QList<CppClass> all;
        for (const auto &k : work->classes()) {
            const QString n = k.toMap()["file"_L1].toString();
            for (const auto &s : {".h"_L1, ".cpp"_L1}) {
                QFile f(":/qt/qml/Facet/cpp/"_L1 + n + s);
                QVERIFY(f.open(QIODevice::ReadOnly));
                const CppFile c = CppFile::read(QString::fromUtf8(f.readAll()).replace("NAME"_L1, n));
                for (CppClass o : c.classes) {
                    all << o;
                }
                for (auto r = c.roles.cbegin(); r != c.roles.cend(); ++r)
                    for (CppClass &o : all)
                        if (o.name == r.key())
                            o.roles = r.value();
            }
        }
        all += CppFile::read(QString::fromUtf8(R"(
class Odd : public QObject { Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QObject *parent READ p CONSTANT) Q_PROPERTY(Rows *rows READ rows CONSTANT) Q_PROPERTY(Odd *next READ next NOTIFY nextChanged)
    Q_PROPERTY(QColor ink READ ink CONSTANT) Q_PROPERTY(QFont font READ font CONSTANT) Q_PROPERTY(QDate day READ day CONSTANT) Q_PROPERTY(QVariantMap map READ map CONSTANT)
    Q_PROPERTY(QQmlListProperty<QObject> kids READ kids) Q_CLASSINFO("DefaultProperty", "kids") Q_PROPERTY(QSize size READ size CONSTANT) Q_PROPERTY(QUrl url READ url CONSTANT)
public: enum Kind { Small, Big = 7 }; Q_ENUM(Kind) Q_PROPERTY(Kind kind MEMBER m_kind)
    Kind m_kind = Big;
    Q_INVOKABLE int delete(int in, int function); Q_INVOKABLE int f(int in, QObject *default);
signals: void nextChanged(); void inkChanged(); void done(int var, QObject *o); };)")).classes;
        CppTypes types(all);
        QByteArray qmldir;
        for (const CppClass &c : types.all()) {
            QFile f(d.filePath(c.qml + ".qml"_L1));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(types.standIn(c).toUtf8());
            qmldir += (c.singleton ? "singleton " : "") + c.qml.toUtf8() + " 1.0 " + c.qml.toUtf8() + ".qml\n";
        }
        QFile q(d.filePath("qmldir"_L1));
        QVERIFY(q.open(QIODevice::WriteOnly));
        q.write(qmldir);
        q.close();
        QQmlEngine e;
        QQmlComponent c(&e);
        c.setData(R"(import QtQuick
Item {
    property var got: []
    Thing { id: thing; value: 20; onTooLarge: got.push("large") }
    Rows { id: rows }
    Painted { id: painted; width: 100; height: 50; value: 0.7; color: "red" }
    Odd { id: odd; kind: Odd.Big; Item {} onDone: (a, b) => got.push(a) }
    ListView { id: view; height: 500; width: 100; model: rows; delegate: Text { required property string title; required property string done; text: title; height: 20 } }
    Connections { target: Backend; function onFinished(result) { got.push(result) } }
    function all() {
        thing.add(3); thing.setValue; Backend.start(3); Backend.finished("yes"); odd.done(4, null)
        return [thing.value, Backend.status, Backend.busy, Backend.sum(1, 2), rows.count, view.count, painted.value, odd.kind, odd.rows.count, odd.f(1, null), odd.kids.length, got.join("+")].join(" ")
    }
})", QUrl::fromLocalFile(d.filePath("Main.qml"_L1)));
        const std::unique_ptr<QObject> o(c.create());
        QVERIFY2(o.get(), qPrintable(c.errorString()));
        QVariant r;
        QVERIFY(QMetaObject::invokeMethod(o.get(), "all", Q_RETURN_ARG(QVariant, r)));
        QCOMPARE(r.toString(), "20 Ready false 0 3 3 0.7 7 3 0 1 yes+4"_L1);
    }

    // ---- building

    void newClass()
    {
        if (!can)
            QSKIP("there is no compiler, or no Qt to build with");
        QCOMPARE(ask("clicks = 4; clicks"_L1), QJsonValue(4));
        QVERIFY(QMetaObject::invokeMethod(window->findChild<QObject *>("starters"_L1), "show", Q_ARG(QVariant, QString()), Q_ARG(QVariant, true)));
        QTest::qWait(300);
        picture("cpp-new"_L1);
        put("Shop"_L1);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(work->current()->name(), "Shop.h"_L1);
        QCOMPARE(work->names(), QStringList({"Main.qml"_L1, "Shop.cpp"_L1, "Shop.h"_L1}));
        QVERIFY(!read("app/Shop.h"_L1).contains("NAME") && read("app/Shop.cpp"_L1).contains("Shop::Shop("));
        QVERIFY2(ready(), qPrintable(trouble())); // without a question: it's the person's own
        QCOMPARE(ask("clicks"_L1), QJsonValue(4)); // the page is as it was
        // Not taken by a class: what Qt has, or what is there
        QVERIFY(!work->newClass("Text"_L1, 0).isEmpty());
        QVERIFY(!work->newClass("shop"_L1, 0).isEmpty());
        QVERIFY(!work->newClass("Shop"_L1, 0).isEmpty());
        QVERIFY(!work->newClass("Main"_L1, 0).isEmpty());
        QVERIFY(!work->newClass("QThing"_L1, 0).isEmpty());
    }

    void pagesUseIt()
    {
        if (!can)
            QSKIP("no compiler");
        work->openName("Main.qml"_L1);
        replace("    width: 300"_L1, "    property string got\n    property alias label: shown.text\n    Text { id: shown; text: Shop.status }\n    Connections { target: Shop; function onFinished(result) { got = result } }\n    width: 300"_L1);
        QTRY_COMPARE_WITH_TIMEOUT(ask("label"_L1), QJsonValue("Ready"_L1), 5000);
        QCOMPARE(ask("Shop.sum(20, 22)"_L1), QJsonValue(42));
        QCOMPARE(ask("Shop.start(1); label"_L1), QJsonValue("1 s to go"_L1));
        QTRY_COMPARE_WITH_TIMEOUT(ask("got"_L1), QJsonValue("It worked"_L1), 5000);
        // Suggestions, and the way to it
        text->setProperty("cursorPosition", int(shown().indexOf("Shop.status"_L1) + 5));
        QStringList names;
        const QVariantMap o = work->offers(cursor(), {}, true);
        for (const QVariant &v : o["list"_L1].toList())
            names << v.toMap()["name"_L1].toString();
        text->forceActiveFocus();
        QMetaObject::invokeMethod(window->findChild<QObject *>("suggestions"_L1), "suggest", Q_ARG(QVariant, true));
        picture("cpp-suggest"_L1);
        for (const auto &n : {"status"_L1, "busy"_L1, "start"_L1, "sum"_L1})
            QVERIFY2(names.contains(n), qPrintable(names.join(' '_L1)));
        QTRY_VERIFY(window->findChild<QObject *>("suggestions"_L1)->property("visible").toBool());
        QVERIFY(work->at(cursor() + 2)["known"_L1].toBool());
        const int at = work->goToDefinition(cursor() + 2);
        QCOMPARE(work->current()->name(), "Shop.h"_L1);
        QVERIFY(!window->findChild<QObject *>("suggestions"_L1)->property("visible").toBool());
        QVERIFY(shown().sliced(at).startsWith("status READ"_L1));
        QVERIFY(work->hasOther() && work->openOther());
        QCOMPARE(work->current()->name(), "Shop.cpp"_L1);
        QVERIFY(work->openOther());
        QCOMPARE(work->current()->name(), "Shop.h"_L1);
    }

    void editingIt()
    {
        if (!can)
            QSKIP("no compiler");
        work->openName("Shop.h"_L1);
        const int pid = 0;
        Q_UNUSED(pid)
        replace("\"Ready\""_L1, "\"Open\""_L1); // not saved
        QTRY_COMPARE_WITH_TIMEOUT(work->cpp(), int(Workspace::CppBuilding), 3000);
        QTRY_COMPARE_WITH_TIMEOUT(ask("label"_L1), QJsonValue("Open"_L1), 30000);
        QVERIFY(work->problem().isEmpty());
        QCOMPARE(ask("clicks"_L1), QJsonValue(4));
        QVERIFY(read("app/Shop.h"_L1).contains("Ready"));
        // What was built before is there still
        QElapsedTimer t;
        t.start();
        replace("\"Open\""_L1, "\"Ready\""_L1);
        QTRY_COMPARE_WITH_TIMEOUT(ask("label"_L1), QJsonValue("Ready"_L1), 10000);
        qInfo("back to an earlier version in %lld ms, with the pause", t.elapsed());
    }

    void mistakes()
    {
        if (!can)
            QSKIP("no compiler");
        work->openName("Shop.cpp"_L1);
        replace("return a + b;"_L1, "return a + c;"_L1);
        QTRY_COMPARE_WITH_TIMEOUT(work->cpp(), int(Workspace::CppFailed), 30000);
        QCOMPARE(work->problemName(), "Shop.cpp"_L1);
        picture("cpp-mistake"_L1);
        QVERIFY2(work->problem().contains("undeclared identifier 'c'"_L1), qPrintable(work->problem()));
        const int line = int(shown().left(shown().indexOf("a + c"_L1)).count('\n'_L1)) + 1;
        QCOMPARE(work->problemLine(), line);
        QCOMPARE(ask("Shop.sum(1, 2)"_L1), QJsonValue(3)); // the one before goes on
        work->openName("Main.qml"_L1);
        const int at = work->goToProblem();
        QCOMPARE(work->current()->name(), "Shop.cpp"_L1);
        QCOMPARE(work->lineAt(at), line);
        QTRY_VERIFY(work->messages()->count() > 0);
        replace("return a + c;"_L1, "return a + b;"_L1);
        QVERIFY2(ready(), qPrintable(trouble()));
        // Declared, but not written
        work->openName("Shop.h"_L1);
        replace("    Q_INVOKABLE int sum"_L1, "    Q_INVOKABLE void pay(int amount);\n    Q_INVOKABLE int sum"_L1);
        QTRY_COMPARE_WITH_TIMEOUT(work->cpp(), int(Workspace::CppFailed), 30000);
        QVERIFY2(work->problem().contains("Shop::pay(int)"_L1), qPrintable(work->problem()));
        QCOMPARE(work->problemName(), "Shop.h"_L1);
        QCOMPARE(work->problemLine(), int(shown().left(shown().indexOf("pay("_L1)).count('\n'_L1)) + 1);
        work->openName("Shop.cpp"_L1);
        text->setProperty("cursorPosition", int(shown().size()));
        QMetaObject::invokeMethod(text, "insert", Q_ARG(int, int(shown().size())), Q_ARG(QString, "\n#include <QDebug>\nvoid Shop::pay(int amount)\n{\n    int unused = 1;\n    qDebug() << \"paid\" << amount;\n}\n"_L1));
        QTest::qWait(1000);
        QVERIFY2(ready(), qPrintable(trouble()));
        QVERIFY2(trouble().contains("unused variable"_L1), qPrintable(trouble()));
        ask("Shop.pay(5)"_L1);
        QTRY_VERIFY2(trouble().contains("paid 5"_L1), qPrintable(trouble()));
        QCOMPARE(work->messages()->at(work->messages()->count() - 1).file, path("app/Shop.cpp"_L1));
        QCOMPARE(work->messages()->at(work->messages()->count() - 1).line, int(shown().left(shown().indexOf("qDebug() <<"_L1)).count('\n'_L1)) + 1);
        QVERIFY(work->saveAll());
    }

    void aCrash()
    {
        if (!can)
            QSKIP("no compiler");
        work->openName("Shop.cpp"_L1);
        replace("    int unused = 1;"_L1, "    if (amount == 13)\n        *reinterpret_cast<volatile int *>(8) = amount;"_L1);
        QTest::qWait(1000);
        QVERIFY2(ready(), qPrintable(trouble()));
        QSignalSpy back(work, &Workspace::crashedAndBack);
        ask("Shop.pay(13)"_L1);
        QTRY_COMPARE_WITH_TIMEOUT(back.count(), 1, 10000);
        QTRY_COMPARE_WITH_TIMEOUT(ask("Shop.sum(1, 1)"_L1), QJsonValue(2), 10000);
    }

    // The other kinds, one of them in a folder, and a page in another
    void allKinds()
    {
        if (!can)
            QSKIP("no compiler");
        write("app/pages/Sub.qml"_L1, "import QtQuick\nItem {\n    property alias n: rows.count\n    property string first\n    Rows { id: rows }\n    Thing { id: thing; value: 20; onTooLarge: first = \"large\" }\n    function more() { thing.add(500); return value + first }\n    property int value: thing.value\n"
              "    Painted { id: ring; width: 90; height: 90; value: 0.3 }\n    property alias ring: ring\n    ListView { id: view; width: 100; height: 100; model: rows; delegate: Text { required property string title; text: title } }\n"
              "    function add() { rows.add(\"Pears\"); return rows.count + \" \" + view.count + \" \" + view.itemAtIndex(0).text }\n}\n");
        QCOMPARE(work->newClass("Rows"_L1, 2, "src"_L1), QString());
        QCOMPARE(work->newClass("Thing"_L1, 1), QString());
        QCOMPARE(work->newClass("Painted"_L1, 3, "src"_L1), QString());
        QTest::qWait(200);
        QVERIFY2(ready(), qPrintable(trouble()));
        work->openName("pages/Sub.qml"_L1);
        work->preview(work->current(), {});
        QTRY_COMPARE_WITH_TIMEOUT(ask("n"_L1), QJsonValue(3), 5000);
        QCOMPARE(ask("add()"_L1), QJsonValue("4 4 Milk"_L1));
        QCOMPARE(ask("more()"_L1), QJsonValue("100large"_L1));
        QCOMPARE(ask("ring.value"_L1), QJsonValue(0.3));
        QCOMPARE(trouble().contains("rror"_L1), false);
    }

    // What an app saves has to be on the disk, also into a file that's there already, in the folder and elsewhere
    void savingFiles()
    {
        if (!can)
            QSKIP("no compiler");
        write("app/data/there.txt"_L1, "before");
        write("elsewhere/there.txt"_L1, "before");
        write("app/Files.h"_L1, "#pragma once\n#include <QObject>\n#include <QDir>\n#include <QFile>\n#include <qqmlregistration.h>\nclass Files : public QObject\n{\n    Q_OBJECT\n    QML_ELEMENT\n    QML_SINGLETON\npublic:\n"
              "    Q_INVOKABLE QString read(const QString &p) { QFile f(p); return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString(\"-\"); }\n"
              "    Q_INVOKABLE bool write(const QString &p, const QString &t) { QFile f(p); return f.open(QIODevice::WriteOnly) && f.write(t.toUtf8()) == t.size(); }\n"
              "    Q_INVOKABLE int count(const QString &p) { return int(QDir(p).entryList(QDir::Files).size()); }\n};\n");
        write("app/Main.qml"_L1, "import QtQuick\nItem {\n    function round(p) {\n        const before = Files.count(p) + Files.read(p + \"/there.txt\")\n        Files.write(p + \"/there.txt\", \"after\")\n        Files.write(p + \"/new.txt\", \"new\")\n"
              "        return [before, Files.read(p + \"/there.txt\"), Files.read(p + \"/new.txt\"), Files.count(p)].join(\" \")\n    }\n}\n");
        QTest::qWait(200);
        openFolder("app"_L1);
        QTest::qWait(1000);
        QVERIFY2(ready(), qPrintable(trouble()));
        work->openName("Main.qml"_L1);
        work->preview(work->current(), {});
        QTest::qWait(500);
        QCOMPARE(ask("round(\"%1\")"_L1.arg(path("elsewhere"_L1))), QJsonValue("1before after new 2"_L1));
        QCOMPARE(read("elsewhere/there.txt"_L1), "after");
        QCOMPARE(read("elsewhere/new.txt"_L1), "new");
        QCOMPARE(ask("round(\"%1\")"_L1.arg(path("app/data"_L1))), QJsonValue("1before after new 2"_L1));
        QCOMPARE(read("app/data/there.txt"_L1), "after");
        QCOMPARE(read("app/data/new.txt"_L1), "new");
    }

    // A file that was left open from another folder, as a draft can be, finds its classes
    void aPageFromElsewhere()
    {
        if (!can)
            QSKIP("no compiler");
        write("one/Main.qml"_L1, "import QtQuick\nItem { property int n: Uno.sum(1, 2) }\n");
        openFolder("one"_L1);
        QCOMPARE(work->newClass("Uno"_L1, 0), QString());
        work->openName("Main.qml"_L1);
        File *page = work->current();
        QVERIFY2(ready(), qPrintable(trouble()));
        work->replaceAt(0, 0, " "_L1); // so that it stays open
        openFolder("app"_L1);
        work->show(page);
        work->preview(page, {});
        QCOMPARE(work->folder(), path("one"_L1));
        QTRY_COMPARE_WITH_TIMEOUT(ask("n"_L1), QJsonValue(3), 20000);
        work->close(page);
    }

    // Someone else's project: it asks first. main.cpp and tests aren't built, SQL comes from the other Qt
    void aProject()
    {
        write("their/CMakeLists.txt"_L1, "qt_add_qml_module(appTheir\n    URI Their.App\n    QML_FILES Main.qml\n)\n");
        write("their/Main.qml"_L1, "import QtQuick\nimport Their.App\nItem {\n    property string found: Store.look()\n}\n");
        write("their/src/main.cpp"_L1, "#include \"store.h\"\nint main() { return 1; }\nthis isn't C++\n");
        write("their/src/store.h"_L1, "#pragma once\n#include \"base/base.h\"\nclass Store : public Base\n{\n    Q_OBJECT\n    QML_ELEMENT\n    QML_SINGLETON\npublic:\n    Q_INVOKABLE QString look();\n};\n");
        write("their/src/store.cpp"_L1, "#include \"store.h\"\n#include \"base/base.h\"\n#include <QSqlDatabase>\n#include <QSqlQuery>\n#include <QDomDocument>\nQString Store::look()\n{\n    QSqlDatabase d = QSqlDatabase::addDatabase(\"QSQLITE\");\n"
              "    d.setDatabaseName(\":memory:\");\n    d.open();\n    QSqlQuery q(\"select 6 * 7\");\n    q.next();\n    QDomDocument x;\n    return q.value(0).toString() + '/' + QString::number(one()) + '/' + x.nodeName();\n}\n");
        write("their/src/base/base.h"_L1, "#pragma once\n#include <QObject>\n#include <qqmlregistration.h>\nclass Base : public QObject\n{\n    Q_OBJECT\npublic:\n    int one() const;\n};\n");
        write("their/src/base/base_impl.cpp"_L1, "#include \"base.h\"\nint Base::one() const { return 1; }\n");
        openFolder("their"_L1);
        if (!can) {
            QTRY_COMPARE(work->cpp(), int(Workspace::CppMissing));
            return;
        }
        QTRY_COMPARE(work->cpp(), int(Workspace::AskCpp));
        QTRY_COMPARE_WITH_TIMEOUT(ask("found"_L1), QJsonValue(""_L1), 10000); // the stand-in
        QVERIFY(work->standIns());
        picture("cpp-ask"_L1);
        QTRY_VERIFY(trouble().contains("Store.look() is C++"_L1));
        QCOMPARE(work->messages()->at(0).file, path("their/src/store.h"_L1));
        QCOMPARE(work->messages()->at(0).line, 9);
        auto *question = window->findChild<QObject *>("mayBuild"_L1);
        QTRY_VERIFY(question && question->property("visible").toBool());
        openFolder("app"_L1);
        QTRY_VERIFY(!question->property("visible").toBool());
        window->requestActivate();
        openFolder("their"_L1); // it has asked, and doesn't again
        QTRY_COMPARE(work->cpp(), int(Workspace::AskCpp));
        QTest::qWait(300);
        QVERIFY(!question->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(window, "askToBuild"));
        QTRY_VERIFY(question->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(question, "close"));
        QCOMPARE(work->cpp(), int(Workspace::AskCpp));
        window->requestActivate();
        work->allowCpp();
        QVERIFY2(ready(), qPrintable(trouble()));
        QVERIFY(!work->standIns());
        QTRY_COMPARE_WITH_TIMEOUT(ask("found"_L1), QJsonValue("42/1/"_L1), 5000);
        openFolder("app"_L1);
        QTRY_COMPARE_WITH_TIMEOUT(ask("Shop.sum(1, 1)"_L1), QJsonValue(2), 30000);
        openFolder("their"_L1); // it has been allowed
        QTRY_COMPARE_WITH_TIMEOUT(ask("found"_L1), QJsonValue("42/1/"_L1), 30000);
    }

    // The samples with C++, built and with stand-ins
    void samples()
    {
        for (const auto &s : {"8 Reading time"_L1, "7 Tasks app"_L1}) {
            const QString a = FACET_SOURCE "/samples/"_L1 + s;
            for (const bool build : {true, false}) {
                if (build && !can)
                    continue;
                qputenv("FACET_NO_COMPILER", build ? "0" : "1");
                openFolder("app"_L1); // what was built goes with the folder
                work->buildCpp(); // and it looks for the compiler again
                QVERIFY(QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(a))));
                work->preview(work->current(), {});
                work->allowCpp();
                QTRY_VERIFY_WITH_TIMEOUT(work->cpp() == (build ? Workspace::CppReady : Workspace::CppMissing) && work->session()->state() == Session::Running, 60000);
                QTest::qWait(700);
                QVERIFY2(work->problem().isEmpty(), qPrintable(trouble()));
                QCOMPARE(work->messages()->count(), 0);
                QCOMPARE(work->standIns(), !build);
                if (build && s.startsWith('8'_L1))
                    QCOMPARE(ask("[stats.words, stats.sentences, stats.often[0].word, stats.tidied().slice(0, 25)].join(\" \")"_L1), QJsonValue("23 3 boats The sea was calm. The boa"_L1));
            }
        }
        qunsetenv("FACET_NO_COMPILER");
    }

    // Whole apps: FACET_APPS=folder:folder. They have to build and load
    void realApps()
    {
        const QStringList all = qEnvironmentVariable("FACET_APPS").split(':'_L1, Qt::SkipEmptyParts);
        if (all.isEmpty() || !can)
            QSKIP("FACET_APPS isn't set");
        for (const QString &a : all) {
            QElapsedTimer t;
            t.start();
            QVERIFY(QMetaObject::invokeMethod(window, "start", Q_ARG(QVariant, QUrl::fromLocalFile(a))));
            work->preview(work->current(), {});
            work->allowCpp();
            (void)QTest::qWaitFor([this] { return (work->cpp() == Workspace::CppReady || work->cpp() == Workspace::CppFailed || work->cpp() == Workspace::NoCpp) && work->session()->state() == Session::Running; }, 120000);
            const qint64 took = t.elapsed();
            QTest::qWait(500);
            qInfo().noquote() << a.section('/'_L1, -1) << work->cpp() << took << "ms," << work->native()->types().all().size() << "classes" << trouble().left(700);
            if (const QString to = qEnvironmentVariable("FACET_PICTURES"); !to.isEmpty()) {
                QSignalSpy spy(work->session(), &Session::answered);
                work->session()->picture(to + '/' + a.section('/'_L1, -1) + ".png"_L1);
                const bool answered = spy.wait(10000);
                qInfo() << "picture:" << answered << (answered ? spy.first().first().toJsonValue() : QJsonValue()) << "and then" << ask("1 + 1"_L1);
            }
        }
    }

    // ---- suggestions in C++

    void answers_data()
    {
        QTest::addColumn<QString>("line");
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("insert");
        QTest::addColumn<QString>("detail");
        QTest::addRow("function") << "COMPLETION: start : [#void#]start(<#int seconds#>{#, <#bool now = true#>#})" << "start" << "start(|)" << "(int seconds, bool now = true)";
        QTest::addRow("two") << "COMPLETION: sum : [#int#]sum(<#int a#>, <#int b#>)[# const#]" << "sum" << "sum(|)" << u"(int a, int b) \u2192 int"_s;
        QTest::addRow("none") << "COMPLETION: size (InBase) : [#int#][#Base::#]size()[# const#]" << "size" << "size()" << u"() \u2192 int"_s;
        QTest::addRow("only optional") << "COMPLETION: begin : [#void#]begin({#<#int at = 0#>#})" << "begin" << "begin(|)" << "(int at = 0)";
        QTest::addRow("variable") << "COMPLETION: m_count : [#int#]m_count" << "m_count" << "m_count" << "int";
        QTest::addRow("type") << "COMPLETION: QTimer : QTimer" << "QTimer" << "QTimer" << "";
        QTest::addRow("template") << "COMPLETION: QList : QList<<#typename T#>>" << "QList" << "QList<|>" << "";
        QTest::addRow("override") << "COMPLETION: Pattern : void paint(QPainter *painter) override" << "paint" << "void paint(QPainter *painter) override;" << "void paint(QPainter *painter) override";
        QTest::addRow("call") << "OVERLOAD: [#void#]over(<#double#>, <#int b#>)" << "over(double, int b)" << "" << "void";
        QTest::addRow("word") << "COMPLETION: return" << "return" << "return" << "";
        QTest::addRow("hidden") << "COMPLETION: x (Hidden) : x" << "" << "" << "";
        QTest::addRow("destructor") << "COMPLETION: ~A : [#void#]~A()" << "" << "" << "";
        QTest::addRow("nonsense") << "COMPLETION: a : [#x<#" << "" << "" << "";
    }
    void answers()
    {
        QFETCH(QString, line);
        QFETCH(QString, name);
        QFETCH(QString, insert);
        QFETCH(QString, detail);
        Offer o;
        const bool good = Hints::read(line, &o);
        QCOMPARE(good, !name.isEmpty());
        if (!good)
            return;
        QCOMPARE(o.name, name);
        QCOMPARE(o.insert, insert);
        QCOMPARE(o.detail, detail);
        for (qsizetype i = 0; i < line.size(); ++i)
            Hints::read(line.first(i), &o);
    }

    void suggestionsInCpp()
    {
        if (!can)
            QSKIP("no compiler");
        write("hints/Main.qml"_L1, "import QtQuick\nItem {}\n");
        openFolder("hints"_L1);
        QCOMPARE(work->newClass("Counter"_L1, 0), QString());
        QCOMPARE(work->newClass("Ring"_L1, 3), QString());
        work->openName("Counter.cpp"_L1);
        text->forceActiveFocus();
        const QString begin = shown();
        const auto at = [&](const QString &code) { setText(begin + "\nvoid Counter::extra(int amount)\n{\n    const QString label = \"x\";\n    "_L1 + code + "\n}\n"_L1); };
        at("m_timer.|"_L1);
        QStringList o = offered();
        QVERIFY2(o.contains("start"_L1) && o.contains("isActive"_L1) && !o.contains("deleteLater_"_L1), qPrintable(o.join(' '_L1)));
        QVERIFY(last["open"_L1].toBool());
        QCOMPARE(offer("isActive"_L1)["detail"_L1].toString(), u"() \u2192 bool"_s);
        at("m_timer.setI|"_L1); // the same place, a letter further
        o = offered();
        QCOMPARE(o.value(0), "setInterval"_L1);
        QCOMPARE(offer("setInterval"_L1)["insert"_L1].toString(), "setInterval(|)"_L1);
        at("lab|"_L1);
        QCOMPARE(offered().value(0), "label"_L1);
        at("setSta|"_L1); // of this class, from the .h
        QCOMPARE(offered().value(0), "setStatus"_L1);
        at("label.tr|"_L1);
        QVERIFY(offered().contains("trimmed"_L1));
        at("setStatus(|)"_L1);
        o = offered();
        QVERIFY2(o.value(0) == "setStatus(const QString &status)"_L1, qPrintable(o.join(' '_L1)));
        at("connect(&m_timer, &QTimer::|"_L1);
        QVERIFY(offered().contains("timeout"_L1));
        at("// m_timer.|"_L1);
        QVERIFY(work->offers(cursor(), {}, false)["list"_L1].toList().isEmpty());
        at("auto t = \"m_timer.|\";"_L1);
        QVERIFY(work->offers(cursor(), {}, false)["list"_L1].toList().isEmpty());
        // A class of Qt that isn't included yet
        at("QElapsedT|"_L1);
        QVERIFY(offered().contains("QElapsedTimer"_L1));
        QCOMPARE(offer("QElapsedTimer"_L1)["module"_L1].toString(), "QElapsedTimer"_L1);
        const int to = cursor();
        text->setProperty("cursorPosition", work->take(last["from"_L1].toInt(), to, offer("QElapsedTimer"_L1)));
        QVERIFY2(shown().contains("#include \"Counter.h\"\n\n#include <QElapsedTimer>\n"_L1), qPrintable(shown().left(200)));
        QVERIFY(now().contains("    QElapsedTimer|\n"_L1));
        // #include
        setText("#include <QTim|"_L1);
        o.clear();
        for (const QVariant &v : work->offers(cursor(), {}, false)["list"_L1].toList())
            o << v.toMap()["insert"_L1].toString();
        QVERIFY2(o.contains("QTimer>"_L1), qPrintable(o.join(' '_L1)));
        setText("#include \"|"_L1);
        o.clear();
        for (const QVariant &v : work->offers(cursor(), {}, false)["list"_L1].toList())
            o << v.toMap()["insert"_L1].toString();
        QCOMPARE(o, QStringList({"Ring.h\""_L1, "Counter.h\""_L1}));
        // In a class
        work->openName("Ring.h"_L1);
        replace("    void paint(QPainter *painter) override;"_L1, "    "_L1);
        text->setProperty("cursorPosition", int(shown().indexOf("setColor(const QColor &color);\n\n    "_L1) + 36));
        put("pain"_L1);
        o = offered();
        QVERIFY2(offer("paint"_L1)["insert"_L1].toString().contains("QPainter *painter) override;"_L1), qPrintable(now() + o.join(' '_L1)));
        for (int i = 0; i < 4; ++i)
            QTest::keyClick(window, Qt::Key_Backspace);
        put("Q_PR"_L1);
        QCOMPARE(offered().value(0), "Q_PROPERTY"_L1);
        // By the keyboard, from end to end
        work->openName("Counter.cpp"_L1);
        text->forceActiveFocus();
        at("|"_L1);
        put("m_timer.isAc"_L1);
        QObject *list = window->findChild<QObject *>("suggestions"_L1);
        QTRY_VERIFY_WITH_TIMEOUT(list->property("visible").toBool() && list->property("offers").toList().value(0).toMap()["name"_L1] == "isActive"_L1, 8000);
        picture("cpp-hints"_L1);
        QTest::keyClick(window, Qt::Key_Return);
        QVERIFY2(now().contains("    m_timer.isActive()|\n"_L1), qPrintable(now()));
    }

    // ---- into a page, and into a class

    void members_data()
    {
        QTest::addColumn<int>("kind");
        QTest::addColumn<QString>("written");
        QTest::addColumn<QString>("what"); // or what's wrong with it
        QTest::addRow("property") << 0 << "int count" << "int|count||";
        QTest::addRow("value") << 0 << "QString name = \"Ada\";" << "QString|name||\"Ada\"";
        QTest::addRow("braces") << 0 << "double level{0.5}" << "double|level||0.5";
        QTest::addRow("pointer") << 0 << "QObject *target" << "QObject *|target||";
        QTest::addRow("template") << 0 << "QMap<QString, int> marks" << "QMap<QString, int>|marks||";
        QTest::addRow("only a name") << 0 << "count" << "";
        QTest::addRow("function") << 1 << "int sum(int a, int b = 2) const;" << "int|sum|(int a, int b = 2)|";
        QTest::addRow("no type") << 1 << "start" << "void|start|()|";
        QTest::addRow("invokable") << 1 << "Q_INVOKABLE QList<int> all()" << "QList<int>|all|()|";
        QTest::addRow("signal") << 2 << "void done(const QString &result)" << "void|done|(const QString &result)|";
        QTest::addRow("no signal") << 2 << "done(" << "";
        QTest::addRow("capital") << 1 << "void Start()" << "";
        QTest::addRow("nonsense") << 1 << "}; int x" << "";
    }
    void members()
    {
        QFETCH(int, kind);
        QFETCH(QString, written);
        QFETCH(QString, what);
        const Members::Member m = Members::read(Members::Kind(kind), written);
        QCOMPARE(m.wrong.isEmpty(), !what.isEmpty());
        if (!what.isEmpty())
            QCOMPARE(QStringList({m.type, m.name, m.arguments, m.value}).join('|'_L1), what);
    }

    void addingToAClass()
    {
        QTextDocument h, c;
        h.setPlainText("#pragma once\n\n#include <QObject>\n\nclass A : public QObject\n{\n    Q_OBJECT\n    QML_ELEMENT\n    Q_PROPERTY(int b READ b CONSTANT) // yes\n\npublic:\n    using QObject::QObject;\n    int b() const { return 1; }\n\nprivate:\n    int m_x = 0;\n};\n"_L1);
        c.setPlainText("#include \"a.h\"\n"_L1);
        const auto add = [&](int kind, const QString &t, bool set = true) { return Members::add(&h, &c, "A"_L1, Members::read(Members::Kind(kind), t), set, {"QColor"_L1, "QObject"_L1}); };
        add(0, "QColor ink"_L1);
        QCOMPARE(h.toPlainText(), "#pragma once\n\n#include <QObject>\n#include <QColor>\n\nclass A : public QObject\n{\n    Q_OBJECT\n    QML_ELEMENT\n    Q_PROPERTY(int b READ b CONSTANT) // yes\n    Q_PROPERTY(QColor ink READ ink WRITE setInk NOTIFY inkChanged)\n\npublic:\n    using QObject::QObject;\n    int b() const { return 1; }\n"
                                  "    QColor ink() const { return m_ink; }\n    void setInk(const QColor &ink);\n\nsignals:\n    void inkChanged();\n\nprivate:\n    int m_x = 0;\n    QColor m_ink;\n};\n"_L1);
        QCOMPARE(c.toPlainText(), "#include \"a.h\"\n\nvoid A::setInk(const QColor &ink)\n{\n    if (m_ink == ink)\n        return;\n    m_ink = ink;\n    emit inkChanged();\n}\n"_L1);
        h.undo(); // all at once
        QVERIFY(!h.toPlainText().contains("ink"_L1));
        h.redo();
        const Members::Place p = add(1, "int sum(int a, int b = 2) const"_L1);
        QVERIFY(p.inCode && c.toPlainText().endsWith("\n\nint A::sum(int a, int b) const\n{\n    \n    return {};\n}\n"_L1));
        QCOMPARE(c.toPlainText().sliced(p.at, 5), "\n    "_L1);
        QVERIFY(h.toPlainText().contains("setInk(const QColor &ink);\n    Q_INVOKABLE int sum(int a, int b = 2) const;\n\nsignals:"_L1));
        add(2, "done()"_L1);
        QVERIFY(h.toPlainText().contains("    void inkChanged();\n    void done();\n\nprivate:"_L1));
        // A class with nothing in it, and no .cpp
        h.setPlainText("class B : public QObject\n{\n    Q_OBJECT\n};\n"_L1);
        Members::add(&h, nullptr, "B"_L1, Members::read(Members::Property, "bool on"_L1), false, {});
        QCOMPARE(h.toPlainText(), "class B : public QObject\n{\n    Q_OBJECT\n    Q_PROPERTY(bool on READ on NOTIFY onChanged)\n\npublic:\n    bool on() const { return m_on; }\n\nsignals:\n    void onChanged();\n\nprivate:\n    void setOn(bool on)\n    {\n        if (m_on == on)\n            return;\n        m_on = on;\n        emit onChanged();\n    }\n    bool m_on = false;\n};\n"_L1);
    }

    // From the toolbox: a class is begun and used in the page, and gets something new. All of it has to build
    void insertedFromTheToolbox()
    {
        if (!can)
            QSKIP("no compiler");
        write("tools/Main.qml"_L1, "import QtQuick\n\nItem {\n    width: 300; height: 500\n}\n");
        openFolder("tools"_L1);
        text->setProperty("cursorPosition", int(shown().indexOf("500"_L1) + 3));
        const auto entry = [&](const QString &does) {
            for (const QVariant &v : work->ownTools())
                if (v.toMap()["does"_L1] == does)
                    return true;
            return false;
        };
        QVERIFY(entry("new:0"_L1) && entry("new:3"_L1) && !entry("add:0"_L1));
        const char *names[] = {"Shop", "Order", "Basket", "Meter"};
        for (int i = 0; i < 4; ++i) {
            QVERIFY(QMetaObject::invokeMethod(window, "insertOwn", Q_ARG(QVariant, "new:"_L1 + QString::number(i))));
            QTest::qWait(300);
            if (i == 2)
                picture("cpp-insert"_L1);
            put(QString::fromLatin1(names[i]));
            QTest::keyClick(window, Qt::Key_Return);
            QTRY_VERIFY2(shown().contains(QString::fromLatin1(names[i]) + (i ? " {"_L1 : ".status"_L1)), qPrintable(shown()));
            QCOMPARE(work->current()->name(), "Main.qml"_L1); // it stays with the page
        }
        QTest::qWait(1000);
        QVERIFY2(ready(), qPrintable(trouble() + shown()));
        QCOMPARE(ask("basket.count + order.value + meter.width"_L1), QJsonValue(123));
        QVERIFY(entry("use:Basket"_L1));
        text->setProperty("cursorPosition", int(shown().size()));
        QVERIFY(QMetaObject::invokeMethod(window, "insertOwn", Q_ARG(QVariant, "use:Order"_L1)));
        QTRY_VERIFY(shown().contains("id: order2"_L1));
        // Into each of the classes
        for (const char *n : names) {
            work->openName(QString::fromLatin1(n) + ".h"_L1);
            QVERIFY(entry("add:0"_L1) && !entry("new:0"_L1));
            QCOMPARE(work->classHere(0), QString::fromLatin1(n));
            for (const auto &[kind, what] : {std::pair(0, "int extra = 5"_L1), std::pair(0, "QStringList names"_L1), std::pair(0, "QVariantMap more"_L1), std::pair(1, "QString hello(const QString &who, int times = 1) const"_L1), std::pair(1, "void nothing()"_L1), std::pair(2, "called(const QString &by)"_L1)}) {
                const QVariantMap r = work->addMember(kind, what, true);
                QVERIFY2(r["wrong"_L1].toString().isEmpty(), qPrintable(r["wrong"_L1].toString()));
            }
            QVERIFY(!work->addMember(0, "int extra"_L1, true)["wrong"_L1].toString().isEmpty());
        }
        QTest::qWait(1000);
        QVERIFY2(ready(), qPrintable(trouble()));
        QCOMPARE(ask("order.extra = 7; Shop.names = [\"a\", \"b\"]; [order.extra, basket.extra, meter.hello(\"x\"), Shop.names.length].join()"_L1), QJsonValue("7,5,,2"_L1));
        // Asked for by hand
        work->openName("Shop.cpp"_L1);
        QVERIFY(QMetaObject::invokeMethod(window, "addMember", Q_ARG(QVariant, 1)));
        QTest::qWait(300);
        put("int twice(int a)"_L1);
        picture("cpp-add"_L1);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(work->current()->name(), "Shop.cpp"_L1);
        QTRY_VERIFY2(now().contains("int Shop::twice(int a)\n{\n    |\n    return {};"_L1), qPrintable(now().right(300)));
        QVERIFY(work->saveAll());
    }

    // As on Android, and on a Mac without Qt
    void withoutACompiler()
    {
        qputenv("FACET_NO_COMPILER", "1");
        openFolder("app"_L1);
        work->buildCpp();
        QTRY_COMPARE(work->cpp(), int(Workspace::CppMissing));
        if (can) {
            // What was built is dropped with the folder it was for
            openFolder("their"_L1);
            openFolder("app"_L1);
        } else {
            QCOMPARE(work->newClass("Shop"_L1, 0), QString());
            work->openName("Main.qml"_L1);
        }
        QTRY_VERIFY_WITH_TIMEOUT(work->standIns() && work->session()->state() == Session::Running, 10000);
        QTRY_COMPARE_WITH_TIMEOUT(ask("Shop.status"_L1), QJsonValue("Ready"_L1), 5000);
        QCOMPARE(ask("Shop.sum(1, 1)"_L1), QJsonValue(0));
        QVERIFY(work->problem().isEmpty());
        qunsetenv("FACET_NO_COMPILER");
        work->buildCpp();
    }

    // ---- typing

    void closing_data()
    {
        QTest::addColumn<QString>("before");
        QTest::addColumn<QString>("typed");
        QTest::addColumn<QString>("after");
        QTest::addRow("brace") << "Item |" << "{" << "Item {|}";
        QTest::addRow("over it") << "Item |" << "{}" << "Item {}|";
        QTest::addRow("a block") << "Item |" << "{\nx: 1" << "Item {\n    x: 1|\n}";
        QTest::addRow("quotes") << "text: |" << "\"Hi\"" << "text: \"Hi\"|";
        QTest::addRow("empty text") << "text: |" << "\"\"" << "text: \"\"|";
        QTest::addRow("call") << "f|" << "(a[0], \"b\")" << "f(a[0], \"b\")|";
        QTest::addRow("taken back") << "f|" << "(\b" << "f|";
        QTest::addRow("quotes taken back") << "f(|)" << "\"\b" << "f(|)";
        QTest::addRow("not the letter") << "f|" << "(a\b\b" << "f|";
        QTest::addRow("before a word") << "|width" << "(" << "(|width";
        QTest::addRow("before a bracket") << "f(|)" << "[" << "f([|])";
        QTest::addRow("apostrophe") << "// don|" << "'" << "// don'|";
        QTest::addRow("in a comment") << "// see |" << "(\"" << "// see (\"|";
        QTest::addRow("in a text") << "a: \"x |\"" << "(" << "a: \"x (|\"";
        QTest::addRow("the end of a text") << "a: \"x|" << "\"" << "a: \"x\"|";
        QTest::addRow("apostrophe in a text") << "a: \"don|\"" << "'t" << "a: \"don't|\"";
        QTest::addRow("escaped") << "a: \"\\|\"" << "\"" << "a: \"\\\"|\"";
        QTest::addRow("only what came by itself") << "f(|)" << ")" << "f()|)";
        QTest::addRow("the other is there") << "Item |\n    x: 1\n}" << "{" << "Item {|\n    x: 1\n}";
        QTest::addRow("around") << "a: <b + c>" << "(" << "a: (<b + c>)";
        QTest::addRow("quotes around") << "a: <b>" << "\"" << "a: \"<b>\"";
        QTest::addRow("nested") << "a: |" << "[{\"b\": [1]}]" << "a: [{\"b\": [1]}]|";
        QTest::addRow("template") << "a: |" << "`x ${" << "a: `x ${|`";
    }
    void closing()
    {
        QFETCH(QString, before);
        QFETCH(QString, typed);
        QFETCH(QString, after);
        work->openName("Main.qml"_L1);
        text->forceActiveFocus();
        QVERIFY2(text->hasActiveFocus(), window->activeFocusItem() ? window->activeFocusItem()->metaObject()->className() : "nothing");
        for (const int how : {0, 1, 2}) {
            const qsizetype a = before.indexOf('<'_L1), b = before.indexOf('>'_L1);
            setText(a < 0 ? before : QString(before).remove('<'_L1).remove('>'_L1));
            if (a >= 0)
                QMetaObject::invokeMethod(text, "select", Q_ARG(int, int(a)), Q_ARG(int, int(b - 1)));
            const QString was = shown();
            how == 2 ? putAsAndroid(typed) : put(typed, how == 0);
            QCOMPARE(how == 2 ? now().remove('|'_L1).remove('<'_L1).remove('>'_L1) : now(), how == 2 ? QString(after).remove('|'_L1).remove('<'_L1).remove('>'_L1) : after);
            if (how == 2 && after.contains('|'_L1))
                QCOMPARE(now(), after);
            const QString then = shown();
            if (then == was)
                continue;
            QMetaObject::invokeMethod(text, "undo");
            QVERIFY(shown() != then);
            QMetaObject::invokeMethod(text, "redo");
            QCOMPARE(shown(), then);
        }
    }

    void closingCanBeOff()
    {
        window->setProperty("closing", false);
        work->setProperty("autoClose", false);
        setText("Item |"_L1);
        put("{\"("_L1);
        QCOMPARE(now(), "Item {\"(|"_L1);
        work->setProperty("autoClose", true);
    }

    void cppText()
    {
        if (!work->names().contains("Shop.cpp"_L1))
            QSKIP("there is no C++ file");
        work->openName("Shop.cpp"_L1);
        text->forceActiveFocus();
        setText("auto a = u|"_L1);
        put("\"x\"_s;"_L1);
        QCOMPARE(now(), "auto a = u\"x\"_s;|"_L1);
        setText("int n = 1|"_L1);
        put("'000;"_L1);
        QCOMPARE(now(), "int n = 1'000;|"_L1);
        setText("#include |"_L1);
        put("\"a.h\""_L1);
        QCOMPARE(now(), "#include \"a.h\"|"_L1);
        // Tidy Up
        setText("class A\n{\nQ_OBJECT\n  public:\n  int a;\n     signals:\nvoid b();\n};\n#if 1\nA::A()\n  : B(),\n    c(1)\n{\nif (x)\nfoo();\nelse\n bar();\nswitch (y) {\ncase 1:\nz();\nbreak;\n}\n}\n#endif\n"_L1);
        work->tidy(0, 0);
        QCOMPARE(shown(), "class A\n{\n    Q_OBJECT\npublic:\n    int a;\nsignals:\n    void b();\n};\n#if 1\nA::A()\n  : B(),\n    c(1)\n{\n    if (x)\n        foo();\n    else\n        bar();\n    switch (y) {\n    case 1:\n        z();\n        break;\n    }\n}\n#endif\n"_L1);
        work->close(work->current()); // as it was
    }

    void tidyByItself()
    {
        work->openName("Main.qml"_L1);
        text->forceActiveFocus();
        setText("Item {\n  x: 1 \n      y: 2\n}|"_L1);
        QVERIFY(work->save(work->current()));
        QVERIFY(read("app/Main.qml"_L1).contains("  x: 1 \n")); // only if one wants it
        work->setProperty("autoTidy", true);
        text->setProperty("cursorPosition", int(shown().indexOf(": 2"_L1)));
        QVERIFY(work->save(work->current()));
        QCOMPARE(QString::fromUtf8(read("app/Main.qml"_L1)), "Item {\n    x: 1\n    y: 2\n}"_L1);
        QCOMPARE(now(), "Item {\n    x: 1\n    y|: 2\n}"_L1);
        setText("Item {\n  x: 1\n"_L1); // something is missing: better not
        QVERIFY(work->save(work->current()));
        QCOMPARE(QString::fromUtf8(read("app/Main.qml"_L1)), "Item {\n  x: 1\n"_L1);
        // The bracket that closes
        setText("Item {\n    x: 1\n        |"_L1);
        put("}"_L1);
        QCOMPARE(now(), "Item {\n    x: 1\n}|"_L1);
        setText("Item {\n    x: 1\n        |"_L1);
        putAsAndroid("}"_L1);
        QCOMPARE(now(), "Item {\n    x: 1\n}|"_L1);
        // What is pasted
        setText("Row {\nText {\n  text: 1\n}\n}"_L1);
        QMetaObject::invokeMethod(text, "select", Q_ARG(int, 6), Q_ARG(int, 24));
        QMetaObject::invokeMethod(text, "copy");
        setText("Item {\n    Item {\n        |\n    }\n}\n"_L1);
        QTest::keySequence(window, QKeySequence::Paste);
        QCOMPARE(shown(), "Item {\n    Item {\n        Text {\n            text: 1\n        }\n    }\n}\n"_L1);
        work->setProperty("autoTidy", false);
    }

    void cleanupTestCase()
    {
        work->discard();
        window->setProperty("sure", true);
        engine.reset();
    }
};

QTEST_MAIN(tst_Cpp)
#include "tst_cpp.moc"
