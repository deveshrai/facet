# Facet's changes

## 0.6.0

**C++ on Android, too**
- The compiler is part of the app now. Classes are built on the phone or tablet as you write, and the preview runs them, as on a Mac. Nothing to install, and no export needed to try something.
- `QtQuick.LocalStorage` works on Android: the SQL driver was missing.

**Suggestions in C++**
- They come from the compiler: members of Qt's classes and yours, what a function takes, functions to override, headers. A class of Qt that isn't included yet brings its `#include`.

**From the page into C++ and back**
- *Components* has a group *C++*. It makes a new class and writes a first use of it into the page, or puts in one you have.
- In a class, *Add Property*, *Add Function* and *Add Signal* write all that belongs to one, in the `.h` and the `.cpp`.

**Repaired**
- *Close Brackets and Quotes* didn't work with on-screen keyboards on Android.
- A crash of the preview is noticed on Android as well, and it comes back.
- A page left open from another folder finds the classes beside it.
- In 0.5.0 the menu *Put into* could lie open over the file list when Facet started.
- On Android, the preview could come back alone after an update of Facet, and say that something can't be shown.


## 0.5.0

**C++ behind the pages**
- *File › New C++ Class…* begins a class: one that all pages share, an object, a list, or an item that is painted. Each is a working example.
- **On a Mac,** Facet builds the C++ in the folder as you write, and the preview runs it. No project, no button. It needs Qt 6.12 and Apple's command line tools. Mistakes show
  in the status line with their place, warnings and `qDebug()` in *Messages*.
- **On Android** and where there's no compiler, stand-ins take its place: the class is known with all it has, but its functions do nothing.
- Suggestions and *Go to Definition* know your classes. **F4** goes from a `.h` to its `.cpp` and back. *Tidy Up*, colors and the other commands work in C++ files, too.
- *Export as Qt Project* takes the C++ along.
- Whole projects can be opened as they are. Facet asks before it builds C++ it didn't begin.
- [Tutorial 8](docs/tutorials/8-with-cpp.md) makes a page with a class behind it.

**What Facet writes by itself**, both in the *Code* menu, or in **☰**
- *Close Brackets and Quotes:* the other one comes with it. On at first.
- *Tidy Up Automatically:* when you save, when you paste, and at a bracket that closes. Off at first.

**The preview**
- `import MyApp` and `qrc:/qt/qml/MyApp/…` work in the folder of a project with a `CMakeLists.txt`.
- What a page or its C++ writes into a file that's there already gets to the disk. Before, it stayed in the preview's memory.
- After it had to start again, the preview comes back where you had moved it.
- *Tidy Up* puts an `else` below its `if` when that is inside another one without brackets.

## 0.4.0

**Export as a Qt project**
- *File › Export as Qt Project…* makes a project of your pages that Qt Creator and Quarry can build and install: `CMakeLists.txt`,
  `main.cpp`, and the QML files with the pictures, sounds and fonts they use. A page that isn't a window gets one around it.

**A menu wherever you right-click, or press and hold**
- **In the text:** cut, copy, paste, delete, select all, undo and redo, and what was missing: *Select More*, *Duplicate*, *Delete Lines*, *Move Up* and
  *Move Down*, *Indent* and *Outdent*, *Tidy Up*, *Rename*, *Put into* a Column or another type, *Go to* where a name comes from, *Go to Line*,
  *Change Color* and *Help* on the type. The new *Code* menu has them, too.
- **On files and folders:** new files and folders, rename, duplicate, delete, copy the path. If you rename a component, Facet can also change it in the files that use it.
- **On tabs, components and messages** as well.
- Every line in these menus and in **☰** has an icon.

**Finding**
- *Replace*, one or all. The search shows which match it's at, and can look for whole words, or for capitals as written.
- *Find in All Files*.

**Also new**
- *Save As…*
- After *Undo*, lines could be drawn on top of each other if the change was in several places.

## 0.3.2

**What you haven't saved is kept**
- If Facet is ended before you save, your changes are there again the next time, still as changes that aren't saved. On Android that
  happens without a word when the system needs memory for another app. It helps after a crash and an empty battery, too.
- *Undo* takes you back to what's in the file. If another program has changed the file meanwhile, Facet says so before it replaces that.
- Your files stay as they are until you save. The drafts are in a private folder of Facet's own, and go when you save, or close without saving.

## 0.3.1

**Easier to find your way**
- Every group and every component in the toolbox has a picture of its own, and each group a color.
- *Files* shows folders as folders, with the files inside them. Click one to close or open it. Before, a file in a folder was one long name.

