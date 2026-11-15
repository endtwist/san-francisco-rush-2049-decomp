#!/usr/bin/env python3
"""gamecore/ported/shims/gen_shims.py — mechanically port the BYTE-MATCHED
static-image library functions (libc / libm / libultra gu / a few libultra
os helpers) that the production ported library calls, into
gamecore/ported/shims/gen/<name>.c (docs/060).

Same transform as wave 1 (tools/port/port.py, used as a library, UNMODIFIED)
plus the wave-2 staging pre-pass (tools/port2/triage.py stage(): libc stubs,
header symlinks), plus a few per-TU pre-passes recorded below (each one is a
source-level rewrite that clang/port.py can parse and that is semantically
identical for the code paths in question; the oracle in shim_oracle.c is the
judge, not this comment):

  lib_34a0 (fcvt = the ROM's BSD vsprintf):
    * IDO va_arg uses __builtin_classof (unknown to clang): replaced by the
      equivalent o32 stack walk for 4- and 8-byte types (align to 4 / 8,
      advance by 4 / 8). IDO's odd/2-tagged-pointer double path (register
      float varargs) cannot occur: every caller's ap is a 4-aligned stack /
      RDRAM address.
    * DoubleBits bitfields (port.py has no bitfield support) -> plain struct;
      __isinf/__isnan bodies (the only users) removed, so fcvt calls them
      through pp_call -> handwritten shims (shims.c) validated by the oracle.
    * local `enum {OCT,DEC,HEX,BIN} base;` -> int + file-scope enum.
    * modf / __ecvt_internal / __round_helper (fcvt's same-TU callees) are
      EXPORTED (port.py `only`, non-static + thunk + pp_info_NAME) so the shim
      table registers them at their own ROM addresses (batch 15 lane G);
      fcvt still calls them directly.

Inputs are READ-ONLY (SFRush2049-decomp/, tools/port/, tools/port2/).
Output: gamecore/ported/shims/gen/*.c (checked in; build output; never edit).
usage: python3 -B gamecore/ported/shims/gen_shims.py
"""
import os, re, shutil, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
DECOMP = os.path.join(ROOT, 'SFRush2049-decomp')
OUT = os.path.join(HERE, 'gen')
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(ROOT, 'tools/port2'))
sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
import port as P      # noqa: E402
import triage as T    # noqa: E402

# name, ROM address (asserted against symbol_addrs), source TU, true identity note
# EXPORT: per-job extra same-TU functions emitted non-static with their own pp_info_NAME
# (registered in shims.c at their own addresses; validated by shim_oracle.c direct suites)
EXPORT = {'fcvt': ['modf', '__ecvt_internal', '__round_helper']}
JOBS = [
    ('memset',              0x80002790, 'src/rom/lib_3390.c', 'libc memset'),
    ('memchr',              0x80002730, 'src/rom/lib_3330.c', 'libc memchr (callee of fcvt)'),
    ('strlen',              0x80007C40, 'src/rom/lib_8800.c', 'libc strlen'),
    ('memcpy',              0x80007C68, 'src/rom/lib_8800.c', 'libc memcpy (byte loop)'),
    ('modff',               0x80002A64, 'src/rom/lib_34a0.c', 'libm modff'),
    ('fcvt',                0x80002CD0, 'src/rom/lib_34a0.c', 'BSD vsprintf(buf, fmt, ap) (decomp name "fcvt")'),
    ('guOrtho',             0x80008BB4, 'src/rom/lib_9660.c', 'libultra guOrtho'),
    ('guPerspective',       0x80008E50, 'src/rom/lib_9820.c', 'libultra guPerspective'),
    ('guLookAtF',           0x80008EB0, 'src/rom/lib_9ab0.c', 'libultra guLookAtF'),
    ('guMtxIdent',          0x8000941C, 'src/rom/lib_9de0.c', 'libultra guMtxIdent'),
    ('guMtxF2L',            0x800091E0, 'src/rom/lib_9de0.c', 'libultra guMtxF2L (callee of guOrtho/guPerspective)'),
    ('guMtxIdentF',         0x80009394, 'src/rom/lib_9de0.c', 'libultra guMtxIdentF (callee of gu*F)'),
    ('viDeadlinePassed',    0x800015BC, 'src/rom/lib_1050.c', 'scheduler VI deadline test'),
    ('osScAddClient',       0x800005D4, 'src/rom/lib_1050_sdk.c', 'libultra sched osScAddClient'),
    ('osPfsReAllocate',     0x8000BE50, 'src/rom/lib_c990.c', 'really osGetThreadPri (returns thread->priority)'),
    ('osSetEventMesgAlt',   0x80006E10, 'src/rom/lib_7a10.c', 'really osSetEventMesg (libultra 2.0, PRENMI)'),
    ('update_viewport',     0x80001F2C, 'src/rom/lib_21f0.c', 'VI viewport offset + display_update (OSViMode on the mirror)'),
]

FMT_VA_ARG = ('#define va_arg(list,mode) (((mode *)(list = (char *)((((unsigned int)(list)) + '
              '(sizeof(mode)>4?7:3)) & (sizeof(mode)>4?-8:-4)) + (sizeof(mode)>4?8:4)))[-1])')


