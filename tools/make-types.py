#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes src/editor/types.json, what completion knows about Qt's own types:
    tools/make-types.py ~/Qt/6.12.0/macos
Run it again for a new version of Qt. It reads the descriptions that come with Qt (.qmltypes and qmldir),
and the QML files of the controls."""
import json, os, re, sys

QML = sys.argv[1] + '/qml/'
# module: folder. The controls are described by their Basic style; the others have the same.
MODULES = {m: m.replace('.', '/') for m in (
    'QML', 'QtQml', 'QtQml.Models', 'QtQml.WorkerScript', 'QtQml.XmlListModel', 'QtCore', 'QtQuick', 'QtQuick.Templates',
    'QtQuick.Controls.Material', 'QtQuick.Controls.Universal', 'QtQuick.Controls.Fusion', 'QtQuick.Controls.Imagine',
    'QtQuick.Layouts', 'QtQuick.Shapes', 'QtQuick.Effects', 'QtQuick.Dialogs', 'QtQuick.Particles', 'QtQuick.LocalStorage',
    'QtQuick.VectorImage', 'QtMultimedia')}
MODULES['QtQuick.Controls'] = MODULES['QtQuick.Controls.Basic'] = 'QtQuick/Controls/Basic'
HIDDEN = {'QML', 'QtQuick.Templates'}  # not offered after "import"

token = re.compile(r'\s+|//[^\n]*|(?P<s>"(?:\\.|[^"\\])*")|(?P<w>-?[\w.]+)|(?P<p>[{}\[\]:,;])')

def parse(text):
    """The nested components of a .qmltypes file, as (name, {key: value}, [children])."""
    toks = [m.group(m.lastgroup) for m in token.finditer(text) if m.lastgroup]
    i = 0
    def value():
        nonlocal i
        t = toks[i]; i += 1
        if t == '[':
            r = []
            while toks[i] != ']':
                if toks[i] == ',': i += 1
                else: r.append(value())
            i += 1
            return r
        if t == '{':  # a map, as in older files' enums
            r = {}
            while toks[i] != '}':
                if toks[i] == ',': i += 1; continue
                k = value(); i += 1; r[k] = value()
            i += 1
            return r
        return json.loads(t) if t[0] == '"' else {'true': True, 'false': False}.get(t, t)
    def block(name):
        nonlocal i
        keys, kids = {}, []
        while toks[i] != '}':
            if toks[i] == ';': i += 1; continue
            n = toks[i]; i += 1
            if toks[i] == '{': i += 1; kids.append(block(n))
            else: i += 1; keys[n] = value()
        i += 1
        return name, keys, kids
    while toks[i] != 'Module': i += 1
    i += 2
    return block('Module')[2]

classes, modules, files = {}, {}, {}
BASIC = {'QString': 'string', 'double': 'real', 'float': 'real', 'qreal': 'real', 'QColor': 'color', 'QUrl': 'url', 'QFont': 'font',
         'qsizetype': 'int', 'qint64': 'int', 'qlonglong': 'int', 'uint': 'int', 'QQmlComponent': 'Component', 'QVariant': 'var', 'QJSValue': 'var',
         'QDateTime': 'date', 'QDate': 'date', 'QTime': 'date', 'QPointF': 'point', 'QPoint': 'point', 'QSizeF': 'size', 'QSize': 'size', 'QRectF': 'rect',
         'QRect': 'rect', 'QStringList': 'list<string>', 'QVector3D': 'vector3d', 'QMatrix4x4': 'matrix4x4', 'QQmlScriptString': 'script'}
basic = lambda t: BASIC.get(t, t)

def add(module, comp):
    _, k, kids = comp
    name = k['name']
    c = classes.setdefault(name, {})
    if 'prototype' in k: c['base'] = k['prototype']
    if 'extension' in k and k['extension'] not in ('Object', 'Number', 'String', 'Array', 'Boolean', 'Date', 'Function'): c['more'] = k['extension']
    if 'attachedType' in k: c['attached'] = k['attachedType']
    if 'defaultProperty' in k: c['default'] = k['defaultProperty']
    for n, p, inner in kids:
        if p.get('name', '').startswith('_'): continue
        if n == 'Property':
            t = basic(p.get('type', 'var'))
            c.setdefault('p', {})[p['name']] = ('list<%s>' % t if p.get('isList') and not t.startswith('list<') else t) + ('!' if p.get('isReadonly') and not p.get('isList') else '')
        elif n == 'Signal':
            c.setdefault('s', {})[p['name']] = [q[1].get('name', '') for q in inner]
        elif n == 'Method':
            args = [q[1].get('name', '') or basic(q[1].get('type', '')) for q in inner]
            old = c.setdefault('m', {}).get(p['name'])
            if old is None or len(args) > len(old): c['m'][p['name']] = args
        elif n == 'Enum':
            v = p['values']; c.setdefault('e', {})[p['name']] = list(v)
            if 'alias' in p: c.setdefault('a', {})[p['alias']] = p['name']
    m = modules[module]
    for e in k.get('exports', []):
        type_ = e.split(' ')[0].split('/')[-1]
        if type_[0].isupper() or module == 'QtQuick':
            m['t'][type_] = name
    if k.get('isSingleton'): c['one'] = 1
    if not k.get('isCreatable', True): c['no'] = 1

for m, folder in MODULES.items():
    modules[m] = {'t': {}}
    d = QML + folder + '/'
    qmldir = open(d + 'qmldir').read()
    # what comes along with it, without being written
    along = [x for x in re.findall(r'^import (\S+)', qmldir, re.M) if x in MODULES and x != m]
    if m == 'QtQuick.Controls': along = []
    if along: modules[m]['with'] = along
    for t in re.findall(r'^typeinfo (\S+)', qmldir, re.M):
        for c in parse(open(d + t).read()):
            if c[0] == 'Component': add(m, c)
    files[m] = {t: d + f for t, f in re.findall(r'^([A-Z]\w*) [\d.]+ (\w+\.qml)', qmldir, re.M)}
for f in ('builtins.qmltypes', 'jsroot.qmltypes'):
    for c in parse(open(QML + f).read()):
        if c[0] == 'Component': add('QML', c)

# The types written in QML: what they are at the root, and the properties they add.
def composite(module, name, path):
    text = re.sub(r'/\*.*?\*/|//[^\n]*', '', open(path).read(), flags=re.S)
    imports = {a or '': [] for _, a in re.findall(r'^import ([\w.]+)(?:[ \d.]*? as (\w+))?', text, re.M)}
    for i, a in re.findall(r'^import ([\w.]+)(?:[ \d.]*? as (\w+))?', text, re.M): imports.setdefault(a or '', []).append(i)
    root = re.search(r'^(?:(\w+)\.)?([A-Z]\w*)\s*\{', text, re.M)
    base = next((modules[i]['t'][root[2]] for i in imports.get(root[1] or '', []) if i in modules and root[2] in modules[i]['t']), None)
    if not base:
        print('?', module, name, root[0], file=sys.stderr); return
    c = {'base': base}
    for ro, t, p in re.findall(r'^    (?:default |required |final )*(readonly )?property ([\w.<>]+) (\w+)', text, re.M):
        if not p.startswith('_'): c.setdefault('p', {})[p] = t + ('!' if ro else '')
    key = f'{MODULES[module]}/{name}'
    classes[key] = c; modules[module]['t'][name] = key
for m, fs in files.items():
    for n, p in fs.items(): composite(m, n, p)

# Only what can be reached from a type with a name.
keep, todo = set(), [c for m in modules.values() for c in m['t'].values()] + ['Qt', 'QFont', 'string', 'QObject']
def enum_or_class(t): return re.sub(r'^list<(.*)>$', r'\1', t.rstrip('!')).split('::')[0]
back = {v: k for k, v in BASIC.items()}
while todo:
    n = todo.pop()
    if n in keep or n not in classes: continue
    keep.add(n); c = classes[n]
    todo += [c[k] for k in ('base', 'more', 'attached') if k in c] + [enum_or_class(t) for t in c.get('p', {}).values()]
out = {n: classes[n] for n in sorted(keep) if classes[n]}
# Value types go by the name QML has for them.
out['font'] = {'base': 'QQuickFontValueType'} if 'QQuickFontValueType' in classes else {}
for cpp, qml in (('QQuickFontValueType', 'font'), ('QQmlPointFValueType', 'point'), ('QQmlSizeFValueType', 'size'), ('QQmlRectFValueType', 'rect'), ('QQuickColorValueType', 'color')):
    if cpp in classes: out[qml] = out[cpp] = classes[cpp]
for m in HIDDEN: modules[m]['hidden'] = 1
json.dump({'modules': modules, 'classes': out}, open(os.path.dirname(os.path.abspath(__file__)) + '/../src/editor/types.json', 'w'), separators=(',', ':'), sort_keys=True)
print(len(out), 'classes,', sum(len(m['t']) for m in modules.values()), 'names')
