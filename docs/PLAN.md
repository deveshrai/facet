# Plan

## What it is built on

**Loading again, with the state kept.** The preview starts the changed file next to the old one, gives it what
the app had made of itself, and swaps them. What you see is always what a fresh start would show.

**Qt's preview service** brings the changed files into the preview, also unsaved ones. Since 6.12 it can change
a running app in place, too ([hot reload](https://www.qt.io/blog/hot-reload-in-qt-6.12)). Facet uses that only
where starting again would lose something: pages pushed on a stack. It was meant to be the way for everything,
but in 150 random edits to one of Quarry's samples it crashed 4 times, and 7 of 15 pictures differed
from a fresh start: backgrounds of controls went missing and drawn paths stayed as they were. For running
apps with their own C++ it is still the only way.

**Qt's own libraries for QML.** They are part of Qt, under the LGPL or GPL:

| For | Library |
|---|---|
| Talking to the preview service | `QmlDebug` |
| Reading and changing QML files | `QmlDom` |
| Checks, later | `QmlLS`, the QML language server |
| Tidy output | `QmlFormat` |

They are private: Qt may change them in any release. So Facet is tied to one version of Qt at a time, 6.12 to
begin with, and all use of them goes in one place in the code.

These libraries are in Qt 6.12.0 for macOS, and in Quarry's Qt for Android. Windows and Linux were not
looked at.

## How it works

```
 Facet                                    either
┌───────────┬─────────────┐              ┌──────────────────────────────────┐
│ files     │ QML text    │  changed     │ Viewer: a small program of       │
│           │             │  files  ───► │ Facet's own that shows one file  │
│ properties│             │              ├──────────────────────────────────┤
│           │             │ ◄─── errors, │ Your app, a debug build, on this │
└───────────┴─────────────┘      taps    │ device or another one            │
                                         └──────────────────────────────────┘
```

- **The preview is another process.** QML that hangs or crashes then doesn't take the editor and your unsaved
  work with it.
- **The viewer is for plain QML,** and for the C++ in the folder: Facet builds that into a library, which the
  viewer loads. Without a compiler it gets stand-ins made from the headers.
- **Your app is for everything else.** It has its own types and data. It needs a debug build with
  `QT_QML_DEBUG`, which opens a port, so never in a release.
- **Facet's interface is Qt Quick itself**, one layout that adapts from phone to desktop.

## What has been found out

Measured on 27 December 2026, on a Mac with an M3.

- **It's fast.** A change shows 5 ms later in a small file, and in under half a second in the largest of
  Quarry's samples. The editor waits 80 ms for a pause in the typing first.
- **State stays**, also when an item is added, a component in another file changes, or a singleton does.
- **Mistakes are harmless.** Text that can't be read isn't sent. A name that doesn't exist is reported with
  its line, and the next right version is taken up in place.
- **It's right.** 1,000 random edits to four samples: no crash, and all 100 comparisons with a fresh start the
  same (`tests/soak.cpp`).
- **After a hang** a new preview is there in about half a second. After a crash it comes back by itself.
- **No build is needed.** `pragma Singleton` normally needs a `qmldir` that CMake writes. Facet makes up its
  lines, so Quarry's Barista and Weather run straight from their folders.
- **C++ types were the limit.** Of seven Quick samples, those two ran, two showed without their
  data, and three didn't start because they need modules or types from their own C++. Since 0.5, 7 of Quarry's 11
  Quick samples with C++ are built and run from their folders in 2 to 5 seconds. Two need libraries that aren't Qt's, and two
  crash without the shaders that CMake compiles for them.
- **Android works too.** The preview ran in a second process, and Android put it beside the editor in a
  split screen by itself. Seen once, on an emulator; editing there hasn't been tried.

- **A compiler on Android.** An app may start programs there only if they came with it as libraries, and may load libraries that it has
  made itself. That's enough: clang and its linker for one kind of processor are one program.
- **Completion without the language server.** That is a program of its own, needs a build folder to know
  much, and has to be packed specially for Android. Facet reads the text itself (`src/editor/scan.cpp`) and has a table of
  Qt's types (`src/editor/types.json`, made by `tools/make-types.py`). 3,000 lines take 1 ms.

## Steps

| | Step | Done when |
|---|---|---|
| 1 ✅ | **Prove it.** The smallest editor and viewer, on the Mac. Android follows once the Mac is good. | A color changed in the text shows in the preview in under a second, and the page you were on stays |
| 2 | **An editor to work in.** Done: folders, tabs, mistakes marked in the text, undo, search and replace, completion, starter pages, a toolbox, menus, drafts, C++ classes, export as a Qt project. | An hour of real work without missing another editor |
| 3 | **Preview sizes.** Done: phone, tablet, window; light and dark. To do: turning, text size, right to left. | The Qt Quick samples can be checked at every size without building them |
| 4 | **Running apps.** Connect to a debug build here or on another device. | Editing on the Mac changes a sample running on the tablet |
| 5 | **Tap to find the code.** | A tap opens the right line in the samples |
| 6 | **A panel for properties.** | What it writes looks typed by hand, and undo works |
| 7 | **First release**, for Android, macOS, Windows and Linux. | Installed and used on each |
| 8 | **Drag and drop**, planned when 5 and 6 are in use. | |

The Qt Quick apps among [Quarry's samples](https://github.com/deveshrai/quarry-samples) are the test
files all along.

## Open questions

- **On a phone** there is no room beside the editor. A split screen, or switching between the two?
- **Projects in Quarry.** Android keeps apps out of each other's files. Quarry has to hand a project over, or
  the project has to be in a shared folder. An *Open in Facet* in Quarry is the goal.
- **Modules.** A file that imports something the viewer doesn't have can't be shown. Which modules come with
  it decides the size of the download.
- **iPhone and iPad.** Not planned yet. An app there can't start another process.
- **The name.** Unrelated software is called Facet too, among them a well-known Rust library. No trademark
  search has been made; do one before a store listing or money.

## Why not Qt Quick Designer

It comes with Qt Creator and does drag and drop now. But it is a part of the IDE, not an app, its panels are
made for a mouse and a large screen, and its canvas depends on memory shared with a helper program, which
Android would need reworked. Qt Design Studio, its bigger sibling, runs on desktop systems only.
