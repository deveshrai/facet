# Facet itself

For people who want to start Facet from a script, add to its toolbox, or change the program.

[← API reference](README.md)

[Command line](#command-line) · [Environment](#environment) · [What it stores](#what-it-stores) · [The toolbox](#the-toolbox) ·
[Starter pages](#starter-pages) · [What it knows about Qt](#what-it-knows-about-qt) · [The preview](#the-preview) · [Classes](#classes) ·
[Tools](#tools) · [Tests](#tests)

## Command line

    facet [file or folder]

Without an argument it opens what was open last. On a Mac the program is inside the app:

    /Applications/Facet.app/Contents/MacOS/facet ~/projects/Weather

Started this way, the [messages](../MANUAL.md#messages-from-your-page) of your page show in the terminal, too.

With `--viewer` the same program is the preview. Facet starts it that way by itself; it can't be used without an editor to talk to:

    facet --viewer <file URL> --control <socket> --run <number> [--geometry x,y,w,h] [--testing]

## Environment

| Variable | |
|---|---|
| `FACET_MOBILE=1` | Shows the editor on a computer as it is on Android: with **☰**, larger rows, and no preview until you ask for it |
| `FACET_VIEWER` | Another program to use for the preview |
| `FACET_PICTURES` | For the tests: a folder to leave pictures in |
| `FACET_APPS` | For the tests: folders of apps to try, with `:` between them |
| `FACET_QT` | On a Mac: the Qt to build C++ with, such as `~/Qt/6.12.0/macos` with its whole path. Without it, Facet looks in `~/Qt`, `/opt/Qt` and at Homebrew's |
| `FACET_NO_COMPILER=1` | Doesn't build C++, but shows [stand-ins](../MANUAL.md#stand-ins) |

Qt's own work too, and are passed on to the preview: `QT_QUICK_CONTROLS_STYLE=Material` changes the look behind a plain
`import QtQuick.Controls`, `QT_SCALE_FACTOR` the size of everything.

## What it stores

| | On a Mac | On Android |
|---|---|---|
| **Settings:** the last file, the size and the colors of the preview, the text size | `~/Library/Preferences/com.facet.Facet.plist` | In the app's own storage |
| **The sample,** `Counter.qml` | `~/Library/Application Support/Facet/Facet/Samples` | In the app's own storage |
| **`Settings` of previewed pages,** all in one place | `~/Library/Preferences/io.github.deveshrai.facet.Facet.plist` | In the app's own storage |

It puts nothing into your folders except the files you make with *New…*.

## The toolbox

All components are in one text file, [`toolbox.txt`](../../toolbox.txt), which becomes part of the program:

    == Buttons
    -- Button | QtQuick.Controls | Something to press
    Button {
        text: "Press me"
        onClicked: console.log("pressed")
    }

| Line | |
|---|---|
| `== Group` | A group |
| `-- Name \| modules \| about` | A component. The modules it needs, with commas between them, are imported if they aren't yet |
| All up to the next one | What is written into the file |

To add one, write it there and build Facet. `tst_code` then loads it in three styles, inserts it three times into one file, and checks that it's
right each time. A few things to know:

- `id`s that are taken in the file get a number, so a second `pages` becomes `pages2`. So do a property or a function of
  the same name.
- It's indented to fit where it goes. Write it as if it stood at the left edge.
- The API reference takes its examples from here, by name.

## Starter pages

The pages of *New…* are in [`pages/`](../../pages), as plain QML. Their names and the lines below them are in the table `starters` in
[`workspace.cpp`](../../src/editor/workspace.cpp). The pictures are made by

    cmake --build build --target pictures
    build/pictures pages pages/pictures Material

with `DARK=1` for dark, `WIDE=1` for a tablet, and `PLAIN=1` without the round corners, to check how they look there.

## What it knows about Qt

[`types.json`](../../src/editor/types.json) has the types of Qt that suggestions come from, with their properties, signals, functions and choices. For another
version of Qt, make it again:

    tools/make-types.py ~/Qt/6.12.0/macos

It reads the descriptions that come with Qt (`.qmltypes` and `qmldir`). In the file, `modules` gives the types of each module and the
class behind each, `classes` what the classes have: `p` for properties (`!` at the end: read-only), `s` for signals with their arguments,
`m` for functions, `e` for choices, `base` for the class below, `attached` for what it writes on others.

## The preview

The preview is Facet's program once more, in a process of its own, so that a page that hangs or crashes doesn't take the editor
with it. Two things connect them:

1. **The files** go through Qt's own [preview service](https://doc.qt.io/qt-6/qtqml-tooling-qmlpreview.html), over a local socket. The preview asks the editor for every
   file and gets what is in the editor, saved or not.
2. **Everything else** goes over a second local socket, as one JSON object per line.

From the editor to the preview:

| `do` | With | |
|---|---|---|
| `change` | `stamp`, `number` | Files have changed. `stamp` is a file whose content is the number, to see that they've arrived |
| `open` | `file`, `stamp`, `number` | Show another file |
| `look` | `width`, `height`, `scheme`, `state` | The size (0: as it is), 0 for the system's colors, 1 for light, 2 for dark; and what to put back after a crash |
| `front` | | Come to the front |
| `quit` | | End |

From the preview to the editor:

| `is` | With | |
|---|---|---|
| `here` | | It has started and waits for `look` |
| `loaded` | | The file shows |
| `failed` | `why` | It couldn't be loaded, and there's nothing to show |
| `refused` | `why` | The changed file couldn't be loaded. The one before is still there |
| `state` | `values` | What the page has made of itself, for after a crash |
| `stacked` | | There are pages on a stack, so change it in place |
| `said` | `all` | What the page has said, up to 200 at a time: `text`, `file`, `line`, `times`, and `wrong` for mistakes |
| `hidden`, `shown` | | The window was put away, or came back |

Each carries `run`, the number of the preview, so that a late word from the one before is known as such.

**A change, step by step.** The editor waits for a pause of 80 milliseconds in the typing. It checks that the text can be read at all; if
not, it stops there and shows what's wrong. The preview loads the changed file in a second engine beside the first. If that works, it gets the
state of the first and takes its place in the window. If not, the first goes on.

**The state** is what differs from the beginning: for each object, found by its way from the root, the properties of your own and those of
Qt's that people change, such as `text`, `checked`, `currentIndex` and `contentY`. Those with a binding are left out, as they come
back by themselves. If the edit changed where a property *begins*, the new beginning wins.

**What the page says** is caught in the preview, where Qt would print it, and printed as well. It goes to the editor at once, or every
50 milliseconds if there's more. With each `loaded` the editor's list begins anew. For a moment the page before is still there, until the new one has drawn something; what it says then
is left out.

**On a stack,** starting again would lose the pages that were pushed. There Qt's hot reload changes the running page in place. It isn't used
for everything because it left traces: in 150 random edits, 7 of 15 pictures differed from a fresh start.

[docs/PLAN.md](../PLAN.md) has the measurements.

**C++** is built by `Native`, with Qt's own tools and without CMake: `moc` for the headers with `Q_OBJECT`, `qmltyperegistrar` for the types, `clang++` for each file, all into one library. On Android these
are in the package as `libfacet_*.so`, since only from there an app may start programs; `tools/make-compiler.sh` builds the compiler, and `tools/make-kit.py` packs it with the headers it reads. What
hasn't changed isn't built again. The preview is started with `--library`, loads it, and registers the types in a module called `FacetNative`. The `qmldir` that Facet makes up for each folder
imports that, so pages know the types without an import, as in an app. A new library needs a new process; the page gets back what it had made of itself.
The packaged Facet has its own copy of Qt, and the library uses that one. Only parts of Qt that Facet doesn't have come from the Qt it was built with.

**What isn't code** the preview reads and writes itself. If Facet sent it such files, what an app saves would stay in the preview's memory.

## Classes

The program is C++ with an interface in QML. `src/editor` doesn't need Qt's private parts, `src/preview` does and keeps them to itself.

| Class | |
|---|---|
| [`Workspace`](../../src/editor/workspace.h) | A folder, its open files and the preview of one of them. The interface in `qml/` talks only to this |
| [`File`](../../src/editor/file.h) | An open file: its text, its undo history, whether it has changed on the disk |
| [`Scan`](../../src/editor/scan.h) | Reads QML that is still being written: objects, what they declare, what is at a place |
| [`Completer`](../../src/editor/completer.h) | What could follow at a place |
| [`CppFile`, `CppTypes`](../../src/editor/cpp.h) | What a C++ file has for QML, and the stand-ins made of that |
| [`Native`](../../src/editor/native.h) | Builds the C++ of a folder into a library for the preview |
| [`Hints`](../../src/editor/hints.h) | What could follow at a place in C++: asks the compiler |
| [`Members`](../../src/editor/members.h) | A new property, function or signal in all the places of a class it needs |
| [`Tool`](../../src/editor/toolbox.h) | The components of the toolbox, and how one gets into a file |
| [`Messages`](../../src/editor/messages.h) | What the page has said, as a model for a list |
| [`Session`](../../src/preview/session.h) | One preview: starts it, sends changes, hears how it went, starts it again after a crash |
| [`PreviewLink`](../../src/preview/previewlink.h) | The editor's end of Qt's preview service |
| [`Starter`](../../src/preview/starter.h) | Starts the preview as a process, or on Android as an activity |
| [`State`](../../src/preview/state.h) | What a page has made of itself, and how it's put back |
| `Viewer`, in [`viewer.cpp`](../../src/preview/viewer.cpp) | The other end: shows the file |

### Workspace

It's a QML type, so all of this can be used from `qml/`:

| Property | |
|---|---|
| `folder` | The open folder |
| `names` | The files in it, from there |
| `files` | The open files, as `File` objects |
| `current` | The one in front, or null |
| `modified` | Whether any of them has changes that aren't saved |
| `previewed` | The file in the preview |
| `running`, `hidden` | Whether there is a preview, and whether it's out of sight |
| `problem`, `problemName`, `problemLine` | What's wrong and where. Empty if all is well |
| `messages` | What the page says: a model with `text`, `place`, `times`, `wrong`, `inFile`. Also `count`, `clear()`, `copy()`, and the newest mistake as `trouble`, `troubleName`, `troubleLine` |
| `mobile` | Whether it's to look as on Android |
| `font`, `textSize` | The font of the editor, and how much larger than usual |
| `toolbox` | The components: `group`, `name`, `about`, `index` |
| `pages` | The starter pages: `name`, `about`, `file`, `picture` |

| Function | |
|---|---|
| `open(url)` | Opens a file or a folder |
| `openName(name)`, `show(file)`, `close(file)` | Opens one of the folder, brings one to the front, closes one without asking |
| `save(file)`, `saveAll()` | False if it didn't work; `problem` says why |
| `preview(file, rect)` | Shows a file. With null, the same one anew |
| `showPreview()`, `stopPreview()`, `look(width, height, scheme)` | |
| `refresh()` | Looks for files that have changed on the disk |
| `offers(position, composing, asked)` | What to suggest: `from`, `written`, `sure`, `list` |
| `take(from, to, offer)` | Writes one of them. Returns the place for the cursor |
| `insertComponent(index, position)` | Writes one from the toolbox. Returns the place for the cursor |
| `newLine(from, to)`, `indent(from, to, out)`, `toggleComment(from, to)` | What Return, Tab and *Comment* do |
| `find(text, from, back)` | Where it is, or -1 |
| `freeName(like)`, `newFile(name, page)` | A name that isn't taken; makes a file and returns what's wrong, if anything |
| `goToProblem()`, `goToMessage(row)` | Opens the file with the mistake, or the one a message is from, and returns the place |

## Tools

| | |
|---|---|
| `tools/make-dmg.sh <Qt>` | The Mac app in a disk image |
| `tools/make-apk.sh <Qt for Android> <Qt for this computer> <keystore> <password file>` | The Android package, signed |
| `tools/make-types.py <Qt>` | `types.json` |
| `tools/make-reference.py` | The pages of this reference. Says what in [about.txt](about.txt) isn't in Qt |
| `tools/check-docs.py build/documents` | Tries all the QML in `docs/`, goes through the tutorials step by step, and writes `samples/` |
| `build/shots samples docs/pictures` | The manual's pictures of Facet, after `cmake --build build --target shots` |
| `tools/release.sh` | Publishes what is in `dist/` |

## Tests

    ctest --test-dir build

| | |
|---|---|
| `tst_code` | Suggestions, the toolbox and the starter pages, without a window. Among others, 1,500 random broken texts |
| `tst_preview` | The preview by itself: changes, state, mistakes, crashes, a hang |
| `tst_editor` | The whole editor with keys and clicks, and the preview beside it |
| `tst_mobile` | The same as on a phone and a tablet |
| `soak <folder> [edits] [seed]` | Not a test but a search for trouble: random edits to a copy of an app, compared with a fresh start each time |

They keep their settings apart from yours.
