#!/usr/bin/env python3
"""tools/native/audit_files.py -- the production source set of the lane-D slice (S1-audit-d).

Production = the files the production library and the headless runner compile: runtime/ports.mk (PP_PROD_SRCS), the
hand adapters of runtime/Makefile with the hand sources their *.mk files add, the boot/core sources of
tools/playable/run, and every file those #include (transitively, quote includes inside game/). A file of the slice
that is none of these is oracle- or test-only.  Prints: path<TAB>class (prod|nonprod|test)."""
import os, re, sys, glob
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
G = os.path.join(ROOT, 'game')
SLICE = ['race', 'modes', 'battle', 'unlocks', 'objects', 'save', 'input', 'boot', 'crash', 'debugmenu', 'core',
         'libultra', 'memory', 'inflate', 'math', 'libc', 'runtime']


def rd(p):
    try:
        return open(p, errors='replace').read()
    except OSError:
        return ''


def prod_roots():
    r = set()
    for m in re.finditer(r'^\s+([\w/]+\.c)\s*\\?\s*$', rd(G + '/runtime/ports.mk'), re.M):
        r.add(m.group(1))
    mk = rd(G + '/runtime/Makefile')
    for m in re.finditer(r'\$\(GC\)/([\w/]+\.c)', mk):
        r.add(m.group(1))
    for f in glob.glob(G + '/*/*_adapters.mk'):
        for m in re.finditer(r'\$\(GC\)/([\w/]+\.c)', rd(f)):
            r.add(m.group(1))
    run = rd(ROOT + '/tools/playable/run')
    for m in re.finditer(r'\$GC/([\w/]+\.c)', run):
        r.add(m.group(1))
    r |= {'runtime/pp_registry.c', 'runtime/registry_prod.c', 'runtime/hand_adapters.c', 'runtime/hand_discovered.c',
          'runtime/pp_fallback_stub.c', 'runtime/shims/shims.c', 'runtime/shims/pp_shim_fallback.c'}
    if os.path.isdir(G + '/runtime/shims/gen'):          # a tree from before the registry thunks moved to tools/native/harness/shims
        for f in os.listdir(G + '/runtime/shims/gen'):
            r.add('runtime/shims/gen/' + f)
    return r


def closure(roots):
    seen, todo = set(), list(roots)
    while todo:
        f = todo.pop()
        if f in seen or not os.path.exists(G + '/' + f):
            continue
        seen.add(f)
        for m in re.finditer(r'^\s*#\s*include\s+"([^"]+)"', rd(G + '/' + f), re.M):
            inc = m.group(1)
            for base in (os.path.dirname(f), '', 'runtime', 'core', 'boot'):
                c = os.path.normpath(os.path.join(base, inc))
                if os.path.exists(G + '/' + c):
                    todo.append(c)
                    break
    return seen


def classify():
    prod = closure(prod_roots())
    out = {}
    for d in SLICE:
        for dp, dn, fn in os.walk(G + '/' + d):
            for f in fn:
                if not f.endswith(('.c', '.h')):
                    continue
                rel = os.path.relpath(os.path.join(dp, f), G)
                parts = rel.split('/')
                if any(x in ('test', 'tests', 'fixtures', 'rftest', 'tools') for x in parts) or f.startswith(('test_', 'oracle_')):
                    c = 'test'
                elif rel in prod:
                    c = 'prod'
                else:
                    c = 'nonprod'
                out[rel] = c
    return out


if __name__ == '__main__':
    c = classify()
    for k in sorted(c):
        print('%s\t%s' % (k, c[k]))
