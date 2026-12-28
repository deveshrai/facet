// SPDX-License-Identifier: GPL-3.0-or-later
#include "completer.h"
#include "toolbox.h"
#include "workspace.h"

#include <QDirIterator>
#include <QElapsedTimer>
#include <QProcess>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTextCursor>
#include <QTextDocument>

using namespace Qt::StringLiterals;

static const QString badge = u"import QtQuick\nRectangle {\n    id: me\n    property alias label: t.text\n    property int count\n    signal pressed(string how)\n    function blink() {}\n    Text { id: t }\n}\n"_s;
static QStringList warnings;

// What is offered while writing, the components of the toolbox, and the starter pages.
class tst_Code : public QObject
{
    Q_OBJECT

    static Completer::Result complete(QString text, bool asked = false)
    {
        const int at = int(text.indexOf(u'^'));
        text.remove(at, 1);
        Completer c(text, {u"Badge"_s, u"Main"_s}, [](const QString &n) { return n == "Badge"_L1 ? badge : QString(); });
        return c.at(at, asked);
    }
    static QStringList names(const Completer::Result &r)
    {
        QStringList n;
        for (const Offer &o : r.offers)
            n << o.name;
        return n;
    }
    // Loads it for real, in a window, and says what is wrong with it.
    static QString load(const QString &text, const QString &path = u"/tmp/Test.qml"_s)
    {
        QQmlEngine engine;
        warnings.clear();
        QObject::connect(&engine, &QQmlEngine::warnings, &engine, [](const QList<QQmlError> &e) { for (const QQmlError &w : e) warnings << w.toString(); });
        QQmlComponent c(&engine);
        c.setData(text.toUtf8(), QUrl::fromLocalFile(path));
        std::unique_ptr<QObject> o(c.create());
        if (!o)
            return c.errorString();
        QQuickWindow own;
        QQuickWindow *w = qobject_cast<QQuickWindow *>(o.get());
        if (auto *item = qobject_cast<QQuickItem *>(o.get())) {
            w = &own;
            own.resize(400, 800);
            item->setParentItem(own.contentItem());
            item->setSize(own.size());
        }
        if (w)
            w->show();
        QTest::qWait(30);
        const QString r = warnings.join(u'\n');
        o.reset();
        return r;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QQuickStyle::setStyle(u"Basic"_s);
    }

    void offers_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("first"); // empty: anything
        QTest::addColumn<QStringList>("with");
        QTest::addColumn<QStringList>("without");
        const auto page = [](const char *inside, const char *imports = "import QtQuick\nimport QtQuick.Controls\n") { return QString::fromUtf8(imports) + "Rectangle {\n    id: page\n    property int count: 0\n    property var many: []\n"_L1 + QString::fromUtf8(inside) + "\n}\n"_L1; };
        const QStringList none;

