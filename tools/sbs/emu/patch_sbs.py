#!/usr/bin/env python3
"""patch_sbs.py CORE_DIR — add the sbs hooks (sbshook.c) to a COPY of harness/m64core-dbg (docs/081).

Idempotent. Same jump hook point as tools/coverage/emu/patch_core.py (DECLARE_JUMP of the pure
and cached interpreters, taken jumps), calling sbs_hit(); plus a store hook sbs_write() in
r4300_write_aligned_word / r4300_write_aligned_dword (physical address, before the store).
Run with R4300Emulator = 1 (cached interpreter): the new dynarec is not instrumented."""
import os, shutil, sys

core = sys.argv[1]
here = os.path.dirname(os.path.abspath(__file__))
r43 = os.path.join(core, 'src/device/r4300')
shutil.copy(os.path.join(here, 'sbshook.c'), os.path.join(r43, 'sbshook.c'))

DECL = '\n#include <stdint.h>\nstruct r4300_core;\nvoid sbs_hit(struct r4300_core*, uint32_t, int);'
HOOK = ('      if (take_jump) sbs_hit(r4300, jump_target, '
        '(link_register != &r4300_regs(r4300)[0]) ? 1 : ((#name[0] == \'J\' && #name[1] == 0) ? 0 : -1)); \\')

for fn, inc in (('pure_interp.c', '#include "pure_interp.h"'), ('cached_interp.c', '#include "cached_interp.h"')):
    p = os.path.join(r43, fn)
    s = open(p).read()
    if 'sbs_hit' in s:
        continue
    if inc not in s:
        sys.exit('patch_sbs: include anchor missing in ' + fn)
    s = s.replace(inc, inc + DECL, 1)
    out, n, in_jump = [], 0, False
    for l in s.split('\n'):
        out.append(l)
        if l.startswith('#define DECLARE_JUMP'):
            in_jump = True
        elif in_jump and not l.rstrip().endswith('\\'):
            in_jump = False
        if in_jump and 'check_cop1_unusable(r4300)) return;' in l and 'jump_target' in '\n'.join(out[-8:]):
            out.append(HOOK)
            n += 1
    if n == 0:
        sys.exit('patch_sbs: no DECLARE_JUMP hook point in ' + fn)
    open(p, 'w').write('\n'.join(out))
    print('patched', fn, n, 'hook(s)')

p = os.path.join(r43, 'r4300_core.c')
s = open(p).read()
if 'sbs_write' not in s:
    s = s.replace('int r4300_write_aligned_word(', 'void sbs_write(struct r4300_core*, uint32_t, uint32_t, uint32_t);\n'
                  'int r4300_write_aligned_word(', 1)
    a = '    address &= UINT32_C(0x1ffffffc);\n\n    mem_write32(mem_get_handler(r4300->mem, address), address & ~UINT32_C(3), value, mask);'
    if a not in s:
        sys.exit('patch_sbs: word store anchor missing')
    s = s.replace(a, '    address &= UINT32_C(0x1ffffffc);\n    sbs_write(r4300, address, value, mask);\n\n'
                  '    mem_write32(mem_get_handler(r4300->mem, address), address & ~UINT32_C(3), value, mask);', 1)
    b = '    const struct mem_handler* handler = mem_get_handler(r4300->mem, address);\n    mem_write32(handler, address + 0, value >> 32,      mask >> 32);'
    if b not in s:
        sys.exit('patch_sbs: dword store anchor missing')
    s = s.replace(b, '    sbs_write(r4300, address, (uint32_t)(value >> 32), (uint32_t)(mask >> 32));\n'
                  '    sbs_write(r4300, address + 4, (uint32_t)value, (uint32_t)mask);\n' + b, 1)
    open(p, 'w').write(s)
    print('patched r4300_core.c (store hook)')

p = os.path.join(core, 'src/main/main.c')
s = open(p).read()
if 'sbs_vi' not in s:
    a = 'void new_vi(void)\n{\n'
    if a not in s:
        sys.exit('patch_sbs: new_vi anchor missing')
    s = s.replace(a, 'void sbs_vi(void);\n' + a + '    sbs_vi();\n', 1)
    open(p, 'w').write(s)
    print('patched main.c (VI counter)')

mk = os.path.join(core, 'projects/unix/Makefile')
s = open(mk).read()
if 'sbshook.c' not in s:
    a = '    $(SRCDIR)/device/r4300/cached_interp.c \\'
    if a not in s:
        sys.exit('patch_sbs: Makefile anchor missing')
    s = s.replace(a, a + '\n    $(SRCDIR)/device/r4300/sbshook.c \\', 1)
    open(mk, 'w').write(s)
    print('patched Makefile')
