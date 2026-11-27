#!/usr/bin/env python3
"""bridge_allowlist.py -- the code outside the production path that may keep address knowledge (tools/native/bridge_allowlist.tsv).

The table lists, per file, the functions (or macros, or `*` for the whole file) that only the tests, the G-ram adapter of the runner
(tools/playable/run.c --native-image, kernel_image.c), the diffcheck harness or the export path call: the serializer between the RDRAM image and
the native state and its helpers. Each row gives the evidence that the function is not reached during play. end_state_audit.py counts an
audit hit inside such a function in the class `allowlisted` instead of the file's own class.

  scope_of(path) -> list: for every line of the file (0-based) the name of the function, macro or declaration it belongs to ('' at file scope)
  load(root)     -> {file: {scope: reason}}
"""
import os, re

DECL = re.compile(r'^(?:static\s+|extern\s+|inline\s+|const\s+|unsigned\s+|signed\s+|struct\s+)*[A-Za-z_]\w*[\s\*]+\**\s*([A-Za-z_]\w*)\s*\(')
DATA = re.compile(r'^(?:static\s+|extern\s+|const\s+|struct\s+)*[A-Za-z_]\w*[\s\*]+(?:const\s+)?\**\s*([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*=')   # a file-scope object with an initializer (a registry entry, a table)
DEFINE = re.compile(r'^\s*#\s*define\s+([A-Za-z_]\w*)')


def _strip(line, state):
    """the line without comments and string literals; state carries an open block comment"""
    out = []
    i = 0
    n = len(line)
    while i < n:
        if state['c']:
            j = line.find('*/', i)
            if j < 0:
                return ''.join(out), state
            state['c'] = False
            i = j + 2
            continue
        ch = line[i]
        if line.startswith('/*', i):
            state['c'] = True
            i += 2
            continue
        if line.startswith('//', i):
            break
        if ch in '"\'':
            q = ch
            i += 1
            while i < n and line[i] != q:
                i += 2 if line[i] == '\\' else 1
            i += 1
            out.append(q + q)
            continue
        out.append(ch)
        i += 1
    return ''.join(out), state


def scope_of(path):
    lines = open(path, errors='replace').read().split('\n')
    scopes = []
    depth = 0
    cur = ''
    pending = ''
    macro = ''
    st = {'c': False}
    for line in lines:
        code, st = _strip(line, st)
        if macro:
            scopes.append(macro)
            if not line.rstrip().endswith('\\'):
                macro = ''
            continue
        m = DEFINE.match(code)
        if m and depth == 0:
            scopes.append(m.group(1))
            if line.rstrip().endswith('\\'):
                macro = m.group(1)
            continue
        if depth == 0:
            d = DECL.match(code) or DATA.match(code)
            if d:
                pending = d.group(1)
            name = pending if pending else ''
            scopes.append(name)
            opens = code.count('{')
            closes = code.count('}')
            depth += opens - closes
            if depth > 0:
                cur = pending
            if ';' in code and depth == 0:
                pending = ''
            if depth == 0 and opens and closes:   # a one-line function
                pending = ''
            continue
        scopes.append(cur)
        depth += code.count('{') - code.count('}')
        if depth <= 0:
            depth = 0
            cur = ''
            pending = ''
    return scopes


def load(root):
    p = os.path.join(root, 'tools', 'native', 'bridge_allowlist.tsv')
    out = {}
    if not os.path.exists(p):
        return out
    for line in open(p):
        if line.startswith('#') or not line.strip():
            continue
        f = line.rstrip('\n').split('\t')
        if f[0] == 'file':
            continue
        out.setdefault(f[0], {})[f[1]] = f[2] if len(f) > 2 else ''
    return out
