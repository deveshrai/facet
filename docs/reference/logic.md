<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->
# Logic, data and the system

What doesn't show on the screen.

[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)

[QtObject](#qtobject) · [Component](#component) · [Timer](#timer) · [Connections](#connections) · [Binding](#binding) · [Settings](#settings) · [StandardPaths](#standardpaths) · [SystemInformation](#systeminformation) · [Application](#application) · [Screen](#screen) · [CameraPermission](#camerapermission) · [MicrophonePermission](#microphonepermission) · [LocationPermission](#locationpermission) · [BluetoothPermission](#bluetoothpermission) · [ContactsPermission](#contactspermission) · [CalendarPermission](#calendarpermission) · [WorkerScript](#workerscript) · [XmlListModel](#xmllistmodel) · [XmlListModelRole](#xmllistmodelrole) · [LocalStorage](#localstorage) · [LoggingCategory](#loggingcategory) · [Accessible](#accessible) · [LayoutMirroring](#layoutmirroring) · [GraphicsInfo](#graphicsinfo) · [WindowContainer](#windowcontainer)

## QtObject

An object without a look that only holds properties and functions. Like every object it has an `objectName`, for tests and for C++.

[Qt's page](https://doc.qt.io/qt-6/qml-qtqml-qtobject.html)

## Component

A pattern to make things of. It's nothing by itself until a `Loader`, a list or `createObject` uses it.

[Qt's page](https://doc.qt.io/qt-6/qml-qtqml-component.html)

| Name | Kind | What it is |
|---|---|---|
| `status` | choice, read-only | Whether it can be used: `Component.Ready`. Also `Component.Null`, `Component.Loading`, `Component.Error`. |
| `progress` | real, read-only | How much has been loaded. |
| `errorString()` | function | What's wrong with it. |
| `createObject(parent, properties)` | function | Makes one: `component.createObject(parent, { x: 10 })`. |
| `incubateObject()` | function | Makes one in small steps. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `Component.onCompleted` | signal | In any object: it's there, with all that's in it. `Component.onCompleted: …` |
| `Component.onDestruction` | signal | In any object: it's about to go. |

*Also there:* `url`.

```qml
Component {
    id: dot
    Rectangle { width: 20; height: 20; radius: 10; color: "#4fb8d8" }
}
```

## Timer

Does something after a while, or again and again.

`import QtQml` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-timer.html)

| Name | Kind | What it is |
|---|---|---|
| `interval` | int | After how many milliseconds. |
| `repeat` | bool | Whether again and again. |
| `running` | bool | Whether it runs. |
| `triggeredOnStart` | bool | Whether once at the beginning, too. |
| `onTriggered` | signal | It's time. |
| `start()` | function | Begins. |
| `stop()` | function | Ends it. |
| `restart()` | function | Begins to wait anew. |

```qml
Timer {
    interval: 1000
    running: true
    repeat: true
    onTriggered: console.log(new Date().toLocaleTimeString())
}
```

## Connections

Reacts to the signals of another object: `function onClicked() { … }`.

`import QtQml` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-connections.html)

| Name | Kind | What it is |
|---|---|---|
| `target` | QtObject | Which object. |
| `enabled` | bool | Whether it does. |
| `ignoreUnknownSignals` | bool | Whether it's quiet about signals that aren't there. |

```qml
Connections {
    target: Application
    function onStateChanged() {
        console.log("state", Application.state)
    }
}
```

## Binding

Binds a property of another object, or only while something is true.

`import QtQml` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-binding.html)

| Name | Kind | What it is |
|---|---|---|
| `target` | QtObject | Which object. |
| `property` | string | Which property, as a text. |
| `value` | var | To what. |
| `when` | bool | Only while this is true. |
| `restoreMode` | choice | What it goes back to afterwards. One of `Binding.RestoreNone`, `Binding.RestoreBinding`, `Binding.RestoreValue`, `Binding.RestoreBindingOrValue`. |
| `delayed` | bool | Whether it waits until everything has settled. |

```qml
Binding {
    target: null // the id of an object
    property: "opacity"
    value: 0.5
    when: false
}
```

## Settings

Keeps the properties you write into it when the app is closed. In `QtCore`.

