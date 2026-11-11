#!/usr/bin/env python3
"""patch_cap.py CORE_DIR — add the harvest10 entry-capture hook (caphook.c) to a COPY of
harness/m64core-dbg that tools/coverage/emu/patch_core.py already patched (cov_hit).
Idempotent. Inserts, in DECLARE_JUMP of the pure and cached interpreters:
  - right after the delay slot ran (r4300->delay_slot=0), cap_post() for taken jumps, so the
    registers are the callee's entry state (and JR ends a tracked activation);
  - after the cop1 check, cap_branch() for every conditional branch (name B*) while an
    activation is tracked (cap_tracking), with the branch PC and the outcome.
Adds caphook.c to the Makefile (the core already links zlib)."""
import os, shutil, sys
core = sys.argv[1]
here = os.path.dirname(os.path.abspath(__file__))
r43 = os.path.join(core, 'src/device/r4300')
shutil.copy(os.path.join(here, 'caphook.c'), os.path.join(r43, 'caphook.c'))
KIND = "(link_register != &r4300_regs(r4300)[0]) ? 1 : ((#name[0] == 'J' && #name[1] == 0) ? 0 : -1)"
for fn in ('pure_interp.c', 'cached_interp.c'):
    p = os.path.join(r43, fn)
    s = open(p).read()
    if 'cap_post' in s:
        continue
    s = s.replace('void cov_hit(struct r4300_core*, uint32_t, int);',
                  'void cov_hit(struct r4300_core*, uint32_t, int);\nvoid cap_post(struct r4300_core*, uint32_t, int);\n'
                  'void cap_branch(struct r4300_core*, uint32_t, int);\nextern int cap_tracking;', 1)
    PC = '*r4300_pc(r4300)' if fn == 'cached_interp.c' else 'r4300->interp_PC.addr'
    out, n, in_jump = [], 0, False
    for l in s.split('\n'):
        out.append(l)
        if l.startswith('#define DECLARE_JUMP'):
            in_jump = True
        elif in_jump and not l.rstrip().endswith('\\'):
            in_jump = False
        if in_jump and 'check_cop1_unusable(r4300)) return;' in l and 'jump_target' in '\n'.join(out[-8:]):
            ind = l[:len(l) - len(l.lstrip())]
            out.append(ind + "if (cap_tracking && #name[0] == 'B') cap_branch(r4300, " + PC + ", take_jump); \\")
        if in_jump and 'r4300->delay_slot=0;' in l:
            ind = l[:len(l) - len(l.lstrip())]
            out.append(ind + 'if (take_jump && !r4300->skip_jump) cap_post(r4300, jump_target, ' + KIND + '); \\')
            n += 1
    if n == 0:
        sys.exit('patch_cap: no hook point in ' + fn)
    open(p, 'w').write('\n'.join(out))
    print('patched', fn, n, 'hook(s)')
mk = os.path.join(core, 'projects/unix/Makefile')
s = open(mk).read()
if 'caphook.c' not in s:
    s = s.replace('    $(SRCDIR)/device/r4300/covhook.c \\', '    $(SRCDIR)/device/r4300/covhook.c \\\n    $(SRCDIR)/device/r4300/caphook.c \\', 1)
    open(mk, 'w').write(s)
    print('patched Makefile')
