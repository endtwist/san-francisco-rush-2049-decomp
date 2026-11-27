#!/bin/bash
# tools/gate/pak.sh — the Controller Pak / Rumble Pak gate.
#
#   GC_BUILD_DIR=/tmp/<key> tools/gate/pak.sh
#
# 1. selftest: tools/gate/pak_selftest.c, the host libultra Controller Pak / Rumble Pak library
#    (game/boot/boot_pfs.c) called through its typed entry points, against the host accessory
#    (boot_pak.c) through the PIF model of boot_os.c: init, allocate, write / read back, find, state, free
#    blocks, directory full, delete, pull / put back from the image file, swap (NEW_PACK), broken primary
#    ID (backup copy), broken chain (osPfsChecker), every ID broken (ID_FATAL, osPfsRepairId), Rumble Pak
#    (osMotorInit, motor on / off with the 0xEB / 0x00 answers), no accessory (NOPACK);
#    then tools/gate/mpk_check.py judges the three images it leaves (independent layout check).
# 2. the game itself, booted by tools/playable/run with accessories (--pak-env, the session's #env line;
#    BOOT_PFS_TRACE counts the library calls), sessions tools/playable/scripts/pak/*.txt:
#      boot2    two paks, power-on to the MAIN MENU: osPfsInitPak 2 (= 0), osPfsFreeBlocks 2,
#               osPfsFileState 32 (the emulator's counts for the same boot), title by itself, 0 stubs
#      rumble   Rumble Pak: osPfsInitPak = 11 then osMotorInit = 0 at boot, the motor runs in the race
#      hotplug  pulls / re-inserts / Rumble Pak swaps in a race and at pause: a re-init after every insert,
#               osMotorInit = 0 after the swap to the Rumble Pak
#      ghost    a whole ghost race with a pak in controller 1 to the results (0x800000), 0 stubs
#      create   CREATE PLAYER on a fresh pak (cleanup lane C4, references/hud-and-minimap.md): the player note is created (osPfsAllocateFile 1
#               x = 0 through the note open / create 0x800A2D4C) and written; the image then holds exactly 1 note
#    Known game-code gaps (not this gate's subject) are allowed as stubs: voice_stop 0x800B438C and the pause
#    menu's RUMBLE PAK handler 0x8010BC84. Every pak image a session leaves must pass mpk_check.py.
# Logs: $GC_BUILD_DIR/gate/pak/. Exit 0 iff every step passed.
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
: "${GC_BUILD_DIR:?set GC_BUILD_DIR}"
export GC_BUILD_DIR
. "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
gc_tree_claim "$GC_BUILD_DIR"   # its objects belong to one tree (tools/refactor/tree.sh)
OUT="$GC_BUILD_DIR/gate/pak"; rm -rf "$OUT"; mkdir -p "$OUT/st"
RES="$ROOT/Rush2049-Mac/Resources"
fails=0; summary=""
ok()  { summary+="PASS  $1"$'\n'; }
bad() { summary+="FAIL  $1"$'\n'; fails=$((fails+1)); }

# the runner (builds libgamecore_ported.a and run_bin when stale)
"$ROOT/tools/playable/run" --resources "$RES" --fields 2 --name build > "$OUT/build.log" 2>&1 || { echo "FAIL  build (see $OUT/build.log)"; exit 1; }