`import QtCore` · [Qt's page](https://doc.qt.io/qt-6/qml-qtcore-settings.html)

| Name | Kind | What it is |
|---|---|---|
| `category` | string | Keeps them apart from others, under this name. |
| `location` | url | A file for them, instead of the system's place. |
| `value(key, defaultValue)` | function | A value by its name, also one that has no property. |
| `setValue(key, value)` | function | Writes one. |
| `sync()` | function | Writes everything to the disk now. |

```qml
Settings {
    category: "page"
    property int visits: 0
    Component.onCompleted: visits += 1
}
```

## StandardPaths

The folders of the system. In `QtCore`.

`import QtCore` · [Qt's page](https://doc.qt.io/qt-6/qml-qtcore-standardpaths.html)

| Name | Kind | What it is |
|---|---|---|
| `writableLocation(type)` | function | A folder to write to: `writableLocation(StandardPaths.DocumentsLocation)`. |
| `standardLocations(type)` | function | All folders of a kind. |
| `locate(type, fileName, options)` | function | Looks for a file there. |
| `displayName(type)` | function | What the system calls it. |

*Also there:* `findExecutable()`, `locateAll()`.

## SystemInformation

What the app is running on.

`import QtCore` · [Qt's page](https://doc.qt.io/qt-6/qml-qtcore-systeminformation.html)

| Name | Kind | What it is |
|---|---|---|
| `prettyProductName` | string, read-only | The system in words. |
| `productType` | string, read-only | The kind: `"android"`, `"macos"`. |
| `productVersion` | string, read-only | Its version. |
| `currentCpuArchitecture` | string, read-only | The processor. |

*Also there:* `bootUniqueId`, `buildAbi`, `buildCpuArchitecture`, `byteOrder`, `kernelType`, `kernelVersion`, `machineHostName`, `machineUniqueId`, `wordSize`.

## Application

The app itself. `Qt.application` is the same.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-application.html)

| Name | Kind | What it is |
|---|---|---|
| `state` | choice, read-only | Whether it's in front: `Qt.ApplicationActive`. Also `Qt.ApplicationSuspended`, `Qt.ApplicationHidden`, `Qt.ApplicationInactive`. |
| `active` | bool, read-only | The same as yes or no. |
| `name` | string | Its name. In Facet's preview it's Facet's. |
| `version` | string | Its version. |
| `displayName` | string | The name people see. |
| `organization` | string | Who made it. |
| `domain` | string | The web address of them. |
| `arguments` | list of string, read-only | What it was started with. |
| `font` | font, read-only | The usual font. |
| `layoutDirection` | choice, read-only | Whether the language goes from right to left. One of `Qt.LeftToRight`, `Qt.RightToLeft`, `Qt.LayoutDirectionAuto`. |
| `screens` | list of ScreenInfo | The screens there are. |
| `styleHints` | StyleHints | Habits of the system: `styleHints.colorScheme` is light or dark. |
| `onAboutToQuit` | signal | It's about to end. |

*Also there:* `supportsMultipleWindows`.

## Screen

The screen an item is on.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-screen.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `Screen.width` | int, read-only | How wide it is. |
| `Screen.height` | int, read-only | How high it is. |
| `Screen.desktopAvailableWidth` | int, read-only | The same without the system's bars. |
| `Screen.desktopAvailableHeight` | int, read-only | The same without the system's bars. |
| `Screen.devicePixelRatio` | real, read-only | How many real pixels one of yours has. |
| `Screen.pixelDensity` | real, read-only | Pixels per millimeter. |
| `Screen.orientation` | choice, read-only | Upright or lying. One of `Qt.PrimaryOrientation`, `Qt.PortraitOrientation`, `Qt.LandscapeOrientation`, `Qt.InvertedPortraitOrientation`, `Qt.InvertedLandscapeOrientation`. |
| `Screen.name` | string, read-only | What it's called. |

*Also there:* `Screen.angleBetween()`, `Screen.logicalPixelDensity`, `Screen.manufacturer`, `Screen.model`, `Screen.primaryOrientation`, `Screen.serialNumber`, `Screen.virtualX`, `Screen.virtualY`.

## CameraPermission

Asks whether the camera may be used. The app needs it in its manifest, too.

`import QtCore` · [Qt's page](https://doc.qt.io/qt-6/qml-qtcore-camerapermission.html)

| Name | Kind | What it is |
|---|---|---|
| `status` | choice, read-only | What was answered. One of `Qt.Undetermined`, `Qt.Granted`, `Qt.Denied`. |
| `request()` | function | Asks. |

## MicrophonePermission

Asks for the microphone.

`import QtCore` · [Qt's page](https://doc.qt.io/qt-6/qml-qtcore-microphonepermission.html)

| Name | Kind | What it is |
|---|---|---|
| `status` | choice, read-only | What was answered. One of `Qt.Undetermined`, `Qt.Granted`, `Qt.Denied`. |
| `request()` | function | Asks. |

## LocationPermission

Asks for the place.

`import QtCore` · [Qt's page](https://doc.qt.io/qt-6/qml-qtcore-locationpermission.html)

| Name | Kind | What it is |
|---|---|---|
| `status` | choice, read-only | What was answered. One of `Qt.Undetermined`, `Qt.Granted`, `Qt.Denied`. |
| `accuracy` | choice | Whether roughly or exactly. One of `LocationPermission.Approximate`, `LocationPermission.Precise`. |
| `availability` | choice | Whether only while it's used, or always. One of `LocationPermission.WhenInUse`, `LocationPermission.Always`. |
| `request()` | function | Asks. |

## BluetoothPermission

Asks for Bluetooth.

`import QtCore` · [Qt's page](https://doc.qt.io/qt-6/qml-qtcore-bluetoothpermission.html)

| Name | Kind | What it is |
|---|---|---|
| `status` | choice, read-only | What was answered. One of `Qt.Undetermined`, `Qt.Granted`, `Qt.Denied`. |
| `communicationModes` | choice | For what. One of `BluetoothPermission.Access`, `BluetoothPermission.Advertise`, `BluetoothPermission.Default`. |
| `request()` | function | Asks. |

## ContactsPermission

Asks for the contacts.

`import QtCore` · [Qt's page](https://doc.qt.io/qt-6/qml-qtcore-contactspermission.html)

| Name | Kind | What it is |
|---|---|---|
| `status` | choice, read-only | What was answered. One of `Qt.Undetermined`, `Qt.Granted`, `Qt.Denied`. |
| `accessMode` | choice | To read, or to change them, too. One of `ContactsPermission.ReadOnly`, `ContactsPermission.ReadWrite`. |
| `request()` | function | Asks. |

## CalendarPermission

Asks for the calendar.

`import QtCore` · [Qt's page](https://doc.qt.io/qt-6/qml-qtcore-calendarpermission.html)

| Name | Kind | What it is |
|---|---|---|
| `status` | choice, read-only | What was answered. One of `Qt.Undetermined`, `Qt.Granted`, `Qt.Denied`. |
| `accessMode` | choice | To read, or to change it, too. One of `CalendarPermission.ReadOnly`, `CalendarPermission.ReadWrite`, `CalendarPermission.WriteOnly`. |
| `request()` | function | Asks. |

## WorkerScript

Runs JavaScript from a file beside the program, for long calculations.

`import QtQml.WorkerScript` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-workerscript-workerscript.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | url | The file, a `.js` or `.mjs`. |
| `ready` | bool, read-only | Whether it can be used. |
| `onMessage` | signal (messageObject) | An answer has come. `messageObject` has it. |
| `sendMessage()` | function | Gives it something to do. |

## XmlListModel

A model from XML, such as an RSS feed. In `QtQml.XmlListModel`.

`import QtQml.XmlListModel` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-xmllistmodel-xmllistmodel.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | url | The file or the address. |
| `query` | string | Where the entries are: `"/rss/channel/item"`. |
| `roles` | list of XmlListModelRole | The parts of an entry. |
| `count` | int, read-only | How many entries there are. |
| `status` | choice, read-only | How far it is. One of `XmlListModel.Null`, `XmlListModel.Ready`, `XmlListModel.Loading`, `XmlListModel.Error`. |
| `progress` | real, read-only | How much has been loaded. |
| `reload()` | function | Loads it again. |
| `errorString()` | function | What went wrong. |

## XmlListModelRole

A part of an entry in an `XmlListModel`.

`import QtQml.XmlListModel` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-xmllistmodel-xmllistmodelrole.html)

| Name | Kind | What it is |
|---|---|---|
| `name` | string | What it's called. |
| `elementName` | string | From which element. |
| `attributeName` | string | From which attribute of it. |

## LocalStorage

A database (SQLite) from JavaScript: `LocalStorage.openDatabaseSync(…)`. In `QtQuick.LocalStorage`.

`import QtQuick.LocalStorage`

*Also there:* `openDatabaseSync()`.

## LoggingCategory

A name for messages: `console.log(category, "…")`. They can be switched on and off by it.

`import QtQml` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-loggingcategory.html)

| Name | Kind | What it is |
|---|---|---|
| `name` | string | Its name. |
| `defaultLogLevel` | choice | From which kind on they show. One of `LoggingCategory.Debug`, `LoggingCategory.Info`, `LoggingCategory.Warning`, `LoggingCategory.Critical`, `LoggingCategory.Fatal`. |

## Accessible

What a screen reader says about an item. Qt's controls have it by themselves.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-accessible.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `Accessible.role` | choice | What it is: `Accessible.Button`. |
| `Accessible.name` | string | What it's called. |
| `Accessible.description` | string | More about it. |
| `Accessible.ignored` | bool | Whether it's left out. |
| `Accessible.checked` | bool | Whether it has its check mark. |
| `Accessible.onPressAction` | signal | Someone has pressed it by way of the reader. |
| `Accessible.announce(message, politeness)` | function | Says something. |

## LayoutMirroring

Turns anchors and rows round for languages from right to left.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-layoutmirroring.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `LayoutMirroring.enabled` | bool | Whether. |
| `LayoutMirroring.childrenInherit` | bool | Whether also all that's in it. |

## GraphicsInfo

How the screen is drawn.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-graphicsinfo.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `GraphicsInfo.api` | choice, read-only | With which system: Metal, Vulkan, OpenGL. One of `GraphicsInfo.Unknown`, `GraphicsInfo.Software`, `GraphicsInfo.OpenVG`, `GraphicsInfo.OpenGL`, `GraphicsInfo.Direct3D11`, `GraphicsInfo.Vulkan`, `GraphicsInfo.Metal`, `GraphicsInfo.Null`, `GraphicsInfo.Direct3D12`, `GraphicsInfo.OpenGLRhi`, `GraphicsInfo.Direct3D11Rhi`, `GraphicsInfo.VulkanRhi`, `GraphicsInfo.MetalRhi`, `GraphicsInfo.NullRhi`. |

## WindowContainer

Shows another window as an item.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-windowcontainer.html)

| Name | Kind | What it is |
|---|---|---|
| `window` | Window | Which one. |