        QTest::newRow("property") << page("    wi^") << u"width"_s << QStringList{u"Window"_s} << none;
        QTest::newRow("own property") << page("    Text { text: co^ }") << u"count"_s << none << none;
        QTest::newRow("type") << page("    Bu^") << u"Button"_s << QStringList{u"BusyIndicator"_s} << none;
        QTest::newRow("type, humps") << page("    CL^") << u""_s << QStringList{u"ColumnLayout"_s} << none;
        QTest::newRow("small letters") << page("    recta^") << u"Rectangle"_s << none << none;
        QTest::newRow("of the folder") << page("    Bad^") << u"Badge"_s << none << none;
        QTest::newRow("not imported") << page("    ColumnL^") << u"ColumnLayout"_s << none << none;
        QTest::newRow("handler") << page("    Button { onCl^ }") << u"onClicked"_s << none << none;
        QTest::newRow("handler of the folder's") << page("    Badge { on^ }") << u"onPressed"_s << QStringList{u"onCountChanged"_s} << none;
        QTest::newRow("property of the folder's") << page("    Badge { ^ }") << u""_s << QStringList{u"label"_s, u"count"_s, u"radius"_s, u"anchors"_s} << QStringList{u"blink"_s};
        QTest::newRow("only once") << page("    Text { text: \"a\"; te^ }") << u""_s << none << QStringList{u"text"_s};
        QTest::newRow("bool") << page("    visible: ^") << u"true"_s << QStringList{u"false"_s} << none;
        QTest::newRow("bool, begun") << page("    visible: f^") << u"false"_s << none << none;
        QTest::newRow("enum") << page("    Text { horizontalAlignment: ^ }") << u"Text.AlignLeft"_s << QStringList{u"Text.AlignHCenter"_s} << none;
        QTest::newRow("enum, begun") << page("    Text { horizontalAlignment: AlignH^ }") << u"Text.AlignHCenter"_s << none << none;
        QTest::newRow("enum after the dot") << page("    Text { elide: Text.^ }") << u"ElideLeft"_s << QStringList{u"ElideRight"_s} << none;
        QTest::newRow("enum of Qt") << page("    MouseArea { cursorShape: Qt.Poi^ }") << u"PointingHandCursor"_s << none << none;
        QTest::newRow("enum of a base") << page("    transformOrigin: ^") << u"Item.TopLeft"_s << none << none;
        QTest::newRow("enum of a control") << page("    Button { display: ^ }") << u"AbstractButton.IconOnly"_s << none << none;
        QTest::newRow("enum in a label") << page("    Label { wrapMode: ^ }") << u""_s << QStringList{u"Text.WordWrap"_s} << none;
        QTest::newRow("weight") << page("    Text { font.weight: ^ }") << u"Font.Thin"_s << QStringList{u"Font.Bold"_s} << none;
        QTest::newRow("easing") << page("    NumberAnimation { easing.type: Easing.OutB^ }") << u"OutBack"_s << QStringList{u"OutBounce"_s} << none;
        QTest::newRow("group") << page("    anchors.^") << u"fill"_s << QStringList{u"centerIn"_s, u"margins"_s} << QStringList{u"objectName"_s, u"width"_s};
        QTest::newRow("font") << page("    Text { font.p^ }") << u"pixelSize"_s << QStringList{u"pointSize"_s} << none;
        QTest::newRow("group in brackets") << page("    anchors { ce^ }") << u"centerIn"_s << none << none;
        QTest::newRow("border") << page("    border.^") << u""_s << QStringList{u"color"_s, u"width"_s} << none;
        QTest::newRow("fill") << page("    Text { anchors.fill: pa^ }") << u"parent"_s << none << none;
        QTest::newRow("line") << page("    Text { id: a }\n    Text { anchors.top: ^ }") << u"parent.top"_s << QStringList{u"a.bottom"_s} << QStringList{u"parent.left"_s, u"page.top"_s};
        QTest::newRow("attached") << page("    Text { Layout.f^ }", "import QtQuick\nimport QtQuick.Layouts\n") << u"fillWidth"_s << QStringList{u"fillHeight"_s} << none;
        QTest::newRow("attached value") << page("    Text { Layout.alignment: ^ }", "import QtQuick\nimport QtQuick.Layouts\n") << u"Qt.AlignLeft"_s << none << none;
        QTest::newRow("attached handler") << page("    Component.on^") << u""_s << QStringList{u"onCompleted"_s} << none;
        QTest::newRow("keys") << page("    Keys.onP^") << u"onPressed"_s << none << none;
        QTest::newRow("id") << page("    Text { text: pa^ }") << u""_s << QStringList{u"page"_s, u"parent"_s} << none;
        QTest::newRow("members of an id") << page("    Text { text: page.^ }") << u""_s << QStringList{u"count"_s, u"width"_s, u"color"_s} << none;
        QTest::newRow("members of parent") << page("    Text { text: parent.c^ }") << u"count"_s << QStringList{u"color"_s} << none;
        QTest::newRow("deeper") << page("    Text { id: t }\n    width: t.font.pi^") << u"pixelSize"_s << none << none;
        QTest::newRow("folder's function") << page("    Badge { id: b }\n    TapHandler { onTapped: b.bl^ }") << u"blink"_s << none << none;
        QTest::newRow("folder's alias") << page("    Badge { id: b }\n    width: b.label.len^") << u"length"_s << none << none;
        QTest::newRow("in a function") << page("    function f(first, other) {\n        const local = 1\n        return lo^\n    }") << u"local"_s << none << none;
        QTest::newRow("arguments") << page("    function f(first, other) {\n        fi^\n    }") << u"first"_s << none << none;
        QTest::newRow("arrow's argument") << page("    TapHandler { onTapped: point => { po^ } }") << u"point"_s << none << none;
        QTest::newRow("in a handler") << page("    TapHandler { onTapped: { cou^ } }") << u"count"_s << none << none;
        QTest::newRow("in a condition") << page("    TapHandler { onTapped: if (cou^) }") << u"count"_s << none << none;
        QTest::newRow("Math") << page("    width: Math.ma^") << u"max"_s << none << none;
        QTest::newRow("console") << page("    TapHandler { onTapped: console.l^ }") << u"log"_s << none << none;
        QTest::newRow("Qt") << page("    TapHandler { onTapped: Qt.openU^ }") << u"openUrlExternally"_s << none << none;
        QTest::newRow("list") << page("    width: many.fil^") << u"filter"_s << none << none;
        QTest::newRow("import") << u"import QtQ^\n"_s << u"QtQml"_s << QStringList{u"QtQuick"_s, u"QtQuick.Controls"_s} << QStringList{u"QtQuick.Templates"_s};
        QTest::newRow("import, after a dot") << u"import QtQuick.^\n"_s << u"Controls"_s << QStringList{u"Layouts"_s} << none;
        QTest::newRow("first line") << u"im^"_s << u"import"_s << none << none;
        QTest::newRow("root") << u"import QtQuick\n\nRec^"_s << u"Rectangle"_s << none << none;
        QTest::newRow("type of a property") << page("    property st^") << u"string"_s << none << none;
        QTest::newRow("keyword") << page("    prop^") << u"property"_s << none << none;
        QTest::newRow("Behavior on") << page("    Behavior on wi^") << u"width"_s << none << none;
        QTest::newRow("color") << page("    color: \"stee^\"") << u"steelblue"_s << none << none;
        QTest::newRow("color, bare") << page("    color: steel^") << u"steelblue"_s << none << none;
        QTest::newRow("next line") << page("    color: \"red\"\n    he^") << u"height"_s << none << none;
        QTest::newRow("goes on") << page("    width: count +\n        co^") << u"count"_s << none << QStringList{u"console.log"_s};
        QTest::newRow("after a child") << page("    Text { text: \"a\" }\n    he^") << u"height"_s << none << none;
        QTest::newRow("unfinished above") << page("    Text {\n        text: \n        co^") << u""_s << QStringList{u"count"_s} << none;
        QTest::newRow("with as") << page("    C.Bu^", "import QtQuick\nimport QtQuick.Controls as C\n") << u"Button"_s << none << none;
        QTest::newRow("inline component") << page("    component Dot: Rectangle { property int size }\n    Dot { si^ }") << u"size"_s << none << none;
        QTest::newRow("list of states") << page("    states: [\n        St^\n    ]") << u"State"_s << none << none;
        QTest::newRow("delegate") << page("    ListView { delegate: It^ }") << u"Item"_s << QStringList{u"ItemDelegate"_s} << none;
    }
    void offers()
    {
        QFETCH(QString, text);
        QFETCH(QString, first);
        QFETCH(QStringList, with);
        QFETCH(QStringList, without);
        const QStringList n = names(complete(text));
        const QString all = n.mid(0, 25).join(u' ');
        if (first.isEmpty())
            QVERIFY(!n.isEmpty());
        else
            QVERIFY2(n.value(0) == first, qPrintable(all));
        for (const QString &w : with)
            QVERIFY2(n.contains(w), qPrintable(w + ": "_L1 + all));
        for (const QString &w : without)
            QVERIFY2(!n.contains(w), qPrintable(w + ": "_L1 + all));
    }

    void silence_data()
    {
        QTest::addColumn<QString>("text");
        for (const char *t : {"    // wid^", "    /* wid^ */", "    Text { text: \"wid^\" }", "    width: 12^", "    id: wid^", "    property int wid^", "    function wid^",
                              "    TapHandler { onTapped: { const wid^ } }", "    width: ^", "    Text { text: ^ }", "    color: \"red\"^"})
            QTest::newRow(t) << "import QtQuick\nItem {\n"_L1 + QString::fromUtf8(t) + "\n}\n"_L1;
    }
    void silence()
    {
        QFETCH(QString, text);
        const auto r = complete(text);
        QVERIFY2(r.offers.isEmpty() || !r.sure, qPrintable(names(r).mid(0, 20).join(u' ')));
        if (!r.sure) // a choice that Return leaves alone, and no long list
            QVERIFY(r.offers.size() <= 40);
    }

    void whatIsWritten()
    {
        const auto insert = [](const QString &t, const QString &name) {
            for (const Offer &o : complete(t).offers)
                if (o.name == name)
                    return o.insert + (o.import.isEmpty() ? QString() : " <"_L1 + o.import + '>'_L1);
            return u"(none)"_s;
        };
        const auto in = [](const char *t) { return "import QtQuick\nItem {\n    "_L1 + QString::fromUtf8(t) + "\n}\n"_L1; };
        QCOMPARE(insert(in("wid^"), u"width"_s), "width: "_L1);
        QCOMPARE(insert(in("wid^: 3"), u"width"_s), "width"_L1);
        QCOMPARE(insert(in("anch^"), u"anchors"_s), "anchors."_L1);
        QCOMPARE(insert(in("sta^"), u"states"_s), "states: [\n    |\n]"_L1);
        QCOMPARE(insert(in("Rect^"), u"Rectangle"_s), "Rectangle {\n    |\n}"_L1);
        QCOMPARE(insert(in("Rect^ {"), u"Rectangle"_s), "Rectangle"_L1);
        QCOMPARE(insert(in("Butt^"), u"Button"_s), "Button {\n    |\n} <QtQuick.Controls>"_L1);
        QCOMPARE(insert(in("Layou^"), u"Layout"_s), "Layout. <QtQuick.Layouts>"_L1);
        QCOMPARE(insert(in("MouseArea { onCli^ }"), u"onClicked"_s), "onClicked: (mouse) => |"_L1);
        QCOMPARE(insert(in("color: \"stee^\""), u"steelblue"_s), "(none)"_L1); // an Item has no color
        QCOMPARE(insert(in("Text { color: stee^ }"), u"steelblue"_s), "\"steelblue\""_L1);
    }

    void neverBreaks() // at any place in any text, whole or cut off
    {
        QStringList texts{badge};
        for (QDirIterator d(u":/qt/qml/Facet/pages"_s, {u"*.qml"_s}, QDir::Files); d.hasNext();) {
            QFile f(d.next());
            QVERIFY(f.open(QIODevice::ReadOnly));
            texts << QString::fromUtf8(f.readAll());
        }
        QRandomGenerator dice(7);
        for (int i = 0; i < 1500; ++i) {
            QString t = texts[dice.bounded(texts.size())];
            if (i % 3 == 0)
                t.truncate(dice.bounded(t.size()));
            for (int k = i % 5; k > 0 && !t.isEmpty(); --k) {
                const int at = int(dice.bounded(t.size()));
                if (dice.bounded(2))
                    t.remove(at, dice.bounded(1, 6));
                else
                    t.insert(at, QString(u"{}[]():;.\"'/*\n\\`"[dice.bounded(15)]));
            }
            const int at = int(dice.bounded(t.size() + 1));
            Completer c(t, {u"Badge"_s}, [](const QString &) { return badge; });
            const auto r = c.at(at, i % 2);
            QVERIFY(r.from <= at && r.from >= 0);
            QTextDocument d;
            d.setPlainText(t);
            const Tool &tool = Tool::all()[dice.bounded(Tool::all().size())];
            const int end = insertCode(&d, t, at, tool.code, tool.modules);
            QVERIFY(end >= 0 && end <= d.toPlainText().size());
            d.undo();
            QCOMPARE(d.toPlainText(), t);
        }
    }

    void fast()
    {
        QFile f(u":/qt/qml/Facet/pages/Dashboard.qml"_s);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QString one = QString::fromUtf8(f.readAll());
        QString t = one;
        while (t.count(u'\n') < 3000)
            t.insert(t.lastIndexOf(u'}'), one.sliced(one.indexOf("Page {"_L1)));
        const int at = int(t.lastIndexOf(u'}'));
        t.insert(at, "\n    wi"_L1);
        complete(badge + u'^'); // the types are read the first time
        QElapsedTimer clock;
        clock.start();
        Completer c(t, {}, {});
        QVERIFY(!c.at(at + 7, false).offers.isEmpty());
        qInfo("%lld ms for %lld lines", clock.elapsed(), qint64(t.count(u'\n')));
        QVERIFY(clock.elapsed() < 400);
    }

    void places_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("result");
        QTest::newRow("empty line") << u"import QtQuick\nItem {\n    ^\n}\n"_s << u"import QtQuick\nItem {\n    X {\n        y: 1\n    }^\n}\n"_s;
        QTest::newRow("empty line without spaces") << u"import QtQuick\nItem {\n^\n}\n"_s << u"import QtQuick\nItem {\n    X {\n        y: 1\n    }^\n}\n"_s;
        QTest::newRow("after the line") << u"import QtQuick\nItem {\n    wid^th: 3\n    height: 4\n}\n"_s << u"import QtQuick\nItem {\n    width: 3\n    X {\n        y: 1\n    }^\n    height: 4\n}\n"_s;
        QTest::newRow("in the inner one") << u"import QtQuick\nItem {\n    Item {^\n    }\n}\n"_s << u"import QtQuick\nItem {\n    Item {\n        X {\n            y: 1\n        }^\n    }\n}\n"_s;
        QTest::newRow("after a child on one line") << u"import QtQuick\nItem {\n    Text { te^xt: \"a\" }\n}\n"_s << u"import QtQuick\nItem {\n    Text { text: \"a\" }\n    X {\n        y: 1\n    }^\n}\n"_s;
        QTest::newRow("not in a function") << u"import QtQuick\nItem {\n    function f() {\n        ^\n    }\n}\n"_s << u"import QtQuick\nItem {\n    function f() {\n        \n    }\n    X {\n        y: 1\n    }^\n}\n"_s;
        QTest::newRow("not in a value") << u"import QtQuick\nItem {\n    width: 1 ^+\n        2\n}\n"_s << u"import QtQuick\nItem {\n    width: 1 +\n        2\n    X {\n        y: 1\n    }^\n}\n"_s;
        QTest::newRow("from the top") << u"^import QtQuick\nItem {\n    x: 1\n}\n"_s << u"import QtQuick\nItem {\n    x: 1\n    X {\n        y: 1\n    }^\n}\n"_s;
        QTest::newRow("from the end") << u"import QtQuick\nItem {\n    x: 1\n}\n^"_s << u"import QtQuick\nItem {\n    x: 1\n    X {\n        y: 1\n    }^\n}\n"_s;
        QTest::newRow("all on one line") << u"import QtQuick\nItem { ^}\n"_s << u"import QtQuick\nItem { \n    X {\n        y: 1\n    }^\n}\n"_s;
        QTest::newRow("nothing yet") << u"^"_s << u"import QtQuick\n\nX {\n    y: 1\n}^\n"_s;
        QTest::newRow("only imports") << u"import QtQuick\n^"_s << u"import QtQuick\n\nX {\n    y: 1\n}^\n"_s;
        QTest::newRow("import missing") << u"import QtQml\nItem {\n    ^\n}\n"_s << u"import QtQml\nimport QtQuick\nItem {\n    X {\n        y: 1\n    }^\n}\n"_s;
        QTest::newRow("no imports, a pragma") << u"pragma ComponentBehavior: Bound\nItem {\n    ^\n}\n"_s << u"pragma ComponentBehavior: Bound\nimport QtQuick\n\nItem {\n    X {\n        y: 1\n    }^\n}\n"_s;
        QTest::newRow("after a comment") << u"import QtQuick\nItem {\n    x: 1 // o^ne\n}\n"_s << u"import QtQuick\nItem {\n    x: 1 // one\n    X {\n        y: 1\n    }^\n}\n"_s;
        QTest::newRow("before the closing one") << u"import QtQuick\nItem {\n    x: 1\n^}\n"_s << u"import QtQuick\nItem {\n    x: 1\n    X {\n        y: 1\n    }^\n}\n"_s;
    }
    void places()
    {
        QFETCH(QString, text);
        QFETCH(QString, result);
        const int at = int(text.indexOf(u'^'));
        text.remove(at, 1);
        QTextDocument d;
        d.setPlainText(text);
        const int end = insertCode(&d, text, at, u"X {\n    y: 1\n}"_s, {u"QtQuick"_s});
        QCOMPARE(d.toPlainText().insert(end, u'^'), result);
        d.undo();
        QCOMPARE(d.toPlainText(), text);
    }

    void twice() // the same component again must not have the same names
    {
        for (const Tool &t : Tool::all()) {
            QTextDocument d;
            d.setPlainText(u"import QtQuick\n\nRectangle {\n    width: 400\n    height: 800\n}\n"_s);
            int at = 40;
            for (int i = 0; i < 3; ++i)
                at = insertCode(&d, d.toPlainText(), at, t.code, t.modules);
            const QString wrong = load(d.toPlainText());
            QVERIFY2(wrong.isEmpty(), qPrintable(t.name + ":\n"_L1 + wrong + '\n'_L1 + d.toPlainText()));
        }
    }

    void tools_data()
    {
        QTest::addColumn<int>("index");
        QVERIFY(Tool::all().size() > 80);
        for (int i = 0; i < Tool::all().size(); ++i)
            QTest::newRow(qPrintable(Tool::all()[i].name)) << i;
    }
    void tools()
    {
        QFETCH(int, index);
        const Tool &t = Tool::all()[index];
        QVERIFY(!t.about.isEmpty() && !t.group.isEmpty() && !t.code.isEmpty());
        for (const char *style : {"import QtQuick.Controls.Basic\n", "import QtQuick.Controls.Material\n", "import QtQuick.Controls.Fusion\n"}) {
            QTextDocument d;
            d.setPlainText("import QtQuick\n"_L1 + QString::fromLatin1(style) + "\nRectangle {\n    width: 400\n    height: 800\n}\n"_L1);
            insertCode(&d, d.toPlainText(), 90, t.code, t.modules);
            const QString wrong = load(d.toPlainText());
            QVERIFY2(wrong.isEmpty(), qPrintable(wrong + '\n'_L1 + d.toPlainText()));
        }
    }

    void pages_data()
    {
        QTest::addColumn<int>("index");
        const QVariantList all = Workspace().pages();
        QCOMPARE(all.size(), 12);
        for (int i = 0; i < all.size(); ++i)
            QTest::newRow(qPrintable(all[i].toMap()["name"_L1].toString())) << i;
    }
    void drafts()
    {
        const QDir kept(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/Drafts"_L1);
        QDir(kept).removeRecursively();
        const auto count = [&kept] { return kept.exists() ? kept.entryList(QDir::Dirs | QDir::NoDotAndDotDot).size() : 0; };
        QTemporaryDir temporary;
        const QDir dir(QFileInfo(temporary.path()).canonicalFilePath());
        const auto write = [&dir](const QString &name, const QByteArray &t) {
            QFile f(dir.filePath(name));
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write(t) == t.size());
        };
        const auto read = [&dir](const QString &name) {
            QFile f(dir.filePath(name));
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        };
        const auto type = [](Workspace &w, const QString &t) { QTextCursor(w.current()->text()).insertText(t); };
        const QStringList both{u"A.qml"_s, u"B.qml"_s};
        write(u"A.qml"_s, "import QtQuick\r\nItem {}\r\n");
        write(u"B.qml"_s, "import QtQuick\nText { text: \"\u00a0ü\u2028\" }\n");
        write(u"C.qml"_s, "import QtQuick\nItem {}\n");

        auto w = std::make_unique<Workspace>();
        QVERIFY(w->open(QUrl::fromLocalFile(dir.path())));
        QCOMPARE(w->restore(), QStringList());
        QCOMPARE(count(), 0); // nothing is written without a need
        w->openName(u"A.qml"_s);
        type(*w, u"// one\n"_s);
        QTRY_COMPARE(count(), 1);
        QTest::qWait(20);
        w->openName(u"B.qml"_s);
        type(*w, u"// two\n"_s);
        w->rememberCursor(5);
        const QString a = w->files()[0]->plain(), b = w->current()->plain();

        { // Another Facet at the same time leaves them alone
            Workspace other;
            QCOMPARE(other.restore(), QStringList());
        }
        w.reset(); // ended, just after the last key
        QCOMPARE(read(u"A.qml"_s), "import QtQuick\r\nItem {}\r\n"_ba);

        w = std::make_unique<Workspace>();
        QCOMPARE(w->restore(), both);
        QCOMPARE(count(), 1); // now they're this one's
        QCOMPARE(w->folder(), dir.path());
        QCOMPARE(w->current()->name(), "B.qml"_L1); // written in last
        QCOMPARE(w->current()->cursor, 5);
        QCOMPARE(w->current()->plain(), b);
        QVERIFY(w->current()->modified());
        QCOMPARE(w->files()[0]->plain(), a);
        QTextCursor at(w->current()->text());
        at.movePosition(QTextCursor::End);
        w->current()->text()->undo(&at); // leads to what's in the file
        QVERIFY(!w->current()->modified());
        QCOMPARE(w->current()->plain(), QString::fromUtf8(read(u"B.qml"_s)));
        QCOMPARE(at.position(), 0); // and to the place
        w.reset();

        // Both had changed since: here, and by another program
        write(u"A.qml"_s, "import QtQuick\r\nRectangle {}\r\n");
        w = std::make_unique<Workspace>();
        QVERIFY(w->open(QUrl::fromLocalFile(dir.filePath(u"A.qml"_s)))); // it's open already, as it is on the disk
        QCOMPARE(w->restore(), QStringList(u"A.qml"_s));
        QCOMPARE(w->files().size(), 1);
        QCOMPARE(w->current()->plain(), a);
        w.reset(); // and that isn't forgotten the next time either
        w = std::make_unique<Workspace>();
        QCOMPARE(w->restore(), QStringList(u"A.qml"_s));
        QVERIFY(!w->save(w->current()));
        QVERIFY(w->problem().contains("another program"_L1));
        QCOMPARE(read(u"A.qml"_s), "import QtQuick\r\nRectangle {}\r\n"_ba);
        QVERIFY(w->save(w->current()));
        QCOMPARE(read(u"A.qml"_s), "// one\r\nimport QtQuick\r\nItem {}\r\n"_ba);
        w.reset();
        QCOMPARE(count(), 0); // saved: no draft

        // The file has gone, and the program was killed: its lock is still there
        w = std::make_unique<Workspace>();
        QVERIFY(w->open(QUrl::fromLocalFile(dir.filePath(u"C.qml"_s))));
        type(*w, u"// three\n"_s);
        QTRY_COMPARE(count(), 1);
        QTest::qWait(20);
        QProcess ended;
        ended.start(u"/bin/sh"_s, {u"-c"_s, u"exit"_s});
        QVERIFY(ended.waitForStarted());
        const QByteArray pid = QByteArray::number(ended.processId());
        ended.waitForFinished();
        const QString mine = kept.filePath(kept.entryList(QDir::Dirs | QDir::NoDotAndDotDot).constFirst()), dead = kept.filePath(u"dead"_s);
        QVERIFY(QDir().mkpath(dead));
        for (const QString &f : QDir(mine).entryList(QDir::Files))
            QVERIFY(QFile::copy(mine + '/'_L1 + f, dead + '/'_L1 + f));
        QFile lock(dead + "/lock"_L1);
        QVERIFY(lock.open(QIODevice::ReadWrite));
        const QByteArray l = lock.readAll();
        QVERIFY(l.startsWith(QByteArray::number(QCoreApplication::applicationPid()) + '\n'));
        lock.resize(0);
        lock.write(pid + l.sliced(l.indexOf('\n')));
        lock.close();
        w->discard();
        w.reset();
        QCOMPARE(count(), 1); // only the killed one's
        QVERIFY(QFile::remove(dir.filePath(u"C.qml"_s)));
        w = std::make_unique<Workspace>();
        QCOMPARE(w->restore(), QStringList(u"C.qml"_s));
        QVERIFY(w->current()->modified());
        QVERIFY(w->save(w->current()));
        QCOMPARE(read(u"C.qml"_s), "// three\nimport QtQuick\nItem {}\n"_ba);

        // Closing without saving
        type(*w, u"// four\n"_s);
        QTest::qWait(600);
        w->close(w->current());
        w.reset();
        QCOMPARE(count(), 0);
        w = std::make_unique<Workspace>();
        QCOMPARE(w->restore(), QStringList());
    }

    void pages()
    {
        QFETCH(int, index);
        QTemporaryDir dir;
        Workspace w;
        {
            QFile f(dir.filePath(u"First.qml"_s));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("import QtQuick\nItem {}\n");
        }
        QVERIFY(w.open(QUrl::fromLocalFile(dir.path())));
        QVERIFY(!w.newFile(u"small"_s, index).isEmpty());
        QVERIFY(!w.newFile(u"First"_s, index).isEmpty());
        QCOMPARE(w.freeName(u"First"_s), "First2"_L1);
        QCOMPARE(w.newFile(u"Second"_s, index), QString());
        QCOMPARE(w.current()->name(), "Second.qml"_L1);
        QVERIFY(w.names().contains("Second.qml"_L1));
        const QVariantMap page = w.pages()[index].toMap();
        QVERIFY(QFile::exists(':'_L1 + QUrl(page["picture"_L1].toString()).path()));
        const QString wrong = load(w.current()->plain());
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
    }
};

QTEST_MAIN(tst_Code)
#include "tst_code.moc"
