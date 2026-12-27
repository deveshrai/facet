# Plan

## What it is built on

**Hot reload in Qt 6.12.** Qt has had a service for previews for years: a program started with it takes
changed QML files over a connection. Since 6.12 it compares the new file with what is running and changes
only the difference. Objects stay alive, and the app stays on the page it was on. Some
changes still rebuild part of the scene, and a few can't be applied at all; then Qt says so, and the scene has
to be loaded again. ([Qt's article](https://www.qt.io/blog/hot-reload-in-qt-6.12))

**Qt's own libraries for QML.** They are part of Qt, under the LGPL or GPL:

| For | Library |
|---|---|
| Talking to the preview service | `QmlDebug` |
| Reading and changing QML files | `QmlDom` |
| Completion and checks | `QmlLS`, the QML language server |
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
- **The viewer is for plain QML.** It has Qt Quick and its controls, but not the C++ of your app.
- **Your app is for everything else.** It has its own types and data. It needs a debug build with
  `QT_QML_DEBUG`, which opens a port, so never in a release.
- **Facet's interface is Qt Quick itself**, one layout that adapts from phone to desktop.

## What has been found out

Measured on 27 December 2026, on a Mac with an M3.

- **It's fast.** A change of a color was in the running preview after 4 to 44 ms. The editor waits 80 ms for a
  pause in the typing first.
- **State stays**, also when an item is added, a component in another file changes, or a singleton does.
- **Mistakes are harmless.** Text that can't be read isn't sent. A name that doesn't exist is reported with
  its line, and the next right version is taken up in place.
- **After a hang** a new preview is there in about half a second. After a crash, the next change starts one.
- **No build is needed.** `pragma Singleton` normally needs a `qmldir` that CMake writes. Facet makes up its
  lines, so Quarry's Barista and Weather run straight from their folders.
- **C++ types are the limit.** Of seven Quick samples, those two run, two show without their
  data, and three don't start because they need modules or types from their own C++.
- **Android works too.** The preview ran in a second process, and Android put it beside the editor in a
  split screen by itself. Seen once, on an emulator; editing there hasn't been tried.

## Steps

| | Step | Done when |
|---|---|---|
| 1 ✅ | **Prove it.** The smallest editor and viewer, on the Mac. Android follows once the Mac is good. | A color changed in the text shows in the preview in under a second, and the page you were on stays |
| 2 | **An editor to work in.** Done: folders, tabs, mistakes marked in the text, undo, search. To do: completion, replace. | An hour of real work without missing another editor |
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
- **C++ types.** For the viewer, stand-ins with made-up data may be enough. Otherwise, connect to the app.
- **iPhone and iPad.** Not planned yet. An app there can't start another process.
- **The name.** Unrelated software is called Facet too, among them a well-known Rust library. No trademark
  search has been made; do one before a store listing or money.

## Why not Qt Quick Designer

It comes with Qt Creator and does drag and drop now. But it is a part of the IDE, not an app, its panels are
made for a mouse and a large screen, and its canvas depends on memory shared with a helper program, which
Android would need reworked. Qt Design Studio, its bigger sibling, runs on desktop systems only.
