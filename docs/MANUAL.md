# Facet's manual

Facet is an editor for QML with a live preview: you change the text, and the interface changes with it. This manual is about all of
it, for Facet 0.6 on the Mac and on Android.

**Other places to look:** the [tutorials](tutorials/README.md) make eight things from an empty page to the end. The
[API reference](reference/README.md) lists what there is to write in QML.

## Contents

**Getting started**
[What Facet is for](#what-facet-is-for) · [Installing](#installing) · [The first five minutes](#the-first-five-minutes) · [The window](#the-window) ·
[QML in ten minutes](#qml-in-ten-minutes)

**Working**
[Files and folders](#files-and-folders) · [New pages](#new-pages) · [Writing](#writing) · [The menu in the text](#the-menu-in-the-text) · [Suggestions](#suggestions) · [Components](#components) ·
[Finding](#finding)

**The preview**
[Showing a page](#showing-a-page) · [Sizes and colors](#sizes-and-colors) · [What stays](#what-stays) · [Mistakes](#mistakes) ·
[Messages from your page](#messages-from-your-page) · [Crashes and hangs](#crashes-and-hangs) · [What it can't show](#what-it-cant-show)

**Getting on**
[Organizing a project](#organizing-a-project) · [C++ behind the pages](#c-behind-the-pages) · [Recipes](#recipes) · [Exporting a Qt project](#exporting-a-qt-project) · [Together with Quarry and Qt Creator](#together-with-quarry-and-qt-creator)

**To look things up**
[On Android](#on-android) · [Keys](#keys) · [All components](#all-components) · [When something doesn't work](#when-something-doesnt-work) ·
[What Facet does with your data](#what-facet-does-with-your-data) · [What's missing](#whats-missing) · [Getting help](#getting-help)

---

# Getting started

## What Facet is for

QML is the language Qt describes interfaces with. An app built with it usually has to be compiled and started to see what a change
does. With Facet you see it while you type.

It's good for

- **designing** pages and components of an app, on a computer or right on the device,
- **trying** things out: an animation, a layout, an idea,
- **learning** QML, since every step shows at once,
- **C++ behind the pages**: it's built and run in the preview, too, also on a phone.

It isn't for building apps that can be installed. Your files are plain QML and C++, so you take them into a Qt project for that, with
[Quarry](https://github.com/deveshrai/quarry) on Android, or with Qt Creator on a computer.
[Below](#together-with-quarry-and-qt-creator) is how they work together.

## Installing

All versions are on the [releases page](https://github.com/deveshrai/facet/releases).

### On a Mac

You need macOS 14.4 or newer. One download is for Macs with Apple and with Intel processors, though nobody has told us yet how it does on Intel.

1. Download the `.dmg` file, open it, and drag Facet to *Applications*.
2. Open it. The first time the Mac refuses, because the app isn't signed by Apple.
3. Open *System Settings › Privacy & Security*, scroll down to the message about Facet, and choose *Open Anyway*.

After that it opens like any other app.

### On Android

You need Android 9 or newer, and a device with an arm64 processor, which nearly all have.

1. Download the `.apk` file on the device and open it.
2. Android asks whether your browser or file manager may install apps. Allow it.
3. The first time you open a folder, Facet asks for *All files access*. Android shows a switch for it. Turn it on and go back.

If you've built Facet yourself with Quarry on the same device, uninstall that one first. It's signed with another key, and Android
won't replace one by the other.

### On Googlebook OS

It's built on Android, so the same APK is meant for Googlebooks with an arm64 processor. That hasn't been tried yet. There is no download
for the ones with Intel processors; [the README](../README.md#for-googlebooks-with-intel-processors) tells how to build one.

### Updating and removing

Install the new version over the old one. Your files and settings stay. To remove Facet, delete the app.
[What Facet does with your data](#what-facet-does-with-your-data) lists the few things it leaves on a Mac.

## The first five minutes

The first time, Facet opens a sample: `Counter.qml`, a page with a number and a button. On a computer the preview opens beside it. On
Android, press **Preview**.

1. **Change something you see.** Find `color: "#4fd1c5"` and change it to `color: "tomato"`. The number turns red as soon as the text
   is right.
2. **Use the page.** Press **+** in the preview a few times.
3. **Change something else,** the `96` in `font.pixelSize: 96` for example. The number has another size and still says what it said. Your
   page starts anew with each change, but Facet gives it back what it had made of itself.
4. **Make a mistake.** Delete the `"` after `tomato`. The line at the bottom turns red and says what's wrong; the preview
   goes on with the last version that worked. Put it back.
5. **Let Facet write.** Put the cursor at the end of the line with `font.bold: true`, press Return and type `op`. A list opens with
   `opacity` at the top. Press Return, or tap it, and type `0.5`.
6. **Take a component.** Put the cursor behind the `}` that ends the `Button`, open *Components*, and click *Switch* in *Buttons*.

That's how all of Facet works. The [first tutorial](tutorials/1-counter.md) makes this page from nothing.

## The window

![Facet's window with numbers on its parts](pictures/window.png)

1. **The side,** with two tabs. *Files* lists the QML and JavaScript files of the folder, and the folders in it. The dot marks the one in the preview.
   *Components* is the [toolbox](#components). It's hidden when the window is narrower than 720 pixels.
2. **Open files,** one tab each. **×** closes one. A **•** in its place means that it has changes that aren't saved.
3. **The size of the preview:** *Phone*, *Tablet* or *Window*. See [Sizes and colors](#sizes-and-colors).
4. **Its colors:** *Auto*, *Light* or *Dark*. Each press goes on to the next.
5. **Preview** or **Stop**. It says *Preview* when the file in front of you isn't the one being shown, and *Stop* when it is.
6. **The text.**
7. **The status line.** It says what the preview is doing, or what's wrong. When it's red or yellow, a click goes to the mistake.
   *Messages* at its right opens [what the page says](#messages-from-your-page).

The preview is a window of its own, so that you can put it where you like, on a second screen for example. It opens on the side of
Facet that has room.

On a Mac, the menus are at the top of the screen. On Android they're in **☰**, and there's a [chapter](#on-android) for
what else is different.

Facet itself is light or dark as your system is. The text is always on dark, because its colors are made for that.

## QML in ten minutes

If you know QML, go on to [Working](#working).

**A page is made of objects.** Each has a type, and between braces what belongs to it:

```qml
import QtQuick

Rectangle {
    width: 390
    height: 844
    color: "white"

    Text {
        anchors.centerIn: parent
        text: "Hello"
        font.pixelSize: 32
    }
}
```

`import QtQuick` makes the basic types known. The `Rectangle` is the page. The `Text` is written inside it, so it's its **child**, and is drawn
on top of it.

**Properties** are names with values. `width: 390` has a number, `text: "Hello"` a text in quotation marks, `visible: true` a yes. Several on
one line need a semicolon between them. After `//` you can write notes that count for nothing.

**Bindings.** A value can be a calculation, and stays true:

```qml
import QtQuick

Rectangle {
    width: 390
    height: 200

    Rectangle {
        width: parent.width / 2
        height: width / 4
        color: width > 300 ? "tomato" : "steelblue"
    }
}
```

When the page gets wider, the inner one does too, and beyond 300 it turns red. Nobody has to write "when the width changes, do this".

**Names.** `id: page` names an object, so that others in the same file can refer to it: `page.width`. An `id` isn't a text and has no quotation
marks. `parent` is the object around the one you're in.

**Placing.** There are three ways:

- **Anchors** tie an edge to another: `anchors.fill: parent`, `anchors.centerIn: parent`, `anchors.top: title.bottom`.
- **`Row`, `Column`, `Grid`** put their children beside or below one another.
- **`RowLayout`, `ColumnLayout`, `GridLayout`** do as well, and share out the room: `Layout.fillWidth: true` in a child makes it take what's left.

Don't mix them for one object: what's in a `Column` can't have `anchors.top`.

**Something happens.** What can happen is a **signal**, and `on…` says what to do then, in JavaScript:

```qml
import QtQuick
import QtQuick.Controls

Rectangle {
    id: page
    property int count: 0
    width: 390
    height: 300

    Button {
        anchors.centerIn: parent
        text: "Pressed " + page.count + " times"
        onClicked: page.count += 1
    }
}
```

`property int count: 0` is a property of your own. The button's text is bound to it, so it follows.

**Many of a kind.** A `Repeater` or a `ListView` makes one object for each entry of a list:

```qml
import QtQuick

Column {
    spacing: 8

    Repeater {
        model: ["Apple", "Banana", "Cherry"]

        Text {
            required property string modelData
            text: modelData
            font.pixelSize: 24
        }
    }
}
```

**Your own types.** Each file whose name begins with a capital letter is a type. With `Badge.qml` in the folder, any other file in it can say
`Badge { … }`, and set the properties that `Badge.qml` declares.

**Moving.** `Behavior on x { NumberAnimation { duration: 200 } }` makes every change of `x` go smoothly.

That's most of it. The [reference](reference/README.md) has the types, and [Values and JavaScript](reference/javascript.md) the
language in more detail.

---

# Working

## Files and folders

**Open a folder** with *File › Open Folder…*, the one that holds the QML files. Facet shows all of them and opens `Main.qml`, or the first one if there's
none of that name. It needs no project file and no build.

**Open a single file** with *File › Open…*. Facet opens its folder as well, because the file may use others in it.

**What's listed:** files that end in `.qml`, `.js` and `.mjs`, and C++ (`.h`, `.cpp` and the like), also in folders inside. Not listed are hidden folders, links to other
folders, and those whose names begin with `build`, end in `.app`, or are `node_modules`. In a very large folder it stops after
200 folders or 2,000 files.

**Folders** come first, each with its files below it. A click closes one, another opens it again.

**Pictures, sounds and other files** aren't listed, but your page can use them. Put them into the folder and write their names:
`source: "photo.jpg"` is a file beside the QML file, `"pictures/photo.jpg"` one in a folder beside it.

**Saving.** *Save* writes the file in front of you, *Save All* all that have changes. *Save As…* writes it under another name and goes on with that one. The preview doesn't need it: it shows what's in the
editor. If you close a file or Facet with changes, it asks first.

**Drafts.** Until you save, Facet keeps your changes in a private folder of its own as well. If it's ended before you save, by Android while it's in
the background, by a crash or an empty battery, the next start opens those files with your changes in them, and the line at the bottom names them. They are
still not saved: look at them, then save, or choose *Undo* to go back to what's in the file. What you typed in the very last half second may be missing.
A draft goes when you save the file, or close it without saving.

**Files changed elsewhere,** for example by git or another editor:

- If you haven't changed the file in Facet, it takes the new version, also in the preview.
- If you have, yours stays. When you save, Facet says that another program has changed it. Save again to replace the other version.
- If the file was deleted, its text stays open in Facet as not saved. Saving makes the file again.

**A menu for files and folders.** Right-click one in the list, or press and hold it on a touch screen. **⋯** beside the folder's name has the menu of the folder itself.

| | |
|---|---|
| **New File Here…**, **New Folder Here…** | begin something in that folder. A new folder is made together with its first file |
| **Rename…** | If other files use the component, Facet offers to change the name there, too. Those files open with the change in them, for you to look at and save |
| **Duplicate…** | makes a copy beside it, with your changes if there are any that aren't saved |
| **Move to Trash…** | asks first. On Android there is no trash: it says *Delete…*, and what's deleted is gone |
| **Open This Folder Alone** | shows only what's in it |
| **Copy Path**, **Show in Finder** | for other programs |

The tabs have a menu like it, with *Close Others*, which leaves open what isn't saved. You can do all of this in your file manager as well. The list follows by itself.

**The kind of text.** Facet reads and writes UTF-8 and refuses other files, rather than spoiling them. It keeps line ends as they are, those of
Windows too.

The next time, Facet opens what was open last. It remembers the folder or the file that you opened, not the tabs.

## New pages

*New…* (Command+N on a Mac, Ctrl+N elsewhere) begins a file in the folder:

![Choosing a page to start from](pictures/new.png)

1. Choose a page.
2. Give it a name. It has to begin with a capital letter, and may have letters, digits and `_`. Facet suggests one that isn't taken.
3. Press *Create*, or press a page twice.

The file is saved at once, and the preview shows it.

| Page | What's in it |
|---|---|
| **Blank** | An empty `Rectangle`. Also right for a component of your own |
| **App window** | A window with a title bar and a menu, and pages that open and go back |
| **Tabs** | Three pages with a bar at the bottom |
| **Side menu** | A menu that slides in on a phone and stays open on a wide screen |
| **List and details** | People with a search field, and a page for the one that's chosen. Side by side when there's room |
| **Gallery** | Tiles that fit the width, and a large view |
| **Form** | A name, an address that's checked, a choice, a number, notes and a button to save |
| **Sign in** | Email and password, which can be shown, and a button that waits for an answer |
| **Settings** | Switches, a slider and choices in groups, and a question before signing out |
| **Dashboard** | Cards with numbers, a chart of bars, and goals with how far they are |
| **Chat** | Messages from both sides, and a line to write |
| **Welcome** | Pages to swipe through, for the first start of an app |

**C++** beside *Pages* shows what a new class can begin with. See [C++ behind the pages](#c-behind-the-pages).

They're made to be changed. All of them fit phones and tablets, and most follow light and dark. Names, numbers and messages in them are made up.

## Writing

| | |
|---|---|
| **Return** | goes in as far as the line above, and four spaces further after `{`, `[` or `(`. If the closing one follows, it gets a line of its own |
| **Tab** | goes four spaces on. With several lines selected it moves them in |
| **Shift+Tab** | moves the line, or all selected ones, out |
| **Comment** (Command+/ or Ctrl+/) | puts `//` before the selected lines, or takes it away. A quick way to switch something off |
| **Undo**, **Redo** | work for each file by itself, back to when it was opened. After saving, too |
| **Larger Text**, **Smaller Text** | change the size of the text in the editor. Facet remembers it |

Colors mark types, properties, texts, numbers and comments. Long lines aren't wrapped; scroll sideways.

### What Facet writes by itself

Both can be switched on and off in the *Code* menu, on Android in **☰**. Facet remembers it.

**Close Brackets and Quotes** is on at first. When you type `{`, `(`, `[`, `"`, `'` or `` ` ``, the other one comes with it.

- Type the closing one yourself if you like: the cursor goes past the one that's there. **Return** between `{` and `}` makes a line in between.
- **Backspace** right after the opening one takes both away again.
- **With something selected,** they go around it.
- In comments and in texts nothing is added, so an apostrophe stays one. Neither right before a word, nor where the closing bracket is waiting already.

**Tidy Up Automatically** is off at first. With it, Facet does what *Tidy Up* does

- when you save, for the whole file. If a bracket is missing somewhere it waits, because too much would move,
- when you paste several lines, for those,
- when you type a closing bracket at the beginning of a line, for that line.

## The menu in the text

Right-click in the text, or press and hold a word on a touch screen. The word is selected then, unless you press on something that's selected already.

![The menu in the text, and the window for the export](pictures/menu.png)

On a touch screen *Cut*, *Copy*, *Paste* and *All* are in a row at the top. A tap beside the menu closes it, and what is selected stays, so you can drag
Android's handles and press again. What a menu can't do at that place is gray or left out.

| | |
|---|---|
| **Go to "…"** | jumps to where the name comes from: an `id`, a property, a function, a signal, or the file of a component. On `onCountChanged` it's the property `count` |
| **Change Color…** | on a color in quotation marks: choose another one, also a see-through one |
| **Select More** | selects the word, then the value, the line, the object, the object around it, and so on, each time you choose it |
| **Lines** | *Duplicate*, *Delete Lines*, *Move Up*, *Move Down*, *Indent*, *Outdent*: for the line of the cursor, or all that are selected |
| **Put … into** | writes another object around this one: an Item, a Rectangle, a Column, a Row, a ColumnLayout, a RowLayout, a Pane or a ScrollView, with the import it needs |
| **Comment** | puts `//` before the lines, or takes it away |
| **Tidy Up** | sets the lines as far in as their brackets say, four spaces for each, and removes spaces at the ends. All of the file, or only what's selected. It changes nothing but spaces |
| **Rename "…"…** | changes a name everywhere in this file, but not in texts and comments. It takes all words that are the same, so a `width` of one object can't be told from that of another |
| **Find "…" in All Files** | shows every line that has it |
| **Help on …** | opens the [API reference](reference/README.md) at the type that's there |

Each of these is one step for *Undo*. *Rename* is for names in one file; to rename a component, rename its file.

## Suggestions

While you type, a list opens below the cursor with what could be meant there.

![Suggestions for a property, and for a color](pictures/suggestions.png)

| To | Do |
|---|---|
| take the marked one | Return or Tab, or tap it |
| go to another | the arrow keys, Page Up and Page Down |
| close the list | Escape, or simply go on typing |
| open it yourself | Ctrl+Space, on a Mac Control+Space. Also in the *Code* menu |

On an empty line, *Suggestions* shows everything that could be written there. It's a good way to find out what an object can do.

**What's offered depends on the place:**

| Where | For example | What comes |
|---|---|---|
| In an object | `an` | Its properties, its signals, types to put inside, `property`, `function` … What's set already isn't offered again |
| After a dot | `anchors.` | What belongs to it. `anchors.` comes with its dot, and the list goes right on |
| After a colon | `fillMode: ` | The values it can have: `Image.Stretch` and so on; `true` and `false`; names of colors in quotation marks |
| For an anchor | `anchors.left: ` | The edges it can be tied to, of the parent and of siblings with an `id` |
| In a script | `page.` | The properties and functions of that object, of your own components too |
| After `import` | `import QtQ` | The modules there are |
| After `on` | `Behavior on ` | The properties of the object |
| After `property` | `property ` | The kinds a property can have |

**You don't have to write the beginning.** Parts of a name will do: `align` finds `horizontalAlignment` and `Text.AlignRight`. So will the
first letters of its words: `gL` finds `GridLayout`.

**The signs** at the left: **p** a property · **⚡** something that happens · **ƒ** a function · **T** a type · **=** a value · **#** an `id` or a variable · **m** a module · **w** a
word of the language · **■** a color.

**What's at the right** tells more: the kind of a property, the arguments of a function, where a type is from. If it says `import QtQuick.Shapes`, that
module isn't imported yet. Take it, and Facet adds the line at the top.

**Your own things come first:** `id`s, properties, functions, inline components, and the components in the same folder with their properties, saved or not.

**What it doesn't know:** components in other folders, what a `var` holds, and what a function returns.

Suggestions are for `.qml` files, not for JavaScript files.

## Components

The toolbox has 100 components in 13 groups, each with a picture. A click writes one into your file.

![The toolbox, and a slider that was just inserted](pictures/toolbox.png)

1. Put the cursor where it should go.
2. Open *Components* beside the files, or press **+** when the window is narrow, or choose *Code › Insert Component…*
3. Press one. The search field looks in the names, the descriptions and the groups. Return takes the first one found.

**Where it goes.** It becomes part of the object the cursor is in, on lines of its own, as far in as it belongs. If the cursor is where nothing can stand, inside a
function for example, it goes to the next place that fits. You can insert several one after the other; each goes below the one before.

**What comes with it:**

- The imports it needs, if they aren't there.
- Names that are free. If the file has a `pages` already, the new one is called `pages2`, everywhere in the block.
- Values to begin with, so that you see something right away. Change them.

*Undo* takes the whole block back at once, with its imports.

Some don't show anything by themselves. A `TapHandler`, a `Timer` or a `ListModel` belongs into another object, and what's written behind
`//` in it says how it's used. [All of them are listed below.](#all-components)

## Finding

*Edit › Find…* (Command+F or Ctrl+F) opens a field below the tabs. It finds while you type, whether letters are large or small, and goes on from the beginning
after the end.

- **Return** goes to the next one, **Shift+Return** to the one before.
- *Find Next* and *Find Previous* work with the field closed, too.
- If a word is selected, *Find…* begins with it.
- Beside the field it says which one it's at, such as *2 of 7*. **‹** and **›** go through them.
- **Aa** looks for capitals as you write them, **|ab|** for whole words only.
- **Escape** or *Done* closes it.

**Replacing.** *Edit › Replace…* adds a second field. *Replace* changes the one that's selected and goes to the next; if none is selected yet, it only goes there. *Replace All*
changes all of them in this file. One *Undo* takes that back.

**In all files.** *Edit › Find in All Files…* lists every line in the folder that has the text, as it is in the editor, saved or not. Click one to go there.

---

# The preview

## Showing a page

**Preview** shows the file in front of you. From then on it follows what you write, in this file and in all others that it uses. You can go to another file and
change it: the preview stays with the page and shows the change there. That's how to work on a component while you see it in its place.

To show the other file by itself, press **Preview** again.

| | |
|---|---|
| **Preview This File** (Command+R, Ctrl+R) | The same as the button |
| **Start Again** (Shift+Command+R, Ctrl+Shift+R) | Ends the preview and begins a new one, without what the page had made of itself |
| **Stop** | Ends it. Closing its window does the same |

**Which files can be shown.** A page may begin with a window (`Window`, `ApplicationWindow`) or with anything visible, such as a `Rectangle`. Facet puts a window
around the latter and makes it as large as that. A file that begins with something invisible, such as a singleton, has nothing to show, and the preview may close.

**How quickly.** Facet waits for a pause of less than a tenth of a second in your typing. Small pages then show the change at once, large ones in under half a second.

**Pictures and other files** that you change in another program aren't noticed. Choose *Start Again* to see the new ones.

**The network** works, for pictures with `https://…` and for data. An app that asks a server as soon as it begins will ask with each change you make.
[Tutorial 5](tutorials/5-weather.md#4-ask-the-server) shows how to avoid that.

## Sizes and colors

![One page as a phone and as a tablet](pictures/sizes.png)

| | |
|---|---|
| **Phone** | 390 × 844 |
| **Tablet** | 1024 × 768 |
| **Window** | Any size. Pull at the corner of the preview |

These are the units QML counts in, not the pixels of the screen, so a page is as large as it will be on such a device. With *Phone* and *Tablet* the preview goes back to
that size when you change something. To watch a page change between sizes, choose *Window* and pull.

*Auto*, *Light* and *Dark* tell the preview what the system's colors are. Whether anything changes is up to your page:

- `Application.styleHints.colorScheme === Qt.ColorScheme.Dark` is true in the dark.
- The controls follow by themselves. In the Material style they do with `Material.theme: Material.System` on the page.
- `palette.window` and `palette.windowText` are the colors that go with it.

On Android there are no sizes to choose; the preview is as large as Android makes it. The colors can be chosen there as well.

## What stays

With each change, your page begins anew, in the background. When it's ready, Facet gives it back what the running one had made of itself, and
swaps the two. So you don't lose your place.

**This stays:**

- Properties of your own with numbers, texts, yes or no, colors, dates, and lists or objects in a `var`
- What was written in fields, and what was checked, chosen or moved
- The current page of tabs and swipe views, and how far something is scrolled
- The state an object is in (`state`)
- The pages on a `StackView`. While there are some, Facet changes the running page in place instead of beginning anew

**This doesn't:**

- Rows that were added to a `ListModel` while it ran. They begin as they're written. A `property var` with a list keeps them
- Objects made with `createObject`
- Where the keyboard was, whether a dialog was open, and how far an animation had got
- Sizes and places that were set by a script

**When you change a beginning,** your change wins. With `property int count: 0` and the counter at 7, a change of the color leaves the 7. If you change the line to
`count: 20`, the page shows 20.

**When things get mixed up.** Facet finds an object again by its place in the page: the second `TextField` in the first `Column`. If you put another `TextField` above
it, that one can get its text. *Start Again* clears everything.

`Component.onCompleted` runs each time the page begins, and *before* it gets back what it had. If you have to know whether there's something already, look a
moment later: `Component.onCompleted: Qt.callLater(() => { … })`.

## Mistakes

![A name that doesn't exist](pictures/mistake.png)

When something is wrong, the status line turns red and says where and what. The number of the line turns red, too, and a wavy line marks the place. The preview goes on with the
last version that worked.

A click on the status line, or *Preview › Go to Problem* (Command+E, Ctrl+E), goes there, also to another file.

**What they mean:**

| It says | It means |
|---|---|
| *Expected token '}'* | A bracket isn't closed. The place is where Facet noticed, often further down than the mistake |
| *Incomplete binding, expected token ':' or '{'* | There's a name with nothing after it. Usually you're in the middle of writing |
| *Cannot assign to non-existent property "colr"* | There's no such property. A typing mistake, or it belongs to another type |
| *Card is not a type* | There's no `Card.qml` in the folder, or an `import` is missing |
| *module "…" is not installed* | A module Facet doesn't have. See [What it can't show](#what-it-cant-show) |
| *Invalid property assignment: number expected* | The kind is wrong, `width: "100"` for example |
| *Property value set multiple times* | It's in this object twice |
| *id is not unique* | Two objects in the file have the same `id` |

If the page has been wrong from the beginning, there's no version that worked. The preview then says that it can't be shown yet, and why.

## Messages from your page

![A mistake that turned up while the page ran, and the list of messages](pictures/messages.png)

**Some mistakes only turn up while the page runs:** a function that doesn't exist, or `page.widht` in a calculation. The page goes on, but something doesn't happen, or a text says
*undefined*. The status line turns yellow then and says where and what, and so does the number of the line. A click goes there.

**Your page can write messages itself,** to see what's going on:

```qml
import QtQuick
import QtQuick.Controls

Rectangle {
    id: page
    property int count: 0
    width: 390
    height: 300

    Button {
        anchors.centerIn: parent
        text: "Add"
        onClicked: {
            page.count += 1
            console.log("the count is", page.count)
        }
    }
}
```

**The list** has all of them. *Messages: 3* at the right of the status line opens it, or *Preview › Messages* (Shift+Command+M, Ctrl+Shift+M).

- Mistakes have a red dot. So has what you write with `console.warn` and `console.error`.
- A click on a message goes to the line it comes from.
- **×5** means that it came five times. Mistakes are counted wherever they are in the list. What you write yourself is only counted if it's the same again.
- *Copy* takes all of them, to paste them somewhere else. *Clear* empties the list.
- The newest 500 stay.

**A change begins a new list,** because the page begins anew. If you've repaired a mistake, it's gone; if it comes back, it isn't repaired yet. After a crash, the messages from before stay until your
next change. They may tell why.

**When you close the preview,** the messages stay, too. On a phone you can try something in the page, go back, and read what it said.

The same messages go to the *Terminal* if you've started Facet from there, and to the system's log on Android.

**What they mean:**

| It says | It means |
|---|---|
| *ReferenceError: pge is not defined* | There's nothing with this name. A typing mistake, or the `id` is in another file |
| *TypeError: Cannot read property 'name' of undefined* | What is before `.name` isn't there, or not yet |
| *TypeError: Property 'opne' of object … is not a function* | The object has no such function |
| *Unable to assign [undefined] to QString* | A binding came to nothing. Often a property is written wrong: `page.titel` |
| *Binding loop detected for property "width"* | The width depends on something that depends on the width |
| *Cannot open: kite.png* | There's no such picture. The name is counted from the QML file |
| *Required property … was not initialized* | A `required` property has no value. In the preview nobody gives it one, so show a page that does |

## Crashes and hangs

The preview is a program of its own. Whatever happens to it, the editor and your text aren't touched.

- **It crashes.** Facet starts it again, where it was. If that happens three times in a row, it waits for your next change.
- **It hangs,** in a loop that never ends for example. Correct the text and choose *Start Again*. If you preview another file, Facet waits for three seconds and then takes a new preview
  by itself.
- **Facet itself crashes** or is ended by force. The preview closes with it. The next time, your changes are there again; see [Drafts](#files-and-folders).

## What it can't show

**C++ that can't be built here:** without Qt on the Mac, or when it needs other libraries than Qt's. The page shows all the same, with [stand-ins](#stand-ins).

**Modules Facet doesn't have.** These are there:

| | |
|---|---|
| Items and controls | `QtQuick`, `QtQuick.Controls` with the styles Basic, Fusion, Imagine, Material and Universal (on a Mac also macOS), `QtQuick.Layouts`, `QtQuick.Dialogs` |
| Drawing | `QtQuick.Shapes`, `QtQuick.Effects`, `QtQuick.Particles`, `QtQuick.VectorImage` |
| Data and the system | `QtQml` and `QtQml.Models`, `QtCore`, `QtQuick.LocalStorage` |
| Sound and video | `QtMultimedia` |

Not there are, among others, Qt Quick 3D, Charts and Graphs, Maps, WebEngine, and `Qt5Compat`.

**Files inside the program.** `qrc:/…` addresses belong to a built app. If the folder you've opened has a `CMakeLists.txt` with `URI MyApp`, Facet finds what `qrc:/qt/qml/MyApp/…` and `import MyApp` mean. For
others, write the name of the file as it is seen from the QML file, `"pictures/a.png"`; that works everywhere.

**What CMake makes for the program:** compiled shaders, and files that C++ opens with `:/…`. C++ that can't do without them may crash in the preview.

**What `main.cpp` sets up:** context properties, image providers, types registered by hand, and the style. The preview has a `main()` of its own.

**The camera on a Mac,** because Facet hasn't asked the system for it.

**Translations.** `qsTr("Hello")` shows *Hello*.

**In one thing the preview is less strict than an app:** when a component isn't given a `required` property, it shows all the same, so that you can look at it by itself. An app doesn't make it then, and says
*Required property … was not initialized*.

---

# Getting on

## Organizing a project

A folder that's easy to work with, here and later in an app:

    Weather/
    ├── Main.qml           the window, and which page shows
    ├── TodayPage.qml      one file for each page
    ├── WeekPage.qml
    ├── DayRow.qml         one for each thing that's needed more than once
    ├── Look.qml           colors, sizes and fonts: a singleton
    └── pictures/
        └── sun.svg

**One thing in one file.** When a file gets longer than one likes to scroll, a part of it wants to be a component. Cut it out, *New… › Blank*, paste it, and give it properties for what differs.

**A component says what it needs** with properties, and what happened with signals. It doesn't reach out to `id`s in other files. Then it can be previewed by itself, and used anywhere.

**Give properties something to begin with** that looks real: `property string title: "A title"`. The preview of the component then shows something.

**Colors and sizes in one place.** A singleton does it:

```qml
pragma Singleton
import QtQuick

QtObject {
    readonly property color accent: "#1f8fb3"
    readonly property int margin: 16
}
```

Save it as `Look.qml`, and every file in the folder can say `Look.accent`. Facet understands `pragma Singleton` by itself. In an app, CMake
[has to be told](tutorials/7-into-an-app.md#1-the-project).

**Folders inside the folder.** Files in the same folder know one another. For others there's an import with quotation marks: `import "parts"`. Suggestions
don't look into those yet.

**Use git.** Facet leaves nothing in your folder that would have to be ignored.

## C++ behind the pages

In most apps the pages are QML, and the work is done in C++: reading files, asking a server, counting, keeping data. Facet has both. [Tutorial 8](tutorials/8-with-cpp.md)
makes a small app that way, step by step.

![A new class, and one in the editor](pictures/cpp.png)

**Put a class into a page.** With the page in front, open *Components* (on a phone **+**) and the group *C++* at the top. Choose what kind, give it a name, and Facet makes the class, ready for QML, and writes a
first use of it at the cursor. The classes you have already are in that group as well. *File › New C++ Class…* makes one without a page, or with it if you tick *Use it in …*. There are two files for each: a `.h`
that says what the class has, and a `.cpp` with the code. The kinds:

| | In a page |
|---|---|
| **One for the app** | `Backend.start(5)`, `text: Backend.status`. There's one, and all pages share it |
| **Object** | `Thing { value: 20; onTooLarge: … }`. Each page makes its own |
| **List** | `ListView { model: rows }`, with `Rows { id: rows }` and `rows.add("Tea")` |
| **Drawn item** | `Painted { width: 120; height: 120; value: 0.7 }`, painted with `QPainter` |

Each is a working example with a comment that shows how a page uses it.

**What pages see** is what the class says:

| In the class | In a page |
|---|---|
| `QML_ELEMENT` | the type has the name of the class. No import is needed, in none of the folder's files |
| `QML_ELEMENT` and `QML_SINGLETON` | there's one object with that name |
| `Q_PROPERTY(int count READ count NOTIFY countChanged)` | `text: Shop.count`, which follows |
| the same with `WRITE setCount` | `Shop { count: 3 }` |
| `Q_INVOKABLE int sum(int a, int b);` | `onClicked: total = Shop.sum(1, 2)` |
| `signals: void sold(const QString &what);` | `onSold: what => …`, or `Connections` for a singleton |

**Give a class more.** With a `.h` or `.cpp` in front, *Components* has *Property*, *Function* and *Signal* instead, and so do the *Code* menu and the menu in the text. Write what you want as in C++, and Facet puts it into all the places it needs:

| | You write | Facet writes |
|---|---|---|
| **Property** | `int count = 3` | `Q_PROPERTY`, the function that reads it and the one that sets it, the signal, and the variable |
| **Function** | `int sum(int a, int b)` | the line with `Q_INVOKABLE` in the `.h`, and the empty function in the `.cpp`, with the cursor in it |
| **Signal** | `finished(const QString &result)` | the line below `signals:` |

It adds the `#include` for Qt's types as well. One *Undo* in each file takes it back.

**Suggestions in C++** come from the compiler, so they know Qt's classes and yours: what follows `.`, `->` and `::`, what a function takes once you've typed its bracket, virtual functions to
override in a class, and Qt's headers after `#include <`. A class of Qt that the file doesn't include yet is offered with its `#include`. The first time in a file takes a few seconds; after that they're there as you type.

In the pages, Facet reads the `.h` files, so [suggestions](#suggestions) have the class, its properties, functions, signals and enums as soon as you've written them. *Go to Definition* jumps to them, and **F4** goes from a `.h` to its
`.cpp` and back.

### How it's built

**On Android** the compiler is part of Facet. The first class takes a little longer, because Facet unpacks Qt's headers then, about 30 MB. If you've built Facet yourself with Quarry, it has no compiler, and shows [stand-ins](#stand-ins).

**On a Mac** it needs Apple's command line tools (`xcode-select --install`) and Qt 6.12 for macOS, from Qt's installer in its usual place, `~/Qt`. Facet also takes an older Qt from 6.5 on, or Homebrew's, but only 6.12.0 has been tried.

A project file isn't needed, and there's nothing to press:

- **As you write.** A moment after you stop typing, Facet builds what has changed, saved or not. That takes a few seconds for a small class. The preview then starts again, in its place, with what you've
  chosen and typed in the page. What the C++ objects held begins anew.
- **Mistakes** show in the status line with file and line, like those in QML, and warnings in [Messages](#messages-from-your-page). The preview goes on with the version before. *… is declared, but its code is missing* means that the function is in the `.h` and not
  in the `.cpp`.
- **`qDebug() << value;`** writes into the messages, and a click goes to that line.
- **A crash** ends only the preview.
- **What is built:** the classes with `QML_ELEMENT`, and the files those need. Not `main.cpp`, and no tests. Facet sees from the `#include` lines which parts of Qt are used, such as Network or Sql. On Android these are there: Core, Gui, Qml, Quick,
  Network, Sql, Xml, Svg, Multimedia, OpenGL and Concurrent. Other libraries it doesn't know.
- **Projects from elsewhere** can be opened as they are. Because their C++ could do anything you can do yourself, Facet asks once for each folder before it builds. *Preview › Build C++* (Command+B, Ctrl+B) asks again, and also builds again after you've installed something.

### Stand-ins

Where there is no compiler, or you don't let Facet use it, it makes something in place of each class from its `.h` file, so that the pages show and can be designed:

- **properties** have the values written in the class, or `0`, `""` and `false`. Pages can read them and set them,
- **signals** are there, but nobody sends them,
- **functions** do nothing, and return nothing, `0` or an empty text. *Messages* says when one is called,
- **a list** has three rows that name their roles, and **a drawn item** is a frame with its name.

The status line says that there are stand-ins, and why.

## Recipes

Small answers to common questions. Each can be copied into a page.

### Fill the page, except for the notch and the system's bars

```qml
import QtQuick

Rectangle {
    id: page
    width: 390
    height: 844
    color: "#12181f"

    Item {
        anchors.fill: parent
        anchors.topMargin: page.SafeArea.margins.top
        anchors.bottomMargin: page.SafeArea.margins.bottom
        // your content
    }
}
```

### One layout for phones, another for tablets

```qml
import QtQuick
import QtQuick.Layouts

GridLayout {
    width: 390
    height: 600
    columns: width >= 700 ? 2 : 1

    Rectangle { color: "#4fb8d8"; Layout.fillWidth: true; Layout.fillHeight: true }
    Rectangle { color: "#9ad29a"; Layout.fillWidth: true; Layout.fillHeight: true }
}
```

### Colors for light and dark

```qml
import QtQuick

Rectangle {
    id: page
    readonly property bool dark: Application.styleHints.colorScheme === Qt.ColorScheme.Dark
    width: 390
    height: 300
    color: dark ? "#12181f" : "#ffffff"

    Text {
        anchors.centerIn: parent
        text: page.dark ? "Dark" : "Light"
        color: page.dark ? "white" : "black"
    }
}
```

### A page longer than the screen

```qml
import QtQuick
import QtQuick.Controls

ScrollView {
    id: scroll
    width: 390
    height: 600
    contentWidth: availableWidth

    Column {
        width: scroll.availableWidth
        spacing: 12

        Repeater {
            model: 20
            Rectangle {
                required property int index
                width: parent.width
                height: 80
                color: Qt.hsla(index / 20, 0.5, 0.7, 1)
            }
        }
    }
}
```

### A round picture

```qml
import QtQuick
import QtQuick.Effects

Item {
    width: 160
    height: 160

    Rectangle { // an Image with a source goes here
        id: picture
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: "#35b6d6" }
            GradientStop { position: 1; color: "#7a6be0" }
        }
        visible: false
        layer.enabled: true
    }
    Rectangle {
        id: shape
        anchors.fill: parent
        radius: width / 2
        visible: false
        layer.enabled: true
    }
    MultiEffect {
        anchors.fill: parent
        source: picture
        maskEnabled: true
        maskSource: shape
        maskThresholdMin: 0.5
        maskSpreadAtMin: 1
    }
}
```

### A picture that comes in gently, with something there until then

```qml
import QtQuick
import QtQuick.Controls

Rectangle {
    width: 320
    height: 200
    color: "#e4e8ec"

    BusyIndicator {
        anchors.centerIn: parent
        running: photo.status === Image.Loading
    }
    Image {
        id: photo
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        source: "" // "https://…"
        opacity: status === Image.Ready ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 300 } }
    }
}
```

### Ask before something is deleted

```qml
import QtQuick
import QtQuick.Controls

Rectangle {
    id: page
    signal deleted()
    width: 390
    height: 500

    Button {
        anchors.centerIn: parent
        text: "Delete…"
        onClicked: question.open()
    }
    Dialog {
        id: question
        anchors.centerIn: parent
        modal: true
        title: "Delete it?"
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: page.deleted()
        Label { text: "This can't be undone." }
    }
}
```

### Go on to the next field with Return, and send with the last

```qml
import QtQuick
import QtQuick.Controls

Column {
    id: form
    function send() { console.log(name.text, city.text) }
    spacing: 12

    TextField { id: name; placeholderText: "Name"; onAccepted: city.forceActiveFocus() }
    TextField { id: city; placeholderText: "City"; onAccepted: form.send() }
    Button {
        text: "Send"
        enabled: name.text !== "" && city.text !== ""
        onClicked: form.send()
    }
}
```

### Do something after a while, and only once the typing stops

```qml
import QtQuick
import QtQuick.Controls

Column {
    TextField {
        id: field
        placeholderText: "Search"
        onTextEdited: pause.restart()
    }
    Text { id: result }
    Timer {
        id: pause
        interval: 400
        onTriggered: result.text = "Searching for " + field.text
    }
}
```

### A list that can be filtered

```qml
import QtQuick
import QtQuick.Controls

Column {
    id: page
    readonly property var all: ["Apple", "Apricot", "Banana", "Cherry"]
    width: 390
    height: 500

    TextField {
        id: search
        width: parent.width
        placeholderText: "Search"
    }
    ListView {
        width: parent.width
        height: parent.height - search.height
        clip: true
        model: page.all.filter(name => name.toLowerCase().includes(search.text.toLowerCase()))
        delegate: ItemDelegate {
            required property string modelData
            width: ListView.view.width
            text: modelData
        }
    }
}
```

### Hand something to the next page

```qml
import QtQuick
import QtQuick.Controls

StackView {
    id: stack
    width: 390
    height: 600

    initialItem: Page {
        Button {
            anchors.centerIn: parent
            text: "Ada"
            onClicked: stack.push(person, { name: "Ada Lovelace" })
        }
    }
    Component {
        id: person
        Page {
            id: page
            property string name
            title: name
            Label { anchors.centerIn: parent; text: page.name }
        }
    }
}
```

### Something that can be pulled around, but not out of the page

```qml
import QtQuick

Rectangle {
    id: page
    width: 390
    height: 500

    Rectangle {
        id: box
        width: 80
        height: 80
        radius: 16
        color: "#4fb8d8"
        DragHandler {
            xAxis.minimum: 0
            xAxis.maximum: page.width - box.width
            yAxis.minimum: 0
            yAxis.maximum: page.height - box.height
        }
    }
}
```

### Open and close a part smoothly

```qml
import QtQuick
import QtQuick.Controls

Column {
    id: part
    property bool open: false
    width: 390

    Button {
        text: part.open ? "Less" : "More"
        onClicked: part.open = !part.open
    }
    Item {
        width: parent.width
        height: part.open ? more.implicitHeight : 0
        clip: true
        Behavior on height { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }

        Text {
            id: more
            width: parent.width
            wrapMode: Text.Wrap
            text: "The rest of the text. ".repeat(20)
        }
    }
}
```

### Remember something until the next time

```qml
import QtQuick
import QtQuick.Controls
import QtCore

Rectangle {
    width: 390
    height: 300

    Settings {
        category: "example"
        property alias sound: sound.checked
    }
    Switch {
        id: sound
        anchors.centerIn: parent
        text: "Sound"
    }
}
```

All previews share one place for their settings, so give each app a `category` of its own.

## Exporting a Qt project

*File › Export as Qt Project…* makes a project of your pages that can be built into an app: for Android, Mac, Windows, Linux or an iPhone, by
[Quarry](https://github.com/deveshrai/quarry) or Qt Creator. It needs Qt 6.8 or newer.

| | |
|---|---|
| **Name** | what the app is called. The project's folder gets the same name without spaces and signs |
| **Begins with** | the page that the app shows first |
| **App ID** | names the app among all others, such as `org.example.recipes`. If you have a site of your own, use its name the other way round. Android takes an app with another ID for another app, so keep it. Facet remembers the first words for the next time |
| **Goes into** | where the project's folder is made. Facet never writes into one that has something in it |
| **Everything in the folder** | takes all QML, JavaScript and C++ files, and all pictures, sounds, fonts and data. Without it, only what the page leads to: components it uses, files named in quotation marks, and what those use. C++ comes along if a page uses a class |

Changes you haven't saved go in as you see them. If something may not work in the app, the window says what, for example an import that Facet doesn't know, or a picture from outside of the folder.

**What it makes:**

    MyApp/
    ├── CMakeLists.txt     what belongs to the app
    ├── main.cpp           starts it
    ├── README.md
    ├── .gitignore
    ├── qml/               your files, in the folders they were in
    └── src/               your C++, if there is any

- **A page that isn't a window** gets one around it, `AppWindow.qml`. It begins at the size the page gives itself, and on a phone it fills the screen, below the system's bars.
- **Singletons** are declared. **Two components with the same name** in different folders work, too.
- **It's yours.** There's no condition on what Facet writes there; put it under any license.

**To build it,** open `CMakeLists.txt` in Quarry or Qt Creator with *File › Open File or Project…*, choose *Configure Project*, and press the green arrow. The first time takes
a minute or so on a phone. If Quarry says that no device is connected, choose *Connect This Device* there. On Android, export into a folder that Quarry can open, such as `Documents`.

**To go on designing,** press *Open in Facet* when it's done, or open the project's folder `qml`; with C++, the project's folder itself. The project has copies: what you change in the old folder doesn't reach it. When you
add a file, add it to `QML_FILES` in `CMakeLists.txt` as well, C++ to `SOURCES`; Facet doesn't do that.

**What's left for you:** the app's icon, and permissions such as the camera. [Tutorial 7](tutorials/7-into-an-app.md) explains the parts of such a project.

## Together with Quarry and Qt Creator

Facet for the interface and small classes behind it, a Qt IDE for the rest: large C++, a debugger, icons, permissions, building and installing.

**On a computer,** open the project in Qt Creator and the folder with its QML files in Facet. Save in one, and the other takes the new version.

**On Android** the same goes for [Quarry](https://github.com/deveshrai/quarry). The project has to be in a shared folder, such as one in `Documents`, because Android keeps apps out of each other's own
storage.

**When you begin with the pages,** [export them](#exporting-a-qt-project), and Facet makes the project.

**When a page moves from Facet to an app that's there already:**

1. Copy the QML files into the project.
2. Add each of them to `QML_FILES` in `CMakeLists.txt`. Forgotten ones are *not a type* in the app.
3. Declare singletons with `QT_QML_SINGLETON_TYPE`.
4. Name the style if you didn't import a certain one, so that it looks the same everywhere: `QQuickStyle::setStyle("Material")` in `main.cpp`.
5. For `Settings`, set the names of the organization and the app in `main.cpp`.

[Tutorial 7](tutorials/7-into-an-app.md) goes through all of it with a complete project.

---

# To look things up

## On Android

![The editor, its menu, the files and the toolbox on a narrow screen](pictures/phone.png)

It's the same Facet, with these differences:

**☰ has the menus.** On a narrow screen it also has *Files of …*, which slides the files in from the side. **+** does the same with the components. When the window is at least 720 wide, on a tablet for example,
both are beside the text.

**The preview begins when you press Preview,** because it might cover the editor. Where Android can do it, on tablets, foldables and in desktop mode, the two are side by side. Otherwise the preview is in front.

**Back** puts the preview out of sight, and it keeps running. The status line says so. **Preview** brings it back as it was, and shows the changes you've made meanwhile. If your page uses Back itself, as in
[tutorial 4](tutorials/4-recipe-book.md#7-the-back-button), it gets it first.

**On-screen keyboards.** The list of suggestions stays above the keyboard and has larger rows. Tap one to take it. Corrections and capital letters at the beginning of a line are switched off, as far as the
keyboard listens to that. The keyboard opens when you tap the text, not when Facet starts, opens a file or closes a menu. While it's open, the
[messages](#messages-from-your-page) take less room. If there's too little, they hide; *Messages* in the status line closes the keyboard and shows them.

**With a real keyboard** all [keys](#keys) work, with Ctrl.

**C++** is built on the device, like on a Mac. For an app that can be installed, [export](#exporting-a-qt-project) and let Quarry build it.

**Which folders.** Facet can open those in the shared storage, such as *Documents* and *Download*, and on memory cards. Android's file chooser also shows places like Google Drive; Facet can't open
files from there. Copy them to the device first.

**Permissions.** Besides *All files access*, the app has those your pages may want to try: the network, the camera and the microphone. Android asks before a page can use the last two.

## Keys

| | On a Mac | Elsewhere |
|---|---|---|
| New… | Command+N | Ctrl+N |
| Open… | Command+O | Ctrl+O |
| Open Folder… | Shift+Command+O | Ctrl+Shift+O |
| Save | Command+S | Ctrl+S |
| Save As… | Shift+Command+S | Ctrl+Shift+S |
| Save All | Option+Command+S | Ctrl+Alt+S |
| Close File | Command+W | Ctrl+F4 |
| Undo | Command+Z | Ctrl+Z |
| Redo | Shift+Command+Z | Ctrl+Y or Ctrl+Shift+Z |
| Find… | Command+F | Ctrl+F |
| Find Next, Find Previous | Command+G, Shift+Command+G | F3, Shift+F3 |
| Replace… | Option+Command+F | Ctrl+H |
| Find in All Files… | Shift+Command+F | Ctrl+Shift+F |
| Go to Line… | Command+L | Ctrl+L |
| Go to Definition | F12 | F12 |
| Go to Its .h or .cpp | F4 | F4 |
| Rename… | F2 | F2 |
| Tidy Up | Option+Command+L | Ctrl+Alt+L |
| Select More | Shift+Command+E | Ctrl+Shift+E |
| Duplicate | Command+D | Ctrl+D |
| Delete Lines | Shift+Command+K | Ctrl+Shift+K |
| Move Up, Move Down | Option+↑, Option+↓ | Alt+↑, Alt+↓ |
| Indent, Outdent | Command+], Command+[ | Ctrl+], Ctrl+[ |
| Help on This | Shift+F1 | Shift+F1 |
| Suggestions | Control+Space | Ctrl+Space |
| Insert Component… | Shift+Command+I | Ctrl+Shift+I |
| Comment | Command+/ | Ctrl+/ |
| Larger Text, Smaller Text | Command++, Command+− | Ctrl++, Ctrl+− |
| Preview This File | Command+R | Ctrl+R |
| Start Again | Shift+Command+R | Ctrl+Shift+R |
| Build C++ | Command+B | Ctrl+B |
| Go to Problem | Command+E | Ctrl+E |
| Messages | Shift+Command+M | Ctrl+Shift+M |
| Manual | Command+? | F1 |

In the text, everything works that usually does: copy, cut, paste, select all, and moving by words and lines with the arrow keys.

If Control+Space changes the input language on your Mac, the system has taken it. Switch that off in *System Settings › Keyboard › Keyboard Shortcuts › Input Sources*, or use the *Code* menu.

## All components

What the toolbox has, by group. Each links to the reference if it's a type.

<!-- components -->
**Layout**

| | |
|---|---|
| [ColumnLayout](reference/layout.md#columnlayout) | One below the other, sharing the space |
| [RowLayout](reference/layout.md#rowlayout) | Side by side, sharing the space |
| [GridLayout](reference/layout.md#gridlayout) | Rows and columns, sharing the space |
| [StackLayout](reference/layout.md#stacklayout) | Pages of which one shows |
| [Column](reference/layout.md#column) | One below the other, each at its own size |
| [Row](reference/layout.md#row) | Side by side, each at its own size |
| [Grid](reference/layout.md#grid) | Rows and columns of a fixed size |
| [Flow](reference/layout.md#flow) | Side by side, going on in the next line |
| [Item](reference/items.md#item) | Holds others and draws nothing |
| [ScrollView](reference/layout.md#scrollview) | Scrolls what is too large for it |
| [SplitView](reference/layout.md#splitview) | Parts with a handle between them |
| [Flickable](reference/layout.md#flickable) | A surface to move with a finger |

**Shapes and pictures**

| | |
|---|---|
| [Rectangle](reference/items.md#rectangle) | A box, with round corners and a border if you like |
| [Circle](reference/items.md#rectangle) | A rectangle that is all corner |
| [Gradient](reference/items.md#gradient) | A box that goes from one color to another |
| [Image](reference/items.md#image) | A picture from a file or the web |
| [AnimatedImage](reference/items.md#animatedimage) | A GIF or an animated WebP |
| [Shape](reference/drawing.md#shape) | Any outline, drawn with lines and curves |
| [Canvas](reference/drawing.md#canvas) | Drawing with JavaScript |
| [Shadow](reference/drawing.md#rectangularshadow) | A box with a soft shadow below it |
| [MultiEffect](reference/drawing.md#multieffect) | Blur, shadow and colors for another item |

**Text**

| | |
|---|---|
| [Text](reference/text.md#text) | Text in any size and color |
| [Label](reference/controls.md#label) | Text in the colors of the app |
| [Paragraph](reference/controls.md#label) | Text over several lines |
| [Rich text with a link](reference/text.md#text) | Bold, italic, and a link to press |

**Buttons**

| | |
|---|---|
| [Button](reference/controls.md#button) | Something to press |
| [Highlighted button](reference/controls.md#button) | The one that matters most |
| [Flat button](reference/controls.md#button) | One that keeps in the background |
| [RoundButton](reference/controls.md#roundbutton) | A round one, for the corner of a page |
| [ToolButton](reference/controls.md#toolbutton) | A small one, for bars |
| [DelayButton](reference/controls.md#delaybutton) | Has to be held down |
| [CheckBox](reference/controls.md#checkbox) | Yes or no |
| [Switch](reference/controls.md#switch) | On or off, at once |
| [Radio buttons](reference/controls.md#radiobutton) | One of a few |

**Input**

| | |
|---|---|
| [TextField](reference/controls.md#textfield) | One line to write in |
| [Password](reference/controls.md#textfield) | One line that can't be read |
| [Number field](reference/text.md#intvalidator) | Only takes whole numbers in a range |
| [TextArea](reference/controls.md#textarea) | Several lines to write in |
| [SearchField](reference/controls.md#searchfield) | A field to look for something |
| [ComboBox](reference/controls.md#combobox) | One of many, from a list that opens |
| [Slider](reference/controls.md#slider) | A value in a range |
| [RangeSlider](reference/controls.md#rangeslider) | From one value to another |
| [SpinBox](reference/controls.md#spinbox) | A number with plus and minus |
| [Dial](reference/controls.md#dial) | A knob to turn |
| [Tumbler](reference/controls.md#tumbler) | A wheel to spin |
| [Calendar](reference/controls.md#monthgrid) | The days of a month |

**Lists**

| | |
|---|---|
| [ListView](reference/lists.md#listview) | Any number of rows |
| [ListView with data](reference/lists.md#listview) | Rows that show two things of a model |
| [List with sections](reference/lists.md#listview) | Rows in groups with a heading |
| [Swipe to delete](reference/lists.md#swipedelegate) | Rows with a button behind them |
| [GridView](reference/lists.md#gridview) | Any number of tiles |
| [TableView](reference/lists.md#tableview) | Rows and columns of cells |
| [PathView](reference/lists.md#pathview) | Items along a curve |
| [Repeater](reference/lists.md#repeater) | The same item several times |
| [ListModel](reference/lists.md#listmodel) | Data for a list, to change while the app runs |

**Navigation**

| | |
|---|---|
| [TabBar with pages](reference/pages.md#tabbar) | Tabs above, the pages below |
| [StackView](reference/pages.md#stackview) | Pages that come and go back |
| [SwipeView with dots](reference/pages.md#swipeview) | Pages to swipe through |
| [ToolBar](reference/pages.md#toolbar) | A title with buttons |
| [Drawer](reference/pages.md#drawer) | A menu that slides in from the side |
| [Menu](reference/pages.md#menu) | A button with a menu |

**Panels and messages**

| | |
|---|---|
| [Pane](reference/pages.md#pane) | A background in the colors of the app |
| [Frame](reference/pages.md#frame) | A border around things |
| [GroupBox](reference/pages.md#groupbox) | A border with a title |
| [Dialog](reference/pages.md#dialog) | A question in the middle |
| [Popup](reference/pages.md#popup) | A small window over the others |
| [ToolTip](reference/pages.md#tooltip) | A hint that comes with the mouse |
| Toast | A message that goes by itself |
| [FileDialog](reference/pages.md#filedialog) | Choose a file |
| [ColorDialog](reference/pages.md#colordialog) | Choose a color |

**Progress**

| | |
|---|---|
| [ProgressBar](reference/controls.md#progressbar) | How far it is |
| [BusyIndicator](reference/controls.md#busyindicator) | It takes a while |
| [Ring](reference/drawing.md#pathanglearc) | How far it is, as a circle |

**Touch, mouse and keys**

| | |
|---|---|
| [TapHandler](reference/touch.md#taphandler) | Makes what it's in react to a tap |
| [DragHandler](reference/touch.md#draghandler) | Makes what it's in movable |
| [PinchHandler](reference/touch.md#pinchhandler) | Zoom and turn with two fingers |
| [HoverHandler](reference/touch.md#hoverhandler) | Knows when the mouse is over it |
| [WheelHandler](reference/touch.md#wheelhandler) | Turning the mouse wheel |
| [MouseArea](reference/touch.md#mousearea) | Clicks and movements of the mouse |
| [Keys](reference/touch.md#keys) | Reacts to the keyboard |
| [Shortcut](reference/touch.md#shortcut) | A key that works everywhere |

**Animation**

| | |
|---|---|
| [Behavior](reference/animation.md#behavior) | Every change of a property goes smoothly |
| [Endless animation](reference/animation.md#rotationanimation) | Goes on and on |
| [SequentialAnimation](reference/animation.md#sequentialanimation) | One after the other |
| [States](reference/animation.md#state) | Two looks, and the way between them |
| [SpringAnimation](reference/animation.md#springanimation) | Swings before it rests |

**Sound and video**

| | |
|---|---|
| [Video](reference/media.md#video) | A film |
| [MediaPlayer](reference/media.md#mediaplayer) | Music without a picture |
| [SoundEffect](reference/media.md#soundeffect) | A short sound, at once |

**Logic and data**

| | |
|---|---|
| [Property](reference/javascript.md#properties-signals-and-functions-of-your-own) | A value of your own |
| [Function](reference/javascript.md#properties-signals-and-functions-of-your-own) | Something to do, by name |
| [Signal](reference/javascript.md#properties-signals-and-functions-of-your-own) | Tells others that something happened |
| [Timer](reference/logic.md#timer) | Again and again, or once later |
| [Connections](reference/logic.md#connections) | Reacts to signals of another object |
| [Binding](reference/logic.md#binding) | Sets a property while something is true |
| [Loader](reference/items.md#loader) | Makes a part only when it's needed |
| [Component](reference/logic.md#component) | A part to make copies of |
| [Settings](reference/logic.md#settings) | Remembers values when the app is closed |
| [Load from the web](reference/javascript.md#the-web) | Asks a server and reads the answer |
| [Window](reference/pages.md#window) | Another window |

<!-- end of components -->

## When something doesn't work

**The Mac says Facet can't be opened.** It isn't signed by Apple. See [Installing](#on-a-mac).

**Android says the app isn't installed.** There's another Facet with a different key, usually one you built yourself. Uninstall that one first.

**"There are no QML files in …"** The folder is empty, or the files are further in than Facet looks. *New…* makes one there.

**The preview is empty.** Has the page a size and a color? An `Item` draws nothing. If the page begins with a `Window`, it needs `visible: true`, or it stays hidden in an app. Does something lie on top?

**The preview says "This can't be shown yet".** The file has a mistake since it was opened. The line below says which.

**The preview doesn't follow.** Look at the status line. If it's red, the change has a mistake. If it names another file, that one is being shown: press **Preview**. If the page hangs, choose *Start Again*.

**Something happens in my app but not in Facet, or the other way round.** Often it's the style. Plain `QtQuick.Controls` looks like the system's own on each device. Import a certain one, such as `QtQuick.Controls.Material`.

**A button ignores my `background`.** On a Mac, the system's own look can't be changed. Import `QtQuick.Controls.Basic` or `Material`.

**My list forgets its rows with each change.** They're in a `ListModel`. See [What stays](#what-stays).

**A picture doesn't show.** The name is counted from the QML file, and large and small letters matter on Android. After you've replaced a picture, choose *Start Again*.

**A button does nothing, or a text says *undefined*.** Look at the [messages](#messages-from-your-page).

**A value doesn't follow any more.** A script has set it, and that ends a binding. See [Bindings](reference/javascript.md#bindings).

**Everything is in the corner at the top left.** Nothing says where it should go. Use anchors or a layout.

**A layout ignores `width`.** In a `RowLayout` or `ColumnLayout`, use `Layout.preferredWidth` and `Layout.fillWidth`.

**A class in C++ is "not a type".** Does it have `Q_OBJECT` and `QML_ELEMENT`? Look at the status line, too: perhaps it couldn't be built. If you've just installed Qt or Apple's tools, choose *Preview › Build C++*.

**A value from C++ doesn't follow.** The property needs `NOTIFY`, and the function that changes the value has to `emit` that signal.

**Suggestions don't come.** The file has to be QML or C++. In C++ the first ones need a moment. In comments and in texts there are none. After a mistake further up, Facet sometimes can't tell where it is.

**The text is too small.** *View › Larger Text*, or **☰** on Android.

## What Facet does with your data

- **Your files stay where they are.** Facet writes into them only when you save, or make a new page. Until then your changes are in [drafts](#files-and-folders) in Facet's own folder.
- **It sends nothing.** There's no account, and it doesn't count what you do or look for updates. Only your own pages use the network, if you've written that. *Manual* opens this page in your browser.
- **It remembers** the last file, the sizes and colors you chose, the size of the text, what it may write by itself, and the folders whose C++ it may build.
- **What it builds** is in `~/Library/Caches/Facet`, never in your folder. You can delete that at any time.
- **On a Mac** these are in `~/Library/Preferences/com.facet.Facet.plist`, and the sample and the drafts are in `~/Library/Application Support/Facet`. What your previews keep with `Settings` is in
  `~/Library/Preferences/io.github.deveshrai.facet.Facet.plist`. You can delete all three. On Android they go with the app.

Facet is free software under the [GPL](../LICENSE), version 3 or later. The samples, the starter pages and the components of the toolbox are under the
[MIT license](../LICENSES/MIT.txt), so you can copy them into any app. What you make with Facet is yours, under any license.

## What's missing

Facet is young. What you may look for and not find yet:

- Replacing in all files at once, and renaming a property in all files that use it
- C++ with other libraries than Qt's
- Renaming something in C++ and in the pages at once
- Connecting to an app that runs already
- Going from a tap in the preview to the lines behind it, and changing colors and sizes in a panel
- Turning the preview, other text sizes, and languages from right to left
- Windows and Linux, iPhone and iPad

The [plan](PLAN.md) says what comes next.

## Getting help

- **Something is wrong, or missing?** [Open an issue](https://github.com/deveshrai/facet/issues). It helps to say which version and which device, and to add a small file that shows it.
- **About QML itself:** the [tutorials](tutorials/README.md), the [reference](reference/README.md), and [Qt's documentation](https://doc.qt.io/qt-6/qtquick-index.html).
- **About Facet's inside:** [Facet itself](reference/facet.md).
