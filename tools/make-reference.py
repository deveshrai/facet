#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes the API reference of QML types: docs/reference/*.md from about.txt there, src/editor/types.json (what
Facet knows about Qt's types, see make-types.py) and toolbox.txt (the examples).
    tools/make-reference.py            says what in about.txt isn't in Qt
    tools/make-reference.py --links    also asks doc.qt.io which pages there are"""
import collections, json, pathlib, re, sys, urllib.request

root = pathlib.Path(__file__).resolve().parent.parent
out = root / 'docs/reference'
data = json.loads((root / 'src/editor/types.json').read_text())
C, M = data['classes'], data['modules']
wrong = []

# ---- what is written about them
pages, about = [], collections.OrderedDict()
for n, line in enumerate((out / 'about.txt').read_text().split('\n'), 1):
    if line.startswith('== '):
        pages.append([x.strip() for x in line[3:].split(' | ')] + [[]])
    elif line.startswith('-- '):
        name, _, text = line[3:].partition(' | ')
        entry = {'text': text, 'members': collections.OrderedDict(), 'page': pages[-1][0], 'example': None}
        about[name] = entry
        pages[-1][3].append(name)
    elif line.startswith('<< '): entry['like'] = line[3:].strip()
    elif line.startswith('>> '):
        entry['example'] = line[3:].strip()
    elif line and not line.startswith('#'):
        name, _, text = line.partition('  ')
        entry['members'][name.strip()] = text.strip()

# ---- the examples
tools, tool = {}, None
for line in (root / 'toolbox.txt').read_text().split('\n'):
    if line.startswith('-- '):
        tool = line[3:].split(' | ')
        tools[tool[0].strip()] = [[m.strip() for m in tool[1].split(',') if m.strip()], '']
        tool = tools[tool[0].strip()]
    elif line.startswith('== '): tool = None
    elif tool: tool[1] += line + '\n'

# ---- where they are from
ORDER = ['QtQuick', 'QtQuick.Controls', 'QtQuick.Layouts', 'QtQuick.Shapes', 'QtQuick.Effects', 'QtQuick.Dialogs', 'QtCore', 'QML', 'QtQml',
         'QtQml.Models', 'QtQml.WorkerScript', 'QtQml.XmlListModel', 'QtMultimedia', 'QtQuick.Particles', 'QtQuick.LocalStorage', 'QtQuick.VectorImage']
def find(name):
    for m in ORDER:
        if name in M[m]['t']: return m, M[m]['t'][name]
    wrong.append(f'no type {name}'); return None, None
module, cls, named = {}, {}, {}
for name in about:
    module[name], c = find(name)
    while c and '/' in c and C[c].get('base', '').startswith('QQuick') and c.startswith('QtQuick/'): c = C[c]['base']
    cls[name] = c
    if name != 'Positioner': named.setdefault(c, name) # only what it attaches is of interest
qml = {}
for m in ORDER:
    for n, c in M[m]['t'].items():
        while c.startswith('QtQuick/') and C[c].get('base', '').startswith('QQuick'): c = C[c]['base']
        qml.setdefault(c, n)

def chain(c, stop=True):
    """The class and those below it, up to the next one with a name of its own."""
    first = True
    while c in C or c == 'QObject':
        if c == 'QObject': return
        if stop and not first and c in named: return
        yield c
        if 'more' in C[c] and C[c]['more'] in C: yield C[c]['more']
        first = False
        c = C[c].get('base')

def inherits(name):
    c = C.get(cls[name], {}).get('base')
    while c in C:
        if c in named: return named[c]
        c = C[c].get('base')

def link(name, here):
    page = about[name]['page']
    return f'[`{name}`]({"" if page == here else page + ".md"}#{name.lower()})'

NAMES = {'QObject': 'object', 'QVariantMap': 'object', 'QVariantList': 'list', 'QQuickAnchorLine': 'anchor line', 'QKeySequence': 'key', 'script': 'script',
         'QLocale': 'Locale', 'QQuickItem': 'Item', 'QModelIndex': 'index', 'QAbstractItemModel': 'model', 'QRegularExpression': 'regular expression',
         'QItemSelectionModel': 'ItemSelectionModel', 'QQuickPath': 'Path', 'uint': 'int', 'QEasingCurve': 'easing'}
def values(t, name, owner):
    """The names of an enum's values, if the type is one."""
    t = t.rstrip('!')
    scope, _, e = t.rpartition('::')
    places = [scope] if scope else [x for x in chain(owner, False)] + [owner]
    for p in places:
        for x in ([p] + (list(chain(p, False)) if p in C else [])):
            enums = C.get(x, {}).get('e', {})
            k = e if e in enums else C.get(x, {}).get('a', {}).get(e)
            if k in enums:
                prefix = 'Qt' if x == 'Qt' else name if not scope or cls.get(name) == x or x in list(chain(cls.get(name) or '', False)) else named.get(x) or qml.get(x) or name
                return [f'{prefix}.{v}' for v in enums[k] if not re.match(r'(Mask|.*_.*)$', v)]
