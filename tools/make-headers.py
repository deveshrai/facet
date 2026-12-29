#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Which of Qt's modules a class is in, for the C++ in a folder: src/editor/headers.txt
    tools/make-headers.py <Qt for macOS> <Qt's sources>"""
import pathlib, re, sys
qt, source = map(pathlib.Path, sys.argv[1:3])
out = pathlib.Path(__file__).resolve().parent.parent / 'src/editor/headers.txt'
skip = re.compile(r'Private|Test(?!$)|QDoc|Impl|Tooling|Designer|Tools|Help|Ui|Qmltc|QmlDom|QmlLint|QmlCompiler|QmlFormat|QmlLS|FbSupport|DeviceDiscovery|Assets|Internal|Mock|XcbQpa|EglFS|Kms|Wayland|ActiveQt|AxServer|Example')
found = {}
for f in sorted((qt / 'lib').glob('Qt*.framework')):
    name = f.name[2:-10]
    if not skip.search(name):
        found[name] = {h.name for h in (f / 'Headers').iterdir() if re.fullmatch(r'Q[A-Z0-9]\w*|Qt[A-Z]\w*', h.name) and h.is_file()}
for c in source.glob('qt*/src/**/CMakeLists.txt'):
    if m := re.search(r'^\s*qt_internal_add_(?:qml_)?module\((\w+)', c.read_text(errors='ignore'), re.M):
        name = m[1]
        if name in found or skip.search(name):
            continue
        classes = set()
        for h in c.parent.rglob('q*.h'):
            if not h.name.endswith('_p.h'):
                classes |= set(re.findall(r'^\s*(?:class|struct|namespace)\s+(?:Q_\w+_EXPORT\s+)?(Q[A-Z]\w*)\b(?!\s*;)', h.read_text(errors='ignore'), re.M))
        if classes:
            found[name] = classes
# The part that Qt's own includes name: QtCore/QObject. The first that has a class wins.
order = ['Core', 'Gui', 'Qml', 'Quick', 'Network', 'Sql', 'Widgets', 'Multimedia']
seen = set()
with open(out, 'w') as o:
    for name in sorted(found, key=lambda n: (order.index(n) if n in order else 99, n)):
        mine = sorted(c for c in found[name] - seen if not re.search('Depends$|Version$', c))
        seen |= found[name]
        # Every app has the first three
        if mine and name not in order[:3] and mine != ['Qt' + name] and name[0].isupper() and not re.match('3D|Ax|Linguist|Rep|QmlI|QmlD', name):
            o.write(name + ': ' + ' '.join(mine) + '\n')
print(out.stat().st_size, 'bytes')
