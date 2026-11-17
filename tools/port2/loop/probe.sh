#!/bin/sh
# tools/port2/loop/probe.sh NAME FILE.c SPECFILE [oracle args...] — like try.sh, but the
# cases come from SPECFILE (direct_specs.txt syntax, incl. dumps= and poke=), expanded
# over the dumps of game/tests/oracle_loop/test/contexts.json. For trying perturbed-state
# direct cases before adding them to direct_specs.txt.
set -eu
N=$1; F=$2; SPEC=$3; shift 3
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
B=$(echo "$GCB/wave2-loop/try/$N" | sed 's#//*#/#g')
mkdir -p "$B/src"
cp "$F" "$B/src/$N.c"
cat > "$B/src/registry.c" <<R
#include "pp_rt.h"
extern const PPPortInfo pp_info_$N;
const PPPortInfo *const pp_registry[] = { &pp_info_$N, 0 };
const int pp_registry_count = 1;
R
make -s -C "$ROOT/game/tests/oracle_loop" oracle BUILD="$B" SRCDIR="$B/src" W2_SRCS="$N.c registry.c" >/dev/null
python3 -B - "$SPEC" "$ROOT" > "$B/probe_cases.txt" <<'P'
import json, os, sys
spec, root = sys.argv[1], sys.argv[2]
dumps = [d for d, _ in json.load(open(os.path.join(root, 'game/tests/oracle_loop/test/contexts.json')))['dumps']]
am = {}
for l in open(os.path.join(root, 'tools/port2/loop/argmaps.txt')):
    if l.strip() and not l.startswith('#') and not l.startswith('ipa '):
        am[l.split()[0]] = l.split()[1]
for l in open(spec):
    if not l.strip() or l.startswith('#'):
        continue
    t = l.split(); sel = dumps
    if t[0].startswith('dumps='):
        keys = t[0][6:].split(','); sel = [d for d in dumps if any(k in os.path.basename(d) for k in keys)]; t = t[1:]
    cap = None
    if t[0].startswith('capture='):
        cap = t[0][8:].split(':'); t = t[1:]
    for d in sel:
        a = (' args=' + am[t[0]]) if t[0] in am else ''
        if cap:
            print('capture %s %s %s %s %s%s' % (t[0], d, cap[0], cap[1], ' '.join(t[1:]), a))
        else:
            print('direct %s %s %s%s' % (t[0], d, ' '.join(t[1:]), a))
P
ROOT="$ROOT" M64CTL=${M64CTL:-/tmp/m64ctl} "$B/oracle" "$B/probe_cases.txt" -a "$ROOT/game/tests/oracle_loop/test/ipa_maps.txt" -s "$ROOT/game/tests/oracle_loop/test/os_stubs.txt" ${*:--v}