def shown(t, name, owner):
    plain = t.rstrip('!')
    if plain.startswith('list<'): return 'list of ' + shown(plain[5:-1], name, owner)
    if values(t, name, owner): return 'one of'
    if plain in named and named[plain]: return named[plain]
    if plain in NAMES: return NAMES[plain]
    if plain in qml: return qml[plain]
    return re.sub(r'^(QQuick|QQml|Q)(?=[A-Z])', '', plain.split('::')[-1])

HIDE = re.compile(r'(q_|set[A-Z]|on[A-Z]|_).*|.*(Changed\d?|Finished|Destroyed|Updated|Triggered|Completed|ToString|Pooled|Reused|Removed|Update|Update[ds]?|Loaded|Exposed)$|'
    r'(createdItem|initItem|destroyingItem|animStopped|dumpItemTree|ensurePolished|invalidate\w*|triggerPreprocess|resourceRequest.*|loadResource|createCursor|moveCursorDelegate|'
    r'inputMethodQuery|updateCursor\w*|updateSize|updateWholeDocument|update|isRightToLeft|createEngine|retransformBack|prePositioning|refill|ticked|processPath|doUpdate|'
    r'requestFinished|requestProgress|sceneGraph\w*|schedulePolish|delayedCreate|checkAnimationCallbacks|markDirty|classBegin|componentComplete|timelineCompleted|'
    r'velocityTimelineCompleted|movementEnding|movementStarting|cleanupSceneGraph|handle\w+|maybeUpdate|physicalDpiChanged|releaseResources|runJobsAfterSwap|requestUpdate|'
    r'accessible\w+|paletteCreated|before\w+|after\w+|frameSwapped|proxy\w+|target\w+Changed|incubator\w*|setData|loadUrl|loadFromModule|modelReset|rows\w+|columns(About|Ins|Mov|Rem)\w+|'
    r'modelAbout\w+|updated|changed|updateOffsets|calcSystemOffset|\w+MaskLoading|mainThread\w+|spriteAdvance|loadPainter|particleStateChange|recalc\w+|delayRedirect|advancePosition|updateInfo|updateScreens|updateFontInfo|updateSelection|dataCleared|queryError|canFetchMore|columnCount|data|fetchMore|flags|has(Children|Index)|headerData|index|insert(Column|Row)s?|match|move(Column|Row)s?|parent|remove(Column|Row)s?|revert|rowCount|sibling|sort|submit|systemInitialized|emitParticles|emitFollowParticles|effective\w+|agent|resetInternalData|createWithInitialProperties|q\w+Changed|cacheChanged|effectiveTarget|updatePos|reload|parentModelIndex|stripHtml)$')

def members(name, key):
    """{name: (kind, what it's of)} for the class or, with key 'attached', what it attaches."""
    r = collections.OrderedDict()
    c = cls[name]
    if key == 'attached':
        c = next((C[x]['attached'] for x in chain(c, False) if 'attached' in C[x]), None) if c else None
        if not c: return r, None
        classes = list(chain(c, False))
        if c == cls[name]: classes = [c]
    else:
        classes = list(chain(c)) if c else []
        comp = M[module[name]]['t'][name] if module[name] else ''
        if '/' in comp: classes.insert(0, comp)
    for x in classes:
        for kind, k in (('p', 'p'), ('s', 's'), ('m', 'm')):
            for n, v in C.get(x, {}).get(k, {}).items():
                r.setdefault((n, kind), (v, x))
    return r, c

