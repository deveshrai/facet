# Facet

**Planned. There is nothing to install yet.**

An editor for Qt Quick interfaces with a live preview. You change the QML, and the interface changes
as you watch, without a build. It is to run on Android, macOS, Windows and Linux.

A facet is a face cut into a stone and polished. Facet comes from
[Quarry](https://github.com/deveshrai/qt-android-fullport), the Qt IDE for Android, but it will be an app of
its own: you won't need Quarry to use it.

## What it will do

1. **Live preview.** Write QML on one side, see it on the other, at the size of a phone, a tablet or a
   window, in light or dark.
2. **Your real app, too.** Connect to an app that is running, on the same device or on another one, and
   edit its interface while it runs. Edit on the computer, watch it on the tablet.
3. **From the picture to the code.** Tap something in the preview to get to the lines that make it.
4. **Edit without typing.** Colors, sizes, margins and fonts in a panel, written into your QML as if you
   had typed them.
5. **Drag and drop**, once the rest is solid.

Your files stay plain QML. Facet adds nothing to them, so any other editor can open them.

[docs/PLAN.md](docs/PLAN.md) has the steps and the open questions, and the
[issues](https://github.com/deveshrai/facet/issues) follow them.

## License

[GPL-3.0](LICENSE) or later. What you make with Facet is yours, under any license.
