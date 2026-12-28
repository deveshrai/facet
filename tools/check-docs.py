#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks the QML in docs/, and writes the finished tutorials to samples/:
    cmake --build build --target documents && tools/check-docs.py build/documents [--pictures]
In the documents, a comment before a block says what is done with it:
    <!-- file: Main.qml -->                          the whole file
    <!-- change Main.qml: after "text" -->           goes below the line with that text
    <!-- change Main.qml: before "text" -->
    <!-- change Main.qml: replace "text" -->         goes in place of the line with that text
    <!-- change Main.qml: replace "a" to "b" -->     ... of the lines from one to the other
    <!-- change Main.qml: after block "text" -->     goes below the { } that begins in that line, or that it is in
    <!-- change Main.qml: replace block "text" -->
    <!-- final: Main.qml -->                         has to be what has come of it
    <!-- samples: Tasks -->                          what the files are called in samples/
    <!-- text: main.cpp -->                         a file of another kind, for the samples
    <!-- folder -->                                  begins with no files again
    <!-- picture: name.png 390x700 dark | code -->   docs/pictures/name.png, after running the code
Blocks without one are parts, and are tried inside an Item. After every step all files have to load."""
import difflib, json, os, pathlib, re, subprocess, sys, tempfile

root = pathlib.Path(__file__).resolve().parent.parent
program, pictures = sys.argv[1], '--pictures' in sys.argv
work = pathlib.Path(tempfile.mkdtemp(prefix='facet-docs-')).resolve()
jobs, wrong, count = [], [], 0

def imports(text):
    """Those that a part needs."""
    r = 'import QtQuick\nimport QtQuick.Controls\nimport QtQuick.Layouts\nimport QtQuick.Shapes\nimport QtQuick.Effects\n'
    return r + 'import QtQuick.Dialogs\nimport QtCore\nimport QtMultimedia\n'

def place(lines, text, where, start=0):
    at = [i for i in range(start, len(lines)) if text in lines[i]]
    if len(at) != 1 and not (start and at):
        wrong.append(f'{where}: "{text}" is there {len(at)} times')
        return None
    return at[0]

for doc in sorted(root.glob('docs/**/*.md')):
    where = str(doc.relative_to(root))
    files, sample, step, main = {}, None, 0, 'Main.qml'
    todo = None
    text = doc.read_text()
    for m in re.finditer(r'<!-- text: ([^\n]*) -->\n```\w+\n(.*?)^```$', text, re.S | re.M):
        if '<!-- samples: ' in text:
            out = root / 'samples' / re.search(r'<!-- samples: (.*?) -->', text)[1] / m[1]
            out.parent.mkdir(parents=True, exist_ok=True)
            if not out.exists() or out.read_text() != m[2]: out.write_text(m[2])
    for m in re.finditer(r'<!-- (.*?) -->|^( *)```qml\n(.*?)^ *```$', text, re.S | re.M):
        line = f'{where}:{text.count(chr(10), 0, m.start()) + 1}'
        if m[1]:
            c = m[1]
            if c.startswith('samples: '): sample = c[9:]
            elif c == 'folder': files = {}
            elif c.startswith('picture: ') and pictures:
                spec, _, code = c[9:].partition(' | ')
                name, *rest = spec.split()
                size = next((x.split('x') for x in rest if re.fullmatch(r'\d+x\d+', x)), ('390', '844'))
                file = next((x for x in rest if x.endswith('.qml')), 'Main.qml')
                (root / 'docs/pictures').mkdir(exist_ok=True)
                jobs.append({'name': line, 'file': str(folder / file), 'width': int(size[0]), 'height': int(size[1]),
                             'dark': 'dark' in rest, 'do': code, 'picture': str(root / 'docs/pictures' / name)})
            elif re.match(r'(file|change|final)\b', c): todo = c
            continue
        code, how = '\n'.join(l[len(m[2]):] for l in m[3].split('\n')), todo
        todo = None
        count += 1
        step += 1
        if not (how or '').startswith('final'):
            folder = work / where.replace('/', '-') / f'{step:03}'
            folder.mkdir(parents=True)
        if not how:
            first = next((l for l in code.split('\n') if l and not l.startswith('//')), '')
            whole = first.startswith(('import ', 'pragma '))
            if not whole:
                code = imports(code) + 'Item {\n    id: page\n    width: 390; height: 844\n' + code + '\n}\n'
            (folder / 'Part.qml').write_text(code)
            jobs.append({'name': line, 'file': str(folder / 'Part.qml')})
            continue
        kind, name, rest = re.fullmatch(r'(file|change|final):? ([\w./]+?)(?:: (.*))?', how).groups()
        if kind == 'final':
            if files.get(name) != code: 
                wrong.append(f'{line}: isn\'t what has come of {name}\n' + '\n'.join(difflib.unified_diff(
                    files.get(name, '').split('\n'), code.split('\n'), 'steps', 'final', lineterm='', n=1)))
            continue
        if kind == 'file':
            files[name] = code
        else:
            lines = files[name].split('\n')
            q = r'"((?:\\.|[^"\\])*)"'
            what, a, b = (x and x.replace('\\"', '"') for x in re.fullmatch(rf'(after|before|replace)(?: block)? {q}(?: to {q})?', rest).groups())
            i = place(lines, a, line)
            if i is None: continue
            new = code.removesuffix('\n').split('\n')
            if ' block "' in rest:
                deep = lambda l: len(l) - len(l.lstrip())
                if not lines[i].endswith('{'):
                    i = max(k for k in range(i) if lines[k].endswith('{') and deep(lines[k]) < deep(lines[i]))
                j = min(k for k in range(i + 1, len(lines)) if lines[k].strip() and deep(lines[k]) == deep(lines[i]))
                lines[(i if what == 'replace' else j + 1):j + 1] = new
                files[name] = '\n'.join(lines)
                what = ''
            if what == 'after': lines[i + 1:i + 1] = new
            elif what == 'before': lines[i:i] = new
            elif what:
                j = place(lines, b, line, i) if b else i
                if j is None: continue
                lines[i:j + 1] = new
            files[name] = '\n'.join(lines)
        singles = [n[:-4] for n, t in files.items() if t.startswith('pragma Singleton')]
        for n, t in files.items():
            (folder / n).parent.mkdir(parents=True, exist_ok=True)
            (folder / n).write_text(t)
        if singles:
            (folder / 'qmldir').write_text(''.join(f'singleton {s} {s}.qml\n' for s in singles))
        for n in files:
            if n.endswith('.qml') and n[:-4] not in singles and ('/' not in n or n.startswith('qml/')):
                jobs.append({'name': f'{line} ({n})', 'file': str(folder / n), 'part': n != 'Main.qml'})
        if sample:
            out = root / 'samples' / sample
            for n, t in files.items():
                (out / n).parent.mkdir(parents=True, exist_ok=True)
                if not (out / n).exists() or (out / n).read_text() != t: (out / n).write_text(t)

# On GitHub a | in code divides a table's row, too
for doc in list(root.glob('docs/**/*.md')) + [root / 'README.md']:
    cells = None
    for n, l in enumerate(doc.read_text().split('\n'), 1):
        if not l.startswith('|'): cells = None; continue
        k = len(re.findall(r'(?<!\\)\|', l))
        if cells and k != cells: wrong.append(f'{doc.relative_to(root)}:{n}: another number of cells')
        cells = cells or k

# A required property isn't given to a component that is tried by itself
(work / 'jobs.json').write_text(json.dumps([j for j in jobs if not (j.get('part') and re.search(r'required property', pathlib.Path(j['file']).read_text()))]))
r = subprocess.run([program, str(work / 'jobs.json')]).returncode
# Links to other places in the documents
def anchor(h): return re.sub(r'[^\w\- ]', '', re.sub(r'[`*]|\[([^]]*)\]\([^)]*\)', r'\1', h).lower()).replace(' ', '-')
heads = {}
for doc in list(root.glob('docs/**/*.md')) + [root / 'README.md']:
    plain = re.sub(r'^ *```.*?^ *```$', '', doc.read_text(), flags=re.S | re.M)
    seen, all_ = {}, set()
    for h in re.findall(r'^#+ (.*)$', plain, re.M):
        a = anchor(h); n = seen.get(a, 0); seen[a] = n + 1
        all_.add(a if not n else f'{a}-{n}')
    heads[doc.resolve()] = all_ | set(re.findall(r'<a (?:id|name)="([^"]+)"', plain))
for doc in heads:
    for link in re.findall(r'(?:\]\(|src=")([^)\s"]+)', re.sub(r'^ *```.*?^ *```$', '', doc.read_text(), flags=re.S | re.M)):
        if re.match(r'\w+:', link): continue
        path, _, a = link.partition('#')
        to = (doc.parent / path).resolve() if path else doc
        if not to.exists(): wrong.append(f'{doc.relative_to(root)}: there is no {link}')
        elif a and to in heads and a not in heads[to]: wrong.append(f'{doc.relative_to(root)}: nothing is called {link}')

print('\n'.join(wrong) or f'{count} blocks of QML and all links are right' if not r else '\n'.join(wrong), file=sys.stderr)
print(work, file=sys.stderr)
sys.exit(bool(r or wrong))