def table(name, rows, attached=''):
    lines = []
    for (n, kind), (v, owner), text in rows:
        text = text.replace('|', '\\|') # GitHub divides there, in code too
        if kind == 'p':
            t, ro = shown(v, name, owner), v.endswith('!')
            vs = values(v, name, owner)
            if vs:
                more = [f'`{x}`' for x in vs if f'`{x}`' not in text]
                if len(vs) <= 14 and more: text += ' ' + ('One of ' if len(more) == len(vs) else 'Also ') + ', '.join(more) + '.'
                t = 'choice'
            fixed = ro and t != 'choice' and not re.match(r'Q(?!QuickItem|QuickAnchorLine)', v) # a group such as anchors can't be set, but what is in it
            lines.append(f'| `{attached}{n}` | {t}{", read-only" if fixed or (ro and t == "choice") else ""} | {text} |')
        elif kind == 's':
            h = 'on' + n[0].upper() + n[1:]
            lines.append(f'| `{attached}{h}` | signal{" (" + ", ".join(a for a in v if a) + ")" if any(v) else ""} | {text} |')
        else:
            lines.append(f'| `{attached}{n}({", ".join(a for a in v)})` | function | {text} |')
    return lines

def pick(name, wanted, have, where):
    rows, used = [], set()
    for n, text in wanted.items():
        kinds = 'sm' if n.endswith('()') else 'psm'
        n = n.rstrip('()')
        for k in kinds:
            if (n, k) in have:
                rows.append(((n, k), have[(n, k)], text)); used.add((n, k)); break
        else: wrong.append(f'{name} has no {where}{n}')
    order = {'p': 0, 's': 1, 'm': 2}
    return sorted(rows, key=lambda r: order[r[0][1]]), used

links_file = root / 'tools/qt-pages.json'
links = json.loads(links_file.read_text()) if links_file.exists() else {}
def qt_page(name):
    m = module[name]
    m = {'QML': 'QtQml'}.get(m, m).lower().replace('.', '-')
    return f'qml-{m}-{name.lower()}'
if '--links' in sys.argv:
    for name in about:
        for page in (qt_page(name), f'qml-qtqml-{name.lower()}', f'qml-qtqml-models-{name.lower()}'):
            try:
                urllib.request.urlopen(urllib.request.Request(f'https://doc.qt.io/qt-6/{page}.html', method='HEAD', headers={'User-Agent': 'Mozilla/5.0'}), timeout=20)
                links[name] = page; break
            except urllib.error.HTTPError: pass
    links_file.write_text(json.dumps(links, indent=0, sort_keys=True) + '\n')

rest = []
index = []
for file, title, intro, names in pages:
    text = [f'<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->', f'# {title}', '', intro, '',
            f'[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)', '',
            ' · '.join(f'[{n}](#{n.lower()})' for n in names), '']
    index.append(f'| [{title}]({file}.md) | ' + ', '.join(f'[{n}]({file}.md#{n.lower()})' for n in names) + ' |')
    for name in names:
        e = about[name]
        text += [f'## {name}', '', e['text'], '']
        m = module[name]
        facts = [] if m in ('QML', None) else [f'`import {m}`']
        up = inherits(name)
        if up and up != 'QtObject': facts.append(f'has all that {link(up, file)} has')
        if name in links: facts.append(f'[Qt\'s page](https://doc.qt.io/qt-6/{links[name]}.html)')
        if facts: text += [' · '.join(facts), '']
        have, _ = members(name, 'own')
        own = {k: v for k, v in e['members'].items() if k[0] != '@'}
        rows, used = pick(name, own, have, '')
        like, seen = e.get('like'), set()
        while like and like not in seen:
            seen.add(like)
            also = {k: v for k, v in about[like]['members'].items() if k[0] != '@' and k not in own and any((k.rstrip('()'), x) in have for x in 'psm')}
            r2, u2 = pick(name, also, have, '')
            rows, used, own = rows + r2, used | u2, own | also
            like = about[like].get('like')
        rows.sort(key=lambda r: {'p': 0, 's': 1, 'm': 2}[r[0][1]])
        lines = table(name, rows)
        ahave, acls = members(name, 'attached')
        arows, aused = pick(name, {k[1:]: v for k, v in e['members'].items() if k[0] == '@'}, ahave, 'attached ')
        alines = table(name, arows, name + '.')
        if lines: text += ['| Name | Kind | What it is |', '|---|---|---|'] + lines + ['']
        if alines: text += [('**For other objects:** what is written in them, or asked there.' if lines else 'Written in other objects, or asked there:'), '', '| Name | Kind | What it is |', '|---|---|---|'] + alines + ['']
        others = []
        if arows and not rows and (acls == cls[name] or name == 'Positioner' or name in ('Keys', 'Accessible')): have = {}
        for (n, k), (v, x) in have.items():
            if (n, k) in used or any(n == u[0] for u in used) or HIDE.fullmatch(n) or n.startswith('implicit') and name != 'Item': continue
            others.append({'p': n, 's': 'on' + n[0].upper() + n[1:], 'm': n + '()'}[k])
        if acls and acls != cls[name] and arows:
            others += [f'{name}.' + {'p': n, 's': 'on' + n[0].upper() + n[1:], 'm': n + '()'}[k] for (n, k) in ahave
                       if (n, k) not in aused and not any(n == u[0] for u in aused) and not HIDE.fullmatch(n)]
        if others:
            text += ['*Also there:* ' + ', '.join(f'`{o}`' for o in others) + '.', '']
            rest.append(f'{name}: ' + ' '.join(others))
        ex = e['example'] or (name if name in tools else None)
        if ex:
            if ex not in tools: wrong.append(f'{name}: no example {ex}')
            else: text += ['```qml', tools[ex][1].strip(), '```', '']
    (out / f'{file}.md').write_text('\n'.join(text).rstrip() + '\n')