def fix_34a0(text, d):
    h = open(os.path.join(DECOMP, 'include/static_formatter_context.h')).read()
    h, n = re.subn(r'#define va_arg\(list,mode\).*', FMT_VA_ARG, h)
    assert n == 1, 'va_arg macro not found'
    open(os.path.join(d, 'pp_shim_fmt.h'), 'w').write(h)
    text = text.replace('#include "static_formatter_context.h"', '#include "pp_shim_fmt.h"')
    dh = open(os.path.join(DECOMP, 'include/static_debug_context.h')).read()
    dh, n = re.subn(r'typedef struct \{\s*unsigned sign:1;\s*unsigned exponent:11;\s*unsigned fraction:20;'
                    r'\s*unsigned low;\s*\} DoubleBits;', 'typedef struct { unsigned hi; unsigned low; } DoubleBits;', dh)
    assert n == 1, 'DoubleBits not found'
    dh = dh.replace('"../src/rom/rom_tu.h"', '"%s"' % os.path.join(DECOMP, 'src/rom/rom_tu.h'))
    p = os.path.join(d, 'static_debug_context.h')
    if os.path.lexists(p):
        os.unlink(p)
    open(p, 'w').write(dh)
    text, n = re.subn(r'^int (__isinf|__isnan)\(register double x\) \{.*\}\s*$',
                      r'/* pp-shim: \1 body removed (bitfields); handwritten shim in shims.c */', text, flags=re.M)
    assert n == 2, '__isinf/__isnan bodies not found'
    assert 'enum {OCT,DEC,HEX,BIN} base;' in text
    text = text.replace('enum {OCT,DEC,HEX,BIN} base;', 'int base; /* pp-shim: was enum {OCT,DEC,HEX,BIN} */')
    text = text.replace('int fcvt(char *fp', 'enum { OCT, DEC, HEX, BIN };\nint fcvt(char *fp', 1)
    return text


def fix_inline_m2c(text, d):
    # m2c_types.h (nested include) declares OSViMode/OSSched as anonymous
    # typedef structs; port.py names anonymous tags only in the main file
    # (tools/port2/TRIAGE.md upstream fix 3), so inline it at the top.
    m = open(os.path.join(DECOMP, 'include/m2c_types.h')).read()
    pre = ''.join('#include "%s"\n' % h for h in ('types.h', 'PR/os.h', 'PR/os_ai.h', 'PR/os_cont.h',
                  'PR/os_message.h', 'PR/os_pfs.h', 'PR/os_pi.h', 'PR/os_thread.h', 'PR/os_time.h'))
    return pre + '/* pp-shim: inlined include/m2c_types.h */\n' + m + '\n' + text


FIXUPS = {'src/rom/lib_34a0.c': fix_34a0, 'src/rom/lib_21f0.c': fix_inline_m2c,
          'src/rom/lib_1050_sdk.c': fix_inline_m2c}


def header(name, addr, src, note):
    return ('/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.\n'
            ' *   function : %s   (%s)\n'
            ' *   ROM addr : 0x%08X   image: static (boot segment, 0x80000400)\n'
            ' *   source   : SFRush2049-decomp/%s (byte-matched: PROMOTED, full-ROM SHA-1 gate)\n'
            ' *   generator: %s + shims pre-pass\n'
            ' * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */\n'
            % (name, note, addr, src, P.GEN_VERSION))


def main():
    P.SYMS = P.load_symbols()
    os.makedirs(OUT, exist_ok=True)
    scr = tempfile.mkdtemp(prefix='ppshim-')
    bad = 0
    for name, addr, src, note in JOBS:
        sa = P.SYMS.get(name)
        if sa != addr:
            print('FAIL %s: symbol_addrs says %s, table says 0x%08X' % (name, hex(sa) if sa else None, addr))
            bad += 1
            continue
        if any(not P.SYMS.get(x) for x in EXPORT.get(name, ())):
            print('FAIL %s: an EXPORT name is missing from symbol_addrs' % name)
            bad += 1
            continue
        d = os.path.join(scr, name)
        os.makedirs(d)
        text, nm = T.stage(dict(kind='matched_c', path=src, sym=name, key=name), d)
        if src in FIXUPS:
            text = FIXUPS[src](text, d)
        f = os.path.join(d, nm)
        open(f, 'w').write(text)
        tmp = os.path.join(d, 'out.c')
        try:
            P.port(f, tmp, only=[name] + EXPORT.get(name, []), scratch=d)
        except P.Unsupported as e:
            print('FAIL %s: %s' % (name, str(e)[:300]))
            bad += 1
            continue
        body = open(tmp).read()
        # port.py's own banner -> ours
        body = re.sub(r'^/\*.*?\*/\n', '', body, count=1, flags=re.S) if body.startswith('/*') else body
        body = header(name, addr, src, note) + body
        out = os.path.join(OUT, name + '.c')
        if not os.path.exists(out) or open(out).read() != body:
            open(out, 'w').write(body)
            print('wrote %s' % os.path.relpath(out, ROOT))
        else:
            print('same  %s' % os.path.relpath(out, ROOT))
    shutil.rmtree(scr, ignore_errors=True)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
