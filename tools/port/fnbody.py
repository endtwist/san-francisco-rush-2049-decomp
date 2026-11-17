"""tools/port/fnbody.py -- where a ported function's code is in its source file, found by the function's name.

The mutation and coverage tools (mutate.py, mutgate.py, mutgate_w2.py, game/tests/oracle/coverage/3/tools/cov.py and
evalcases.py) used to find a port by the generator's comment, `static /* NAME @ 0xADDR: mechanically ported by port.py
*/`, and took the first ` pp_NAME(` after it. The readability rewrite replaced those comments with file headers, so
`src.find('mechanically ported')` is -1 and the first ` pp_NAME(` is usually the prototype above the definition.

A port is `pp_NAME` in a file named by game/runtime/manifest.tsv (and tools/coverage/data/levels.tsv by ROM address),
the same way tools/port/regcheck.py finds inlined routine copies (name_addr). This module finds the definition itself:

  find_def(src, name)   -> (start of the identifier pp_NAME, offset of the body's '{') of the first definition
                           (`pp_NAME(...) {`, not a prototype `pp_NAME(...);` and not a call), or None
  body_span(src, name)  -> (i, j): the port's own code, i = start of the definition, j = the thunk
                           `PPRet pp_thunk_NAME` when the file has one after it, else the end of the function body
  port_origin(src, name)-> 'g' | 'o' | 'h' | None: the origin letter of `pp_info_NAME = { ... }`
"""
import re


def _def_re(name):
    # [type] pp_NAME ( params ) {   -- the type may be on the line before, a prototype ends in ';' and has no '{'
    return re.compile(r'(?m)^[ \t]*(?:[A-Za-z_][\w \t\*]*[ \t\*])?(pp_%s)[ \t]*\([^;{}]*\)[ \t\r\n]*\{' % re.escape(name))


def find_def(src, name):
    m = _def_re(name).search(src)
    if not m:
        return None
    return m.start(1), m.end() - 1


def body_end(src, brace):
    """offset just past the '}' that closes the '{' at `brace` (strings, char literals and comments skipped)"""
    depth, i, n = 0, brace, len(src)
    while i < n:
        c = src[i]
        if c == '"' or c == "'":
            q = c
            i += 1
            while i < n and src[i] != q:
                i += 2 if src[i] == '\\' else 1
        elif c == '/' and src.startswith('//', i):
            i = src.find('\n', i)
            if i < 0:
                return n
        elif c == '/' and src.startswith('/*', i):
            i = src.find('*/', i)
            if i < 0:
                return n
            i += 1
        elif c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return n


def body_span(src, name):
    d = find_def(src, name)
    if not d:
        return None
    i, brace = d
    t = src.find('\nPPRet pp_thunk_%s' % name, brace)
    return i, (t if t >= 0 else body_end(src, brace))


def port_origin(src, name):
    m = re.search(r'pp_info_%s\s*=\s*\{[^}]*,\s*\'(\w)\'\s*\}' % re.escape(name), src)
    return m.group(1) if m else None


def manifest(tree):
    """{name: {'file': path relative to the tree, 'override': bool, 'addr': int, 'origin': 'g'|'o', 'subsystem': dir}} of the
    production ports, from <tree>/runtime/manifest.tsv (addr, name, sig, ret, origin, part, source). The JSON manifest of
    the oracle suite (tests/oracle/manifest.json) still names the porting-era paths (gen/<part>/...)."""
    import os
    out = {}
    for line in open(os.path.join(tree, 'runtime', 'manifest.tsv'), errors='replace'):
        f = line.rstrip('\n').split('\t')
        if len(f) >= 7 and f[0].startswith('0x'):
            rel = f[6].split('/', 1)[1] if '/' in f[6] else f[6]    # the tree's own name ("game") is not part of it
            out[f[1]] = {'file': rel, 'override': f[4] == 'o', 'addr': int(f[0], 16), 'origin': f[4],
                         'subsystem': rel.split('/')[0]}
    return out