readme = out / 'README.md'
if readme.exists():
    t = readme.read_text()
    a, b = '<!-- index -->\n', '<!-- end of index -->'
    readme.write_text(t[:t.index(a) + len(a)] + '| Page | Types |\n|---|---|\n' + '\n'.join(index) + '\n' + t[t.index(b):])
manual = root / 'docs/MANUAL.md'
helps = {n: f"{about[n]['page']}.md#{n.lower()}" for n in about}
if manual.exists():
    t, lines, alias = manual.read_text(), [], {'Circle': 'Rectangle', 'Highlighted button': 'Button', 'Flat button': 'Button', 'Radio buttons': 'RadioButton', 'Password': 'TextField',
        'Number field': 'IntValidator', 'Calendar': 'MonthGrid', 'ListView with data': 'ListView', 'List with sections': 'ListView', 'Swipe to delete': 'SwipeDelegate', 'TabBar with pages': 'TabBar',
        'SwipeView with dots': 'SwipeView', 'Paragraph': 'Label', 'Rich text with a link': 'Text', 'Shadow': 'RectangularShadow', 'Ring': 'PathAngleArc', 'Endless animation': 'RotationAnimation',
        'States': 'State', 'Toast': None, 'Load from the web': 'javascript.md#the-web', 'Property': 'javascript.md#properties-signals-and-functions-of-your-own',
        'Function': 'javascript.md#properties-signals-and-functions-of-your-own', 'Signal': 'javascript.md#properties-signals-and-functions-of-your-own'}
    for line in (root / 'toolbox.txt').read_text().split('\n'):
        if line.startswith('== '): lines += ['', f'**{line[3:]}**', '', '| | |', '|---|---|']
        elif line.startswith('-- '):
            n, _, a = [x.strip() for x in line[3:].split(' | ')] if line.count(' | ') == 2 else [x.strip() for x in line[3:].split('|')]
            to = alias.get(n, n)
            to = to if to is None or '#' in to else f"{about[to]['page']}.md#{to.lower()}" if to in about else None
            if to: helps[n] = to
            lines.append(f'| {f"[{n}](reference/{to})" if to else n} | {a} |')
    a, b = '<!-- components -->\n', '<!-- end of components -->'
    manual.write_text(t[:t.index(a) + len(a)] + '\n'.join(lines[1:]) + '\n\n' + t[t.index(b):])
# Where Facet's menus find help
(root / 'src/editor/help.txt').write_text(''.join(f'{n}|{helps[n]}\n' for n in sorted(helps)))
if '--rest' in sys.argv: print('\n'.join(rest))
missing = sorted({n for m in ORDER for n in M[m]['t'] if n[0].isupper()} - set(about))
print('\n'.join(wrong)); print(len(about), 'types; not in about.txt:', ' '.join(missing))
sys.exit(bool(wrong))
