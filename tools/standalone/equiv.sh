#!/bin/bash
# tools/standalone/equiv.sh — DEVELOPMENT check (needs the ROM and git; references/rom-and-resources.md):
# the references/rom-and-resources.md loader (resources folder of data sections, no code) leaves the RDRAM mirror
# byte-identical to the pre-074 loader (whole decoded code images + the IPL3's 1 MB
# boot.bin copy) everywhere outside the code ranges, at every checkpoint of every pad
# script. The pre-074 loader is game/boot/boot_res.c + boot_os.c and
# tools/playable/make_resources.py as of git HEAD (read with `git show`, nothing checked out).
#   GC_BUILD_DIR=/tmp/<key>-build6 tools/standalone/equiv.sh [script names...]
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
GC="$ROOT/game"
: "${GC_BUILD_DIR:?set GC_BUILD_DIR}"
OUT="$GC_BUILD_DIR/equiv"; mkdir -p "$OUT/old" "$OUT/dumps"
REV=${EQUIV_REV:-HEAD}
make -s -C "$GC/runtime" lib GC_BUILD_DIR="$GC_BUILD_DIR" >/dev/null
CF="-O2 -g -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$GC/runtime -I$GC/core -I$GC/boot -I$GC"
B="$GC/boot"
COMMON="$B/boot_spine.c $B/boot_inflate.c $B/boot_sched.c $B/boot_libultra.c $B/boot_vi.c $B/boot_gfx.c $B/boot_overlay.c $B/boot_frontend.c $B/boot_menu.c $B/boot_players.c $B/boot_mode.c $B/boot_adapters.c $B/boot_online.c $B/boot_pak.c $B/boot_pfs.c $HERE/equiv.c"
LIBS="$GC_BUILD_DIR/ported/libgamecore_ported.a $GC/core/core.c $GC/core/os_shim.c $GC/physics/helpers.c $GC/physics/pa_flag_reset.c $GC/physics/pa_input_smooth.c $GC/physics/pa_pre_sub.c $GC/physics/physics_host.c -lz -lm -lpthread"
(cd "$ROOT" && git show "$REV:game/boot/boot_res.c" > "$OUT/old/boot_res.c" && git show "$REV:game/boot/boot_os.c" > "$OUT/old/boot_os.c" \
   && git show "$REV:tools/playable/make_resources.py" > "$OUT/old/make_resources.py")
cc $CF -o "$OUT/equiv_new" $B/boot_os.c $B/boot_res.c $COMMON $LIBS
cc $CF -I"$B" -o "$OUT/equiv_old" "$OUT/old/boot_os.c" "$OUT/old/boot_res.c" $COMMON $LIBS
[ -f "$OUT/res_old/data/boot.bin" ] || PYTHONPATH="$ROOT/tools/census" python3 "$OUT/old/make_resources.py" "$OUT/res_old" >/dev/null
[ -f "$OUT/res_new/data/MANIFEST.txt" ] || python3 "$HERE/extract.py" "$OUT/res_new" >/dev/null
NAMES="$*"; [ -n "$NAMES" ] || NAMES=$(cd "$ROOT/tools/playable/scripts" && ls *.txt | sed 's/\.txt$//')
rc=0
for n in $NAMES; do
  s="$ROOT/tools/playable/scripts/$n.txt"
  F=$(grep -oE '^#\s*fields\s+[0-9]+' "$s" | grep -oE '[0-9]+' || echo 1800)
  AT=$(python3 -c "print(','.join(str(f) for f in list(range(300, $F, 300)) + [$F]))")
  rm -f "$OUT/dumps/${n}_"*.bin
  "$OUT/equiv_old" --resources "$OUT/res_old" --script "$s" --out "$OUT/dumps/${n}_old" --at "$AT" > "$OUT/${n}_old.log" 2>&1 || true
  "$OUT/equiv_new" --resources "$OUT/res_new" --script "$s" --out "$OUT/dumps/${n}_new" --at "$AT" > "$OUT/${n}_new.log" 2>&1 || true
  python3 - "$OUT/res_new/data/MANIFEST.txt" "$OUT/dumps" "$n" "$AT" <<'PY' || rc=1
import sys, os, struct
man, d, name, at = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
code = {}
for ln in open(man):
    c = ln.rstrip('\n').split('\t')
    if ln.startswith('#') or len(c) < 10 or c[3] not in ('text', 'ucode'):
        continue
    lo = int(c[6], 16) & 0x1FFFFFFF
    code.setdefault(c[7], []).append((lo, lo + int(c[4], 16)))
bad = 0
for f in at.split(','):
    a, b = os.path.join(d, '%s_old_%s.bin' % (name, f)), os.path.join(d, '%s_new_%s.bin' % (name, f))
    if not (os.path.exists(a) and os.path.exists(b)):
        print('EQUIV %s field %s: dump missing (old %s, new %s)' % (name, f, os.path.exists(a), os.path.exists(b))); bad += 1; continue
    A, B = open(a, 'rb').read(), open(b, 'rb').read()
    # code ranges: the boot segment + game image always; an overlay's while its loaded flag is set
    ex = code['boot'] + code['gamecode']
    fa = A[0x11ED00]; fb = A[0x11ED04]
    if fa: ex += code['ovl_a']
    if fb: ex += code['ovl_b']
    mask = bytearray(len(A))
    for lo, hi in ex:
        mask[lo:hi] = b'\1' * (hi - lo)
    diffs, i = [], 0
    while i < len(A):
        if A[i] != B[i] and not mask[i]:
            j = i
            while j < len(A) and A[j] != B[j] and not mask[j]:
                j += 1
            diffs.append((i, j)); i = j
        else:
            i += 1
    excl = sum(hi - lo for lo, hi in ex)
    if diffs:
        bad += 1
        print('EQUIV %s field %s: %d differing runs outside code, first %s' % (name, f, len(diffs), ', '.join('0x%08X+%d' % (0x80000000 | x, y - x) for x, y in diffs[:6])))
    else:
        print('EQUIV %s field %s: identical outside code (%d bytes of code ranges excluded; ovl flags A=%d B=%d)' % (name, f, excl, fa, fb))
sys.exit(1 if bad else 0)
PY
done
exit $rc
