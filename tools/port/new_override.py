#!/usr/bin/env python3
"""new_override.py NAME "reason" — start a hand fix for a ported function.

Copies the generated gamecore/ported/gen/<subsystem>/NAME.c to
gamecore/ported/overrides/NAME.c with an OVERRIDE header (reason + the
generated-hash it was forked from) and origin 'o' in its PPPortInfo. Edit the
override, then run tools/port/regen.sh: the build and the registry use the
override instead of the generated file, and gen_all.py warns when the
generated body changes later (stale override). See docs/058 sec. 4.
"""
import sys as _retired_sys
_retired_sys.exit('retired: this generator wrote the porting-era gen/ and overrides/ directories, which game/ no longer has (docs/133, docs/138). What it produced is ordinary source in game/<subsystem>/ now: edit it there. tools/port/port.py (the transform) still runs on a single function.')
import json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
PORTED = os.path.join(HERE, '../../gamecore/ported')


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    name, reason = sys.argv[1], sys.argv[2]
    man = json.load(open(os.path.join(PORTED, 'gen/manifest.json')))['functions']
    rec = man.get(name)
    if not rec or not rec.get('file'):
        sys.exit('%s: no generated file (not a transformable matched function)' % name)
    dst = os.path.join(PORTED, 'overrides', name + '.c')
    if os.path.exists(dst):
        sys.exit('%s exists' % dst)
    src = open(os.path.join(PORTED, rec['file'])).read()
    body = src.split('#include "pp_rt.h"', 1)[1]
    body = re.sub(r"(pp_thunk_%s, )'g' \}" % re.escape(name), r"\1'o' }", body)
    hdr = ('/* OVERRIDE of %s (ROM 0x%s, %d bytes, subsystem %s) — hand-maintained.\n'
           ' *   forked from: %s\n'
           ' *   generated-hash: %s\n'
           ' *   reason: %s\n'
           ' * Replaces the generated body in the build and the registry (docs/058).\n'
           ' * Keep the pp_%s signature, pp_thunk_%s and pp_info_%s (origin \'o\'). */\n'
           % (name, rec['addr'][2:], rec['size'], rec['subsystem'], rec['file'], rec['gen_hash'], reason,
              name, name, name))
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    open(dst, 'w').write(hdr + '#include "pp_rt.h"' + body)
    print('wrote', os.path.relpath(dst, os.path.join(HERE, '../..')), '- now edit it and run tools/port/regen.sh')


if __name__ == '__main__':
    main()
