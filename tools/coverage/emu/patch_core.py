#!/usr/bin/env python3
"""patch_core.py CORE_DIR — add the cov10 call counter to a COPY of harness/m64core-dbg.

Idempotent. Inserts a cov_hit() call into DECLARE_JUMP of the pure and cached
interpreters (taken jumps: link != $zero -> call, name == J -> jump), copies
covhook.c into src/device/r4300/ and adds it to projects/unix/Makefile.
The new dynarec is NOT instrumented: run with R4300Emulator = 1 (cached interpreter)."""
import os, re, shutil, sys

core = sys.argv[1]
here = os.path.dirname(os.path.abspath(__file__))
r43 = os.path.join(core, 'src/device/r4300')
shutil.copy(os.path.join(here, 'covhook.c'), os.path.join(r43, 'covhook.c'))

HOOK = ('      if (take_jump) cov_hit(r4300, jump_target, '
        '(link_register != &r4300_regs(r4300)[0]) ? 1 : ((#name[0] == \'J\' && #name[1] == 0) ? 0 : -1)); \\\n')

for fn in ('pure_interp.c', 'cached_interp.c'):
    p = os.path.join(r43, fn)
    s = open(p).read()
    if 'cov_hit' in s:
        continue
    # declaration after the includes
    s = s.replace('#include "pure_interp.h"', '#include "pure_interp.h"\n#include <stdint.h>\nstruct r4300_core;\nvoid cov_hit(struct r4300_core*, uint32_t, int);', 1) \
        if fn == 'pure_interp.c' else \
        s.replace('#include "cached_interp.h"', '#include "cached_interp.h"\n#include <stdint.h>\nstruct r4300_core;\nvoid cov_hit(struct r4300_core*, uint32_t, int);', 1)
    # insert hook after every "if (cop1 && check_cop1_unusable(r4300)) return; \" inside DECLARE_JUMP bodies that have jump_target
    out, n = [], 0
    lines = s.split('\n')
    in_jump = False
    for l in lines:
        out.append(l)
        if l.startswith('#define DECLARE_JUMP'):
            in_jump = True
        elif in_jump and not l.rstrip().endswith('\\'):
            in_jump = False
        if in_jump and 'check_cop1_unusable(r4300)) return;' in l:
            # only in variants that defined jump_target (not _IDLE)
            blk = '\n'.join(out[-8:])
            if 'jump_target' in blk:
                out.append(HOOK.rstrip('\n'))
                n += 1
    if n == 0:
        sys.exit('patch_core: no DECLARE_JUMP hook point in ' + fn)
    open(p, 'w').write('\n'.join(out))
    print('patched', fn, n, 'hook(s)')

mk = os.path.join(core, 'projects/unix/Makefile')
s = open(mk).read()
if 'covhook.c' not in s:
    s = s.replace('    $(SRCDIR)/device/r4300/cached_interp.c \\',
                  '    $(SRCDIR)/device/r4300/cached_interp.c \\\n    $(SRCDIR)/device/r4300/covhook.c \\', 1)
    open(mk, 'w').write(s)
    print('patched Makefile')