# 1. selftest, linked like the runner (run.c -> pak_selftest.c)
CF="-O2 -g -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -Wall -Wno-unused-function $GC_RT_IFLAGS -I$GC/core -I$GC/boot -I$GC"
SRCS=$(sed -n 's/^SRCS="\(.*\)"$/\1/p' "$ROOT/tools/playable/run" | sed "s#\$GC#$GC#g; s#\$HERE/run.c#$ROOT/tools/gate/pak_selftest.c#")
if cc $CF -o "$OUT/pak_selftest" $SRCS "$GC_BUILD_DIR/ported/libgamecore_ported.a" "$GC/core/core.c" "$GC/core/test/rdram_mirror.c" "$GC/native/nat_platform.c" "$GC/native/nat_hw.c" \
      "$GC/physics/pa_flag_reset.c" "$GC/physics/pa_input_smooth.c" "$GC/physics/pa_pre_sub.c" \
      -lz -lm -lpthread 2> "$OUT/selftest_build.log"; then
  "$OUT/pak_selftest" "$OUT/st" 2>/dev/null | grep -v '^hand:' > "$OUT/selftest.log"
  last=$(tail -1 "$OUT/selftest.log")
  case "$last" in PASS*) ok "selftest: ${last#PASS }";; *) bad "selftest: $last (see $OUT/selftest.log)";; esac
  if python3 "$ROOT/tools/gate/mpk_check.py" "$OUT/st/pak_b.mpk" --expect-notes 0 > "$OUT/mpk_selftest.log" 2>&1 &&
     python3 "$ROOT/tools/gate/mpk_check.py" "$OUT/st/pak_a.mpk" --expect-notes 15 >> "$OUT/mpk_selftest.log" 2>&1 &&
     python3 "$ROOT/tools/gate/mpk_check.py" "$OUT/st/pak_c.mpk" --expect-notes 14 >> "$OUT/mpk_selftest.log" 2>&1; then
    ok "selftest images: mpk_check (A 15 notes, B empty, C 14 notes after the checker)"
  else bad "selftest images: mpk_check (see $OUT/mpk_selftest.log)"; fi
else bad "selftest build (see $OUT/selftest_build.log)"; fi

# 2. the game with accessories
run() {   # run NAME FIELDS
  local n="$1" f="$2"
  BOOT_PFS_TRACE=1 "$ROOT/tools/playable/run" --resources "$RES" --pak-env --script "$ROOT/tools/playable/scripts/pak/$n.txt" \
     --name "$n" --fields "$f" --timeout "${PLAYABLE_TIMEOUT:-900}" --pak-dump 1 "$OUT/$n.p1.mpk" --pak-dump 2 "$OUT/$n.p2.mpk" \
     > "$OUT/$n.log" 2> "$OUT/$n.err"
  grep -v '^hand:' "$OUT/$n.err" | grep '^\[pfs\]' > "$OUT/$n.pfs"
}
run boot2 2500
run rumble 6000
run hotplug 8000
run ghost 60000
run create 4000
python3 - "$OUT" > "$OUT/verdict.txt" <<'EOF'
import re, sys, os
out = sys.argv[1]
ALLOWED = {'0x800B438C', '0x8010BC84'}
def load(n):
    log = open(os.path.join(out, n + '.log')).read()
    pfs = [l for l in open(os.path.join(out, n + '.pfs')).read().split('\n') if l]
    return log, pfs
def calls(pfs, name, ret=None):
    return [l for l in pfs if (' %s(' % name) in l and (ret is None or l.endswith('= %d' % ret))]
def common(n, log):
    errs = []
    if re.search(r'^(DIED|TIMEOUT)', log, re.M): errs.append('DIED / TIMEOUT')
    if 'SESSION %s end' % n not in log: errs.append('session did not reach its end')
    stubs = set(re.findall(r'^STUB \S+ field=\d+ frames=\d+ addr=(0x[0-9A-F]+)', log, re.M)) - ALLOWED
    if stubs: errs.append('stubs %s' % ' '.join(sorted(stubs)))
    return errs
