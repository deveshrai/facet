# Tutorial 8: a page with C++ behind it

*About 25 minutes. After [tutorial 2](2-profile-card.md). It helps if you've seen some C++.*

A page that tells how long a text takes to read, and which words come up most. The page is QML; the counting is done by a class
in C++. That's how most Qt apps are made: QML for what one sees, C++ for the work.

<img src="../pictures/t8-end.png" width="360" alt="The finished page">

**On a Mac,** Facet builds the C++ as you write and runs it in the preview. For that it needs two things that Qt developers have anyway:

- Apple's command line tools: `xcode-select --install` in the Terminal
- Qt 6.12 for macOS, from [Qt's installer](https://www.qt.io/download-qt-installer-oss), in its usual place, `~/Qt`

**On Android** there's no compiler. The preview has *stand-ins* there: the class is known with all it has, but its functions do nothing. You can design the
page like that, and then [let Quarry build it](#7-into-an-app).

## 1. The page, with made-up numbers

Make a folder, open it, and begin a page *Main* with *New… › Blank*:

<!-- file: Main.qml -->
```qml
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

Pane {
    id: page
    width: 390
    height: 700

    component Number: ColumnLayout {
        property alias value: value.text
        property alias about: about.text
        Label { id: value; font.pixelSize: 30; horizontalAlignment: Text.AlignHCenter; Layout.fillWidth: true }
        Label { id: about; opacity: 0.6; horizontalAlignment: Text.AlignHCenter; Layout.fillWidth: true }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 16

        TextArea {
            id: field
            Layout.fillWidth: true
            Layout.preferredHeight: 240
            wrapMode: TextArea.Wrap
            placeholderText: "Write or paste a text"
        }
        RowLayout {
            Layout.fillWidth: true
            uniformCellSizes: true
            Number { value: "120"; about: "words"; Layout.fillWidth: true }
            Number { value: "9"; about: "sentences"; Layout.fillWidth: true }
            Number { value: "0.6"; about: "minutes"; Layout.fillWidth: true }
        }
        Item { Layout.fillHeight: true }
    }
}
```

<!-- samples: 8 Reading time -->

## 2. A class

*File › New C++ Class…* shows four kinds:

| | |
|---|---|
| **One for the app** | There's only one, and all pages use it by its name: `Backend.start(5)` |
| **Object** | A page makes its own, as many as it likes: `Thing { value: 20 }` |
| **List** | Rows for a `ListView`, which are added and removed one by one |
| **Drawn item** | Something to see, painted in C++ |

Take *Object*, call it `TextStats`, and press *Create*. There are two new files: `TextStats.h` says what the class has, and `TextStats.cpp` how it's done. They're a working example.
The line at the bottom says *Building the C++…* for a moment, and then the class can be used.

Replace what's in `TextStats.h`:

<!-- text: TextStats.h -->
```cpp
#pragma once

#include <QObject>
#include <QVariant>
#include <qqmlregistration.h>

// Counts what is in a text
class TextStats : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(int words READ words NOTIFY textChanged)
    Q_PROPERTY(int sentences READ sentences NOTIFY textChanged)
    Q_PROPERTY(double minutes READ minutes NOTIFY textChanged)
    Q_PROPERTY(QVariantList often READ often NOTIFY textChanged)

public:
    using QObject::QObject;

    QString text() const { return m_text; }
    void setText(const QString &text);

    int words() const { return m_words; }
    int sentences() const { return m_sentences; }
    double minutes() const { return m_words / 200.0; }
    QVariantList often() const { return m_often; }

    Q_INVOKABLE QString tidied() const;

signals:
    void textChanged();

private:
    QString m_text;
    int m_words = 0;
    int m_sentences = 0;
    QVariantList m_often;
};
```

What makes it a part of QML:

- **`Q_OBJECT` and `QML_ELEMENT`:** pages can write `TextStats { }`.
- **`Q_PROPERTY`:** a property. `READ` names the function that tells the value, `WRITE` the one that takes a new one. Without `WRITE`, pages can only read it.
- **`NOTIFY`:** the signal that says it has changed. Every binding to the property then looks again. If you forget it, or don't `emit` it, the page keeps the old value.
- **`Q_INVOKABLE`:** a function that pages may call.

The line at the bottom is red now. *TextStats::setText(QString const&) is declared, but its code is missing*, or that some name isn't known any more in the `.cpp`. That's the next step.

## 3. The work

Press **F4**, or choose *Code › Go to Its .cpp*, and replace that file, too:

<!-- text: TextStats.cpp -->
```cpp
#include "TextStats.h"

#include <QHash>
#include <QRegularExpression>

void TextStats::setText(const QString &text)
{
    if (text == m_text)
        return; // nothing to tell
    m_text = text;
    m_words = 0;
    m_sentences = 0;
    m_often.clear();

    static const QRegularExpression word("[\\w'’]+", QRegularExpression::UseUnicodePropertiesOption);
    QHash<QString, int> times;
    for (const QRegularExpressionMatch &m : word.globalMatch(text)) {
        ++m_words;
        if (m.capturedLength() > 3) // not "the" and "and"
            ++times[m.captured().toLower()];
    }

    static const QRegularExpression end("[.!?…]+(\\s|$)");
    m_sentences = text.count(end);

    QStringList all = times.keys();
    std::sort(all.begin(), all.end(), [&](const QString &a, const QString &b) {
        return times[a] != times[b] ? times[a] > times[b] : a < b;
    });
    for (const QString &w : all.mid(0, 5))
        m_often << QVariantMap{{"word", w}, {"times", times[w]}};

    emit textChanged();
}

// One space between words, and a capital letter at the beginning of each sentence
QString TextStats::tidied() const
{
    QString r = m_text.simplified();
    bool begins = true;
    for (QChar &c : r) {
        if (begins && c.isLetter()) {
            c = c.toUpper();
            begins = false;
        } else if (c == '.' || c == '!' || c == '?') {
            begins = true;
        }
    }
    return r;
}
```

After a moment the red line is gone. You didn't press anything to build it, and you didn't have to save.

## 4. The page asks the class

Back in `Main.qml`, make one, and let the numbers come from it. When you type `stats.` you get suggestions: Facet has read them from the `.h` file.

<!-- text: Main.qml -->
```js
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

Pane {
    id: page
    width: 390
    height: 700

    TextStats {
        id: stats
        text: field.text
    }

    component Number: ColumnLayout {
        property alias value: value.text
        property alias about: about.text
        Label { id: value; font.pixelSize: 30; horizontalAlignment: Text.AlignHCenter; Layout.fillWidth: true }
        Label { id: about; opacity: 0.6; horizontalAlignment: Text.AlignHCenter; Layout.fillWidth: true }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 16

        TextArea {
            id: field
            Layout.fillWidth: true
            Layout.preferredHeight: 240
            wrapMode: TextArea.Wrap
            placeholderText: "Write or paste a text"
            text: "the sea was calm.  the boats lay in the harbor, and the sea birds sat on the boats. nobody was in a hurry."
        }
        Button {
            text: "Tidy up"
            onClicked: field.text = stats.tidied()
        }
        RowLayout {
            Layout.fillWidth: true
            uniformCellSizes: true
            Number { value: stats.words; about: "words"; Layout.fillWidth: true }
            Number { value: stats.sentences; about: "sentences"; Layout.fillWidth: true }
            Number { value: stats.minutes.toFixed(1); about: "minutes"; Layout.fillWidth: true }
        }
        Repeater {
            model: stats.often
            RowLayout {
                required property var modelData
                Layout.fillWidth: true
                spacing: 12
                Label { text: parent.modelData.word; Layout.preferredWidth: 110; elide: Text.ElideRight }
                ProgressBar { value: parent.modelData.times / stats.often[0].times; Layout.fillWidth: true }
                Label { text: parent.modelData.times }
            }
        }
        Item { Layout.fillHeight: true }
    }
}
```

Write into the field in the preview: the numbers follow each letter. All three ways between a page and C++ are in there:

- **The page sets a property:** `text: field.text` calls `setText()` each time the field changes.
- **The page shows a property:** `value: stats.words` is read again after `emit textChanged()`.
- **The page calls a function:** `stats.tidied()` when the button is pressed.

There's a fourth, the other way round: **the class says that something has happened.** Add a signal such as `void tooLong();` below `signals:`, `emit tooLong();` where it's
the case, and the page can write `onTooLong: …` in `TextStats { }`.

**Go to where it's made:** put the cursor on `tidied` and press **F12**.

## 5. When it's wrong

In `TextStats.cpp`, change `m_words = 0;` to `m_word = 0;`. The status line names the file and the line, and a click goes there. The preview goes on with the version before.
Change it back.

What you write with `qDebug() << m_words;` shows in *Messages*, as `console.log` does. It needs `#include <QDebug>`.

If the C++ crashes, only the preview does. It comes back by itself, and Facet and your text aren't affected.

## 6. Data that isn't there yet

The page and the class can be made by two people, or on two days: as long as the `.h` file says what there will be, the page can be written. It's also what makes the
stand-ins on Android useful.

## 7. Into an app

*File › Export as Qt Project…* takes the C++ along. The project has the pages in `qml`, the classes in `src`, and a `CMakeLists.txt` that names them all.
Open it in Quarry on Android, or in Qt Creator, choose *Configure Project*, and press the green arrow.

To go on in Facet, open the project's folder. [Tutorial 7](7-into-an-app.md) explains what's in it.

## Try it yourself

- A property `language` that's guessed from the words that come up most.
- *New C++ Class… › List* for texts that are kept, with a `ListView` to choose from.
- *New C++ Class… › Drawn item* in place of the `ProgressBar`.

**Back to** [the manual](../MANUAL.md) · [all tutorials](README.md)