**Better on Android**, found on a foldable phone
- The on-screen keyboard no longer opens by itself when Facet starts or a file is opened. Tap the text to write.
- With the keyboard open, the list of messages left no room for the code. It's smaller then, and in a very low window it makes way altogether.
- When the keyboard opens, the line you tapped stays in sight.
- Suggestions stay inside the window when the preview opens beside it.
- Closing the preview no longer adds "makeCurrent(): no EGLSurface" and two more to the messages. Those were Qt's own, not your page's.

## 0.3.0

**What your page says while it runs**
- Mistakes that only turn up then, such as a function that doesn't exist or a picture that isn't there, show in the status line,
  which turns yellow. A click goes to the line.
- *Messages* has them all in a list, together with what the page writes with `console.log`. Open it at the right of the status line,
  under *Preview › Messages*, or in **☰** on Android. Until now these went to the terminal, and on Android to a log that only a computer can read.
- A mistake that repeats is counted, not listed again. A change begins a new list, so what you've repaired is gone.
- The messages stay when the preview closes, and after a crash.

**License**
- The samples, the starter pages and the toolbox's components are now under the MIT license, so you can copy them into any app.
  Facet itself stays under the GPL.

## 0.2.2

**To read**
- A [manual](https://github.com/deveshrai/facet/blob/main/docs/MANUAL.md), also in the menu under *Help › Manual*, or in **☰** on Android.
- Seven [tutorials](https://github.com/deveshrai/facet/blob/main/docs/tutorials/README.md): a counter, a profile card, a task list, a recipe book, the weather
  from the web, a thermostat, and how such pages become an app.
- An [API reference](https://github.com/deveshrai/facet/blob/main/docs/reference/README.md) of 295 types, with their properties, signals and functions.

**Better**
- A page that uses `https` shows at once. On a Mac the preview could take 8 seconds, because Qt first looked through the
  system's folders, one file at a time.
- `Settings` in a previewed page have a place of their own on Android. Qt complained that they had none.

## 0.2.1

- When Facet is force-quit or crashes, its preview closes too. It could stay behind, unseen and busy. That was so in all
  versions before.
- For everything new in 0.2, see [0.2.0](https://github.com/deveshrai/facet/releases/tag/v0.2.0): suggestions while you type,
  12 starter pages, a toolbox with 100 components, and an icon.

## 0.2.0

**Suggestions while you type**
- A list opens below the cursor with what fits there: properties, signals, types, the values a property takes,
  what an object has after a dot, your own ids, functions and components, and modules to import.
- *Return* or *Tab* takes one, *Escape* closes the list, and *Ctrl+Space* opens it (Control+Space on a Mac). On
  a touchscreen, tap one.
- A type that needs another import brings it along.

**New pages**
- *New…* begins a file with one of 12 pages: blank, app window, tabs, side menu, list and details, gallery,
  form, sign in, settings, dashboard, chat or welcome.

**Components**
- A toolbox beside the files has 100 of them in 13 groups, with a search. A click writes one at the cursor, as part of
  the object there, with the imports it needs. *Undo* takes all of it back at once.

**Also**
- Facet has an icon.
- Lines of the file before no longer stay on the screen when you write right after opening another one.

## 0.1.2

- An APK for Android, for arm64 devices. The editor and the preview share the screen where Android can do that.
- Nothing has changed for the Mac: [0.1.1](https://github.com/deveshrai/facet/releases/tag/v0.1.1) is the newest there.

## 0.1.1

- Previewing another file takes a moment instead of a new start: it opens in the preview that's there.
- Components written while the preview runs are known to it at once, in files of their own or with
  `component` in the same file. They were "not a type" until it was started again.
- Files changed by another program show in the preview when you come back to Facet, open or not.
- A file with a mistake from the start has a preview that says what's wrong, instead of none.
- *Undo* and *Redo* in the menu are no longer grey when there is something to undo.
- For Android, built from source: a menu, the folder's files in a drawer on phones, folders in the shared
  storage. Back puts the preview out of sight, and *Preview* brings it back as it was.

## 0.1.0

The first release, for the Mac.

- An editor for QML with tabs, find, undo for each file, comments and indenting.
- A live preview in a window of its own, from any folder with QML files, without a build.
- What the app has made of itself stays when its files change: counters, texts, tabs, scroll positions.
- Phone, tablet and window sizes, light and dark.
- Mistakes are marked, and the preview goes on with the last version that worked. If it crashes it comes back
  where it was.
