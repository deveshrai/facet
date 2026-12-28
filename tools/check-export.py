#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exports pages as Qt projects, builds them, starts them, and reads what they say.
    cmake --build build --target exports
    tools/check-export.py build/exports <Qt>/macos <folder to work in> [name ...]"""
import os, pathlib, shutil, subprocess, sys, time

root = pathlib.Path(__file__).resolve().parent.parent
program, qt, work = [pathlib.Path(a).resolve() for a in sys.argv[1:4]]
only = sys.argv[4:]
work.mkdir(parents=True, exist_ok=True)
png = bytes.fromhex('89504e470d0a1a0a0000000d4948445200000001000000010802000000907753de0000000c49444154789c63f8cfc0000003010100c9fe92ef0000000049454e44ae426082')

cases = []
for d in sorted((root / 'samples').iterdir()):
    if d.is_dir() and not (d / 'CMakeLists.txt').exists():
        pages = sorted(p.name for p in d.glob('*.qml'))
        cases.append((d, 'Main.qml' if 'Main.qml' in pages else pages[0], d.name.split(' ', 1)[1], []))
for p in sorted((root / 'pages').glob('*.qml')):
    d = work / 'pages' / p.stem
    d.mkdir(parents=True, exist_ok=True)
    shutil.copy(p, d / p.name)
    cases.append((d, p.name, f'Page {p.stem}', []))

# All that might go wrong at once
odd = work / 'odd (1) $x;y' / 'app'
def put(name, text):
    f = odd / name
    f.parent.mkdir(parents=True, exist_ok=True)
    f.write_bytes(text if isinstance(text, bytes) else text.encode())
put('start page.qml', '''import QtQuick
import QtQuick.Controls.Material
import QtCore
import "parts"
import "more parts" as More
import "sums.js" as Sums
import "tools.mjs" as Tools
Rectangle {
    id: page
    width: 300; height: 500
    color: "#204060"
    Settings { property alias n: page.n }
    property int n: 1
    Column {
        Knob {}
        More.Knob { size: Look.size }
        Text { text: Sums.add(1, 2) + Tools.twice(4) + " " + Look.size; color: "white" }
        Image { objectName: "a"; source: "pictures/a & b (1).png"; onStatusChanged: if (status === Image.Error) console.warn("no picture") }
        Image { property string name: "x"; source: `icons/${name}.png`; onStatusChanged: if (status === Image.Error) console.warn("no icon") }
        Loader { source: "later/lower.qml"; onLoaded: if (!item) console.warn("not loaded") }
        Button { text: "Übung" }
    }
    Component.onCompleted: if (Look.size !== 24 || Sums.add(1, 2) !== 3 || Tools.twice(4) !== 8 || More.Paint.ink != "#102030") console.warn("wrong values")
}
''')
put('Look.qml', 'pragma Singleton\nimport QtQuick\nQtObject { readonly property int size: 24 }\n')
put('parts/Knob.qml', 'import QtQuick\nRectangle { width: 20; height: 20; Image { source: "knob.png"; onStatusChanged: if (status === Image.Error) console.warn("no knob") } }\n')
put('more parts/Knob.qml', 'import QtQuick\nRectangle { property int size: 1; width: size; height: size; Component.onCompleted: if (size !== 24) console.warn("the wrong Knob") }\n')
put('later/lower.qml', 'import QtQuick\nText { text: "later" }\n')
put('more parts/Paint.qml', 'pragma Singleton\nimport QtQuick\nQtObject { readonly property color ink: "#102030" }\n')
put('sums.js', '.pragma library\nfunction add(a, b) { return a + b }\n')
put('tools.mjs', 'export function twice(a) { return 2 * a }\n')
for n in ('pictures/a & b (1).png', 'pictures/$weird;name.png', 'icons/x.png', 'parts/knob.png'):
    put(n, png)
cases.append((odd, 'start page.qml', "Bob's café & $co, 2: <\\new>", []))
cases.append((odd, 'start page.qml', 'Only what it uses', ['some']))

env = dict(os.environ, QT_QPA_PLATFORM='offscreen')
bad = 0
for number, (folder, page, name, more) in enumerate(cases):
    if only and name not in only:
        continue
    where, build = work / 'made' / str(number), work / 'build' / str(number)
    for d in (where, build):
        if d.exists(): shutil.rmtree(d)
    where.mkdir(parents=True)
    def fail(what, text=''):
        global bad
        bad += 1
        print(f'WRONG {name}: {what}\n' + '\n'.join('    ' + l for l in text.strip().split('\n')[-25:]), flush=True)
    r = subprocess.run([program, where, folder, page, name] + more, capture_output=True, text=True, env=env)
    if r.returncode:
        fail('not exported', r.stdout + r.stderr); continue
    made = next(where.iterdir())
    r = subprocess.run(['cmake', '-G', 'Ninja', '-S', made, '-B', build, f'-DCMAKE_PREFIX_PATH={qt}'], capture_output=True, text=True)
    if r.returncode or 'Warning' in r.stderr:
        fail('CMake', r.stderr)
        if r.returncode: continue
    r = subprocess.run(['cmake', '--build', build, '-j3'], capture_output=True, text=True)
    if r.returncode:
        fail('it doesn\'t build', r.stdout + r.stderr); continue
    if 'arning' in r.stdout + r.stderr:
        fail('it builds with warnings', '\n'.join(l for l in (r.stdout + r.stderr).split('\n') if 'arning' in l))
    apps = list(build.glob('app*.app/Contents/MacOS/app*')) or [p for p in build.glob('app*') if p.is_file() and os.access(p, os.X_OK)]
    for plist in build.glob('app*.app/Contents/Info.plist'):
        r = subprocess.run(['plutil', '-extract', 'CFBundleName', 'raw', plist], capture_output=True, text=True)
        if r.stdout.strip() != name: fail('its Info.plist', r.stdout + r.stderr)
    p = subprocess.Popen([apps[0]], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env)
    time.sleep(3)
    ended = p.poll()
    p.terminate()
    said = '\n'.join(l for l in p.communicate()[0].split('\n') if l.strip() and 'qt.qpa.fonts' not in l and 'propagateSizeHints' not in l and 'raise()' not in l)
    if ended is not None:
        fail(f'it ended by itself with {ended}', said)
    elif said:
        fail('it runs, but says', said)
    else:
        print('right', name, flush=True)
print(f'{bad} wrong')
sys.exit(bool(bad))
