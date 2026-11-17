#!/usr/bin/env python3
"""scan_literals.py — no ROM-derived literal tables or constants in
game/physics and game/ai (docs/056 sec. 9, docs/067).

A value the ROM keeps in .rodata/.data (a table, a tuning constant, an
epsilon) must be read from the RDRAM mirror at the ROM's address, never
compiled in. What may stay in the code is what the ROM encodes in its
instructions: lui/mtc1 float immediates, shifts, strides, loop bounds,
struct offsets, addresses. The check, over every .c/.h of the two
directories (tests, tools, fixtures and the retired upstream excluded;
comments stripped):

 1. float literal: a single-precision literal (suffix f) must have a bit
    pattern whose low 16 bits are zero (the only floats a lui can build);
    a double literal must have its low 48 bits zero (lui of the high word).
    e.g. 0.5f, 1.25f, 300.0f pass; 3.1f, 1e-4f, 1.4667f fail.
 2. literal table: an initializer list { ... } with 3 or more numeric
    entries that are not all N64 addresses (0x80000000..0x80FFFFFF) is a
    compiled-in table and fails.
 3. integer literal >= 0x10000 that is not an N64 address, a mask or a
    power of two (e.g. a packed constant) fails.
Prints every finding; exit 1 if any. --selftest checks the detector on
known-bad / known-good snippets (it must flag the old upstream gear table
{0, 3.1, 1.78, 1.29, 1.0, -3.1} and the 1e-4 epsilon)."""
import os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
GC = os.path.abspath(os.path.join(HERE, '..', '..'))
DIRS = [os.path.join(GC, 'physics'), os.path.join(GC, 'ai')]
SKIP_FILES = {'test_physics.c'}           # the legacy fixture-replay test (test code)
SKIP_DIRS = {'test', 'tools', 'fixtures', 'upstream'}

FLOAT = re.compile(r'(?<![\w.])((?:\d+\.\d*|\.\d+|\d+)(?:[eE][-+]?\d+)?)([fF]?)(?![\w.])')
HEXI = re.compile(r'\b0[xX]([0-9A-Fa-f]+)[uUlL]*\b')
DECI = re.compile(r'(?<![\w.])(\d+)[uUlL]*(?![\w.])')
TABLE = re.compile(r'=\s*\{([^{}]*)\}', re.S)


def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), s, flags=re.S)
    s = re.sub(r'//[^\n]*', '', s)
    s = re.sub(r'"(?:\\.|[^"\\])*"', '""', s)        # strings (labels of pp_call)
    s = re.sub(r"'(?:\\.|[^'\\])'", "' '", s)
    return s


def is_addr(v):
    return 0x80000000 <= v <= 0x80FFFFFF


def float_ok(txt, suf):
    v = float(txt)
    if suf:
        b = struct.unpack('>I', struct.pack('>f', v))[0]
        return (b & 0xFFFF) == 0 and struct.unpack('>f', struct.pack('>I', b))[0] == v
    b = struct.unpack('>Q', struct.pack('>d', v))[0]
    return (b & 0xFFFFFFFFFFFF) == 0


def scan_text(src, name='<text>'):
    out = []
    s = strip_comments(src)
    lines = s.split('\n')
    for ln, l in enumerate(lines, 1):
        if l.lstrip().startswith('#include') or l.lstrip().startswith('#error'):
            continue
        for m in FLOAT.finditer(l):
            txt, suf = m.group(1), m.group(2)
            if '.' not in txt and 'e' not in txt.lower():
                continue                      # an integer
            if not float_ok(txt, suf):
                out.append('%s:%d: float literal %s%s is not a ROM instruction immediate (read it from the mirror)' % (name, ln, txt, suf))
        for m in HEXI.finditer(l):
            v = int(m.group(1), 16)
            if v >= 0x10000 and not is_addr(v) and (v & (v + 1)) and (v & (v - 1)) and not re.fullmatch(r'F*0*', m.group(1).upper()):
                out.append('%s:%d: integer literal 0x%X looks like packed data' % (name, ln, v))
    for m in TABLE.finditer(s):
        items = [x.strip() for x in m.group(1).split(',') if x.strip()]
        nums = []
        for x in items:
            x = re.sub(r'[uUlLfF]+$', '', x.lstrip('-+'))
            try:
                nums.append(int(x, 0))
            except ValueError:
                try:
                    nums.append(float(x))
                except ValueError:
                    nums.append(None)
        nn = [v for v in nums if v is not None]
        if len(nn) >= 3 and not all(isinstance(v, int) and is_addr(v) for v in nn):
            ln = s[:m.start()].count('\n') + 1
            out.append('%s:%d: literal table of %d numbers {%s} (a ROM table: read it from the mirror)' %
                       (name, ln, len(nn), ', '.join(items[:6]) + (', ...' if len(items) > 6 else '')))
    return out


def _ported_files():
    """the mechanically ported functions and hand-adapter tables that joined the subsystem directories in the
    subsystem layout (docs/133: tools/refactor/layout_map.tsv rows moved from ported/ or wave2/); the scan is
    about the hand-written sources, as before the move"""
    tree = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
    m = os.path.join(tree, '..', 'tools', 'refactor', 'layout_map.tsv')
    out = set()
    if os.path.isdir(os.path.join(tree, 'ported')) or not os.path.exists(m):
        return out
    sys.path.insert(0, os.path.join(tree, '..', 'tools', 'refactor'))
    import layout     # the layout map chained with the function-rename map (docs/140): current file names
    for r in layout.rows():
        if r['action'] == 'move' and r['old'].startswith(('ported/', 'wave2/')):
            out.add(os.path.normpath(os.path.join(tree, r['new'])))
    return out


def files():
    ported = _ported_files()
    for d in DIRS:
        for root, ds, fs in os.walk(d):
            ds[:] = [x for x in ds if x not in SKIP_DIRS]
            for f in sorted(fs):
                if f.endswith(('.c', '.h')) and f not in SKIP_FILES and os.path.normpath(os.path.join(root, f)) not in ported:
                    yield os.path.join(root, f)


def selftest():
    bad = ['static const float kGear[6] = {0, 3.1f, 1.78f, 1.29f, 1.0f, -3.1f};',
           'float eps = 1e-4f;', 'x = y * 1.4667f;', 'double k = 0.1;', 'u32 packed = 0x3F8CCCCDu;']
    good = ['x = y * 0.5f + 1.25f - 300.0f;', 'f = RO_F32(0x80124454u);', 'static const T k = { 0x8002D750u, 0x8002D778u, 0x8002D780u };',
            'p = car + 0x808u; m = v & 0x3FF; n = 1u << 16; w = 0xFFFF0000u;', 'd = x + 0.5;  /* 3.14159 in a comment */']
    ok = True
    for b in bad:
        if not scan_text(b):
            print('SELFTEST: not flagged: %s' % b); ok = False
    for g in good:
        r = scan_text(g)
        if r:
            print('SELFTEST: false positive: %s -> %s' % (g, r)); ok = False
    return ok


def main():
    if not selftest():
        print('FAIL scan_literals selftest'); return 1
    found, n = [], 0
    for p in files():
        n += 1
        found += scan_text(open(p).read(), os.path.relpath(p, GC))
    for f in found:
        print('FAIL ' + f)
    print('%s scan_literals: %d files in game/physics + game/ai, %d findings' % ('PASS' if not found else 'FAIL', n, len(found)))
    return 1 if found else 0


if __name__ == '__main__':
    sys.exit(main())