res = {}
log, pfs = load('boot2'); e = common('boot2', log)
ni, nf, ns = len(calls(pfs, 'osPfsInitPak', 0)), len(calls(pfs, 'osPfsFreeBlocks', 0)), len(calls(pfs, 'osPfsFileState'))
if (ni, nf, ns) != (2, 2, 32) or len(calls(pfs, 'osPfsInitPak')) != 2: e.append('library calls InitPak %d FreeBlocks %d FileState %d (emulator: 2 2 32)' % (ni, nf, ns))
if 'state=0x00000010' not in log: e.append('MAIN MENU (0x10) not reached')
if re.search(r'^STUB', log, re.M): e.append('stubs')
res['boot2'] = (e, 'InitPak %d, FreeBlocks %d, FileState %d, MAIN MENU' % (ni, nf, ns))
log, pfs = load('rumble'); e = common('rumble', log)
first = [l for l in pfs if 'osPfsInitPak' in l or 'osMotorInit' in l][:2]
if len(first) < 2 or not first[0].endswith('= 11') or 'osMotorInit' not in first[1] or not first[1].endswith('= 0'): e.append('boot: osPfsInitPak 11 then osMotorInit 0 expected, got %s' % first)
on = len(re.findall(r'^RUMBLE \S+ port=1 on=1', log, re.M))
if on < 1: e.append('the motor never ran')
res['rumble'] = (e, 'InitPak 11 -> osMotorInit 0, motor on %d times, __osMotorAccess %d calls' % (on, len(calls(pfs, '__osMotorAccess'))))
log, pfs = load('hotplug'); e = common('hotplug', log)
ins = len(re.findall(r'^PAKSET field=[1-9]\d* port=\d kind=(mem|rumble)', log, re.M))
inits = len(calls(pfs, 'osPfsInitPak'))
mi = len(calls(pfs, 'osMotorInit', 0))
if inits < 2 + ins: e.append('%d osPfsInitPak for 2 + %d inserts' % (inits, ins))
if mi < 1: e.append('no osMotorInit = 0 after the Rumble Pak swap')
res['hotplug'] = (e, '%d inserts, %d osPfsInitPak, %d osMotorInit = 0' % (ins, inits, mi))
log, pfs = load('ghost'); e = common('ghost', log)
if 'state=0x00800000' not in log: e.append('results (0x800000) not reached')
if re.search(r'^STUB', log, re.M): e.append('stubs')
res['ghost'] = (e, 'ghost race to the results with a pak')
log, pfs = load('create'); e = common('create', log)
na, nw = len(calls(pfs, 'osPfsAllocateFile', 0)), len(calls(pfs, 'osPfsReadWriteFile', 0))
if na != 1 or len(calls(pfs, 'osPfsAllocateFile')) != 1: e.append('osPfsAllocateFile %d (= 0: %d), 1 expected' % (len(calls(pfs, 'osPfsAllocateFile')), na))
if nw < 1: e.append('the note was never written')
if re.search(r'^STUB', log, re.M): e.append('stubs')
res['create'] = (e, 'player note created (osPfsAllocateFile 1, osPfsReadWriteFile %d)' % nw)
bad = 0
for n, (e, what) in res.items():
    print('%s  %s: %s%s' % ('FAIL' if e else 'PASS', n, what, ('; ' + '; '.join(e)) if e else ''))
    bad += bool(e)
sys.exit(1 if bad else 0)
EOF
vrc=$?
while read -r l; do case "$l" in PASS*) ok "${l#PASS  }";; FAIL*) bad "${l#FAIL  }";; esac; done < "$OUT/verdict.txt"
[ $vrc = 0 ] || [ -s "$OUT/verdict.txt" ] || bad "session verdict did not run"
if python3 "$ROOT/tools/gate/mpk_check.py" "$OUT/create.p1.mpk" --expect-notes 1 > "$OUT/mpk_create.log" 2>&1; then ok "create image: 1 note"
else bad "create image: 1 note expected (see $OUT/mpk_create.log)"; fi
imgs=$(ls "$OUT"/*.mpk 2>/dev/null)
if [ -n "$imgs" ] && python3 "$ROOT/tools/gate/mpk_check.py" $imgs > "$OUT/mpk_sessions.log" 2>&1; then ok "session images: mpk_check ($(echo $imgs | wc -w | tr -d ' ') images)"
else bad "session images: mpk_check (see $OUT/mpk_sessions.log)"; fi
printf '%s' "$summary" | tee "$OUT/summary.txt"
[ $fails = 0 ] && echo "pak gate: PASS" || echo "pak gate: FAIL ($fails)"
exit $([ $fails = 0 ] && echo 0 || echo 1)
