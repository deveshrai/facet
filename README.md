# Facet

![Facet: a QML editor for Mac, Android and Googlebook OS, with a live preview](docs/banner.jpg)

**In the making.** [Download](https://github.com/deveshrai/facet/releases) it for the Mac or Android. On Android
you can also make it yourself with Quarry: *File › Open from Git Link…*

An editor for Qt Quick interfaces with a live preview. You change the QML, and the interface changes
as you watch, without a build. It runs on the Mac and, still new and little tested, on Android. Windows and
Linux are to follow.

![Facet on the Mac, with one of Quarry's samples and its preview](docs/facet-mac.png)

![Suggestions, the toolbox, and the pages to start from](docs/facet-new.png)

**[Manual](docs/MANUAL.md)** · **[Tutorials](docs/tutorials/README.md)** · **[API reference](docs/reference/README.md)**

A facet is a face cut into a stone and polished. Facet comes from
[Quarry](https://github.com/deveshrai/quarry), the Qt IDE for Android, but it is an app of
its own: you don't need Quarry to use it.

## What it does now

- **C++ behind the pages.** Put a class into a page, call its functions, and Facet builds it as you write and runs it in the preview,
  without a project. On Android the compiler is in the app. Suggestions in C++ come from the compiler, too.
- **Suggestions while you type:** properties, values, types, and your own ids, components and C++ classes.
- **12 pages to start from**, from a blank one to a dashboard or a chat.
- **A toolbox with 100 components.** A click writes one at the cursor, with the imports it needs.
- **Live preview.** What you type shows a moment later, saved or not. The app stays where it was: its
  counters, texts, tabs and scroll positions.
- **All files of a folder.** Edit a component or a singleton, and the page that uses it follows. No
  CMake and no build: open the folder with the QML files.
- **Phone, tablet or window**, in light or dark.
- **Mistakes** are marked in the text, and the preview goes on with the last version that worked.
- **What the page says while it runs:** errors and `console.log`, with a click to the line.
- **A preview that crashes** comes back where it was, and leaves the editor alone. It has a process of its own.
- **Export as a Qt project** that Qt Creator and Quarry build into an app.
- **A menu for everything:** right-click, or press and hold, in the text, on files, tabs and components. Rename, duplicate and move
  lines, tidy up, go to where a name comes from, change a color, wrap an object in a layout.
- **Brackets and quotes close themselves**, and tidying up can be automatic, if you want that.
- Tabs, undo for each file, find and replace, drafts of what isn't saved, and files changed by other programs.

**What it can't show yet:** C++ that needs other libraries than Qt's. The pages show with stand-ins then.

## What comes next

1. **Your real app, too.** Connect to one that is running, on the same device or on another one, and
   edit its interface while it runs. Edit on the computer, watch it on the tablet.
2. **From the picture to the code.** Tap something in the preview to get to the lines that make it.
3. **Edit without typing.** Colors, sizes, margins and fonts in a panel, written into your QML as if you
   had typed them.
4. **Drag and drop**, once the rest is solid.

Your files stay plain QML and C++. Facet adds nothing to them, so any other editor can open them.

[docs/PLAN.md](docs/PLAN.md) has the steps and the open questions, and the
[issues](https://github.com/deveshrai/facet/issues) follow them.

## Installing

**Mac:** Open the disk image and drag Facet to Applications. It isn't signed by Apple, so the Mac refuses it the first
time: open *System Settings › Privacy & Security*, scroll down and choose *Open Anyway*.

**Android** (arm64): Open the APK on the device and allow your browser or file manager to install it. If you have
built Facet with Quarry on the same device, uninstall that one first: it is signed with another key. To open folders
such as Documents, Facet asks for *All files access*.

**Googlebook OS** is built on Android, so the same APK is meant for Googlebooks with an arm64 processor, such as the
Snapdragon in Dell's and HP's. That hasn't been tried yet. For the ones with Intel processors there is no download for now:
[build it from source](#for-googlebooks-with-intel-processors).

## Building

It needs Qt 6.12.

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=~/Qt/6.12.0/macos
    cmake --build build
    ctest --test-dir build
    open build/facet.app

`tools/make-dmg.sh ~/Qt/6.12.0/macos` makes a disk image with an app that needs no Qt.
`tools/make-apk.sh` makes the Android package; its first lines say what it needs. The compiler in it comes from
`tools/make-compiler.sh`, which has to run once before and takes about half an hour. Without it, C++ is shown with stand-ins.

### For Googlebooks with Intel processors

On a Mac or Linux computer, with Android's SDK and NDK:

1. In Qt's installer, choose *Android* under Qt 6.12.0, besides the Qt for your computer, and
   *Qt Multimedia* if your previews play sound or video.
2. Make a key to sign with, once. It asks for a password; put the same one in a file, `password.txt`:

       keytool -genkeypair -keystore my.keystore -alias facet -keyalg RSA -keysize 4096 -validity 36500

3. Build with Qt's `android_x86_64` folder, and install the APK from `dist/`:

       tools/make-apk.sh ~/Qt/6.12.0/android_x86_64 ~/Qt/6.12.0/macos my.keystore password.txt

It builds that way, but the result hasn't been run on an Intel Googlebook yet. Please
[tell](https://github.com/deveshrai/facet/issues) how it goes.

## License

Facet is under the [GPL-3.0](LICENSE) or later. The [samples](samples), the [pages to start from](pages) and the
[toolbox's components](toolbox.txt), and the [classes to start from](cpp), are under the [MIT license](LICENSES/MIT.txt), so that you can copy them into any app.
What you make with Facet is yours, under any license.
