#!/bin/bash
# tools/gate/no_rom.sh — the standalone gate of references/rom-and-resources.md (: at run time no
# ROM file and no RAM snapshots, only the decomp + the single resources folder).
#
#   GC_BUILD_DIR=/tmp/<key>-build6 tools/gate/no_rom.sh [--strict] [--no-app]
#
# Every run below happens inside a macOS sandbox (sandbox-exec) that DENIES reading any
# ROM image (*.z64 / *.n64 / *.v64 / *.u27 anywhere), the ROM-derived dev folders
# (dumps/, sf2049-*, dc-versions/, harness/, /tmp/m64ctl) and Rush2049-Mac/Resources/start
# (the RAM snapshots). Nothing is renamed, so parallel lanes are not disturbed. Each run
# writes the cartridge access log (RUSH_CARTLOG, game/core) and runs with the code
# guard (RUSH_GUARD_CODE=1: code pages of the RDRAM mirror are PROT_NONE).
#
#  0. sandbox canary: reading the ROM / a snapshot inside the sandbox must fail;
#     resources folder: v2 manifest, no code images (no boot.bin / code_*.bin), every
#     shipped file present with its sha1;
#  1. static scan: no game C reads a constant address inside a code range
#     (tools/standalone/scan_code_reads.py); loader closure: every id of the game's
#     resource table and every code image resolves to a manifest entry
#     (tools/standalone/closure.py, reads only the shipped data sections);
#  2. tools/playable/run --modes on Rush2049-Mac/Resources: boot gate vs the recorded start
#     (dumps/romfree/modes_table_start.txt): title 0 own stubs and frames >= start, every
#     mode frames-before-first-stub >= start, race / stunt / battle reach SELECT TRACK (0x80);
#     2b: tools/playable/modes_verdict.py: no DIED / TIMEOUT, race-mode scripts reach 0x200000
#     (exceptions only as listed in tools/playable/known_issues.txt);
#  3. app self-tests (physics walls interp framesync hleinterp audio; the app is built
#     outside the sandbox first by tools/gate/app_selftest.sh's build steps): run with
#     Resources/start hidden. A self-test that fails only because it needs a start
#     snapshot is BLOCKED (the snapshot-free lane, references/rom-and-resources.md), not a ROM read; --strict
#     makes BLOCKED a failure. 3b: the same self-tests with the snapshots readable (ROM
#     still denied) must PASS: the app itself never needs the ROM. The ROM-oracle steps
#     (main_thread_oracle) are development tools by definition and are not run here;
#  4. the access logs: zero ROM-OPEN / ROM-LOAD / ROM-IMAGE lines, zero misses
#     (pi-MISSING / pi-CODE), zero CODE-GUARD stops; every access served by a named file.
# Logs: $GC_BUILD_DIR/gate/no_rom/. Exit 0 iff steps 0-2 and 4 pass (and 3 has no FAIL).
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
. "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
APP="$ROOT/Rush2049-Mac"
RES="$APP/Resources"
: "${GC_BUILD_DIR:?set GC_BUILD_DIR (e.g. /tmp/<key>-build6)}"
export GC_BUILD_DIR
gc_tree_claim "$GC_BUILD_DIR"   # its objects belong to one tree (tools/refactor/tree.sh)
unset GC_ROM RUSH_RESOURCES
LOG="$GC_BUILD_DIR/gate/no_rom"; rm -rf "$LOG"; mkdir -p "$LOG"
STRICT=0; NOAPP=0
for a in "$@"; do case "$a" in --strict) STRICT=1;; --no-app) NOAPP=1;; esac; done
fails=0; summary=""
ok()   { summary+="PASS  $1"$'\n'; }
bad()  { summary+="FAIL  $1"$'\n'; fails=$((fails+1)); }
note() { summary+="$1"$'\n'; }

SB="$LOG/no_rom.sb"
cat > "$SB" <<EOF
(version 1)
(allow default)
(deny file-read*
  (regex #"\\.([zZ]64|[nN]64|[vV]64|u27)\$")
  (subpath "$ROOT/dumps") (subpath "$ROOT/sf2049-z64") (subpath "$ROOT/sf2049-chd")
  (subpath "$ROOT/dc-versions") (subpath "$ROOT/harness") (subpath "/tmp/m64ctl")
  (subpath "$RES/start"))
EOF
# NB: call as "sbx env VAR=x cmd" -- under sh (POSIX mode) "VAR=x sbx cmd" leaves VAR set after the function returns.
sbx() { sandbox-exec -f "$SB" "$@"; }

# ---- 0. canary + resources folder ------------------------------------------------
ROMF="$ROOT/San Francisco Rush 2049 (USA).z64"
if [ -f "$ROMF" ] && sbx head -c 4 "$ROMF" >/dev/null 2>&1; then bad "sandbox canary: the ROM is readable inside the sandbox"
elif ls "$RES/start" >/dev/null 2>&1 && sbx ls "$RES/start" >/dev/null 2>&1; then bad "sandbox canary: Resources/start is readable inside the sandbox"
else ok "sandbox canary: ROM images, dumps and Resources/start unreadable inside the sandbox"; fi
M="$RES/data/MANIFEST.txt"
if ! head -1 "$M" 2>/dev/null | grep -q '^# rush2049-resources v2'; then
  bad "resources folder: $M is not a v2 manifest (python3 tools/standalone/extract.py $RES)"
else
  stale=$(cd "$RES/data" && ls boot.bin code_*.bin [0-9][0-9][0-9].bin 2>/dev/null | head -3)
  chk=$(cd "$RES/data" && awk -F'\t' '!/^#/ && $1 != "-" {print $6"  "$1}' MANIFEST.txt | shasum -c --quiet 2>&1 | head -3)
  nf=$(awk -F'\t' '!/^#/ && $1 != "-"' "$M" | wc -l | tr -d ' ')
  nc=$(awk -F'\t' '!/^#/ && ($4 == "text" || $4 == "ucode") && $1 != "-"' "$M" | wc -l | tr -d ' ')
  if [ -n "$stale" ]; then bad "resources folder: pre-074 code images present ($stale)"
  elif [ -n "$chk" ]; then bad "resources folder: sha1 mismatch / missing file: $chk"
  elif [ "$nc" != 0 ]; then bad "resources folder: $nc code sections are shipped"
  # references/race-rules.md: shipped data files vs the function inventory's code ranges (not file names)
  elif ! cs=$(python3 "$ROOT/tools/standalone/check_shipped_code.py" "$RES" 2>&1); then bad "resources folder: code inside shipped data: $(echo "$cs" | head -3 | tr '\n' ' ')"
  else ok "resources folder: v2 manifest, $nf named files, sha1 verified, no code shipped ($(echo "$cs" | tail -1 | cut -d: -f2-))"; fi
fi

# ---- 1. static scan ---------------------------------------------------------------
if python3 "$ROOT/tools/standalone/scan_code_reads.py" --manifest "$M" > "$LOG/scan_code_reads.txt" 2>&1; then
  ok "static scan: $(tail -1 "$LOG/scan_code_reads.txt" | cut -d: -f2-)"
else bad "static scan: $(tail -1 "$LOG/scan_code_reads.txt") (see $LOG/scan_code_reads.txt)"; fi

if sbx python3 "$ROOT/tools/standalone/closure.py" "$RES" > "$LOG/closure.txt" 2>&1; then
  ok "loader closure (sandboxed): $(tail -1 "$LOG/closure.txt" | cut -d: -f2-) ($(head -1 "$LOG/closure.txt" | cut -d: -f2 | cut -c1-60))"
else bad "loader closure: $(tail -1 "$LOG/closure.txt") (see $LOG/closure.txt)"; fi

# ---- 2. boot gate, sandboxed ------------------------------------------------------
# build outside (compilers), run inside
make -s -C "$GC_PROD" lib GC_BUILD_DIR="$GC_BUILD_DIR" >/dev/null 2>"$LOG/build_ported.txt"
sbx env RUSH_CARTLOG="$LOG/cart_modes.log" RUSH_GUARD_CODE=1 "$ROOT/tools/playable/run" --resources "$RES" --modes > "$LOG/modes_table.txt" 2>"$LOG/modes.err"
cp -r "$GC_BUILD_DIR/playable/modes" "$LOG/modes_logs" 2>/dev/null
if python3 - "$ROOT/dumps/romfree/modes_table_start.txt" "$LOG/modes_table.txt" > "$LOG/boot_gate.txt" 2>&1 <<'PY'
import sys
def tab(p):
    t = {}
    for ln in open(p):
        c = ln.split()
        if len(c) >= 9 and c[0] != 'mode':
            t[c[0]] = c
    return t
a, b = tab(sys.argv[1]), tab(sys.argv[2])
bad = []
for m, s in sorted(a.items()):
    n = b.get(m)
    if not n:
        bad.append('%s: missing' % m); continue
    try:
        fs, fn = int(s[2]), int(n[2])
    except ValueError:
        bad.append('%s: frames %s (start %s)' % (m, n[2], s[2])); continue
    if fn < fs: bad.append('%s: frames before first own stub %d < start %d' % (m, fn, fs))
    if m == 'title' and n[5] != '0': bad.append('title: %s own stubs' % n[5])
    if m in ('race', 'stunt', 'battle') and '>80' not in n[-1]: bad.append('%s: SELECT TRACK (0x80) not reached (%s)' % (m, n[-1]))
    print('%-12s start %5d  now %5d  %s' % (m, fs, fn, n[-1]))
print('\n'.join(bad) if bad else 'boot gate: no regression')
sys.exit(1 if bad else 0)
PY
then ok "boot gate (sandboxed, code guard on): $(tail -1 "$LOG/boot_gate.txt"); title $(awk '$1=="title"{print $3" frames / "$6" own stubs"}' "$LOG/modes_table.txt")"
else bad "boot gate: $(grep -v '^[a-z_]* *start' "$LOG/boot_gate.txt" | tr '\n' ';')"; fi
# 2b. the --modes verdict: DIED / TIMEOUT, or a race-mode script not reaching the
# first race frame 0x200000, fails unless listed in tools/playable/known_issues.txt
if python3 "$ROOT/tools/playable/modes_verdict.py" "$LOG/modes_table.txt" > "$LOG/modes_verdict.txt" 2>&1
then ok "modes verdict: $(tail -1 "$LOG/modes_verdict.txt") ($(grep -c '^KNOWN' "$LOG/modes_verdict.txt") known: $(grep '^KNOWN' "$LOG/modes_verdict.txt" | awk '{print $2"/"$3}' | tr '\n' ' '))"
else bad "modes verdict: $(grep '^FAIL' "$LOG/modes_verdict.txt" | tr -s ' ' | tr '\n' ';')"; fi

# ---- 3. app self-tests, sandboxed, Resources/start hidden -------------------------
if [ $NOAPP = 0 ]; then
  if "$APP/scripts/build_gamecore.sh" > "$LOG/build_gamecore.txt" 2>&1 && (cd "$APP" && swift build) > "$LOG/swift_build.txt" 2>&1; then
    BIN="$APP/.build/debug/Rush2049"
    blocked=0
    for t in physics walls interp framesync hleinterp audio; do
      sbx env RUSH_CARTLOG="$LOG/cart_app.log" RUSH_SELFTEST=$t RUSH_SELFTEST_OUT="$LOG/selftest_$t.out" "$BIN" > "$LOG/selftest_$t.txt" 2>&1
      rc=$?; last=$(grep -v '^\s*$' "$LOG/selftest_$t.txt" | tail -1 | cut -c1-140)
      if [ $rc = 0 ]; then ok "app RUSH_SELFTEST=$t (no ROM, no snapshots): $last"
      elif grep -qiE 'snap_|Resources/start|start image|snapshot' "$LOG/selftest_$t.txt"; then
        blocked=$((blocked+1))
        if [ $STRICT = 1 ]; then bad "app RUSH_SELFTEST=$t BLOCKED: needs a start snapshot: $last"
        else note "BLOCK app RUSH_SELFTEST=$t: needs a start snapshot (snapshot-free lane, references/rom-and-resources.md): $last"; fi
      else bad "app RUSH_SELFTEST=$t (exit $rc): $last"; fi
    done
    # 3b. the same self-tests with the start snapshots readable (ROM still denied): the app
    # itself, venues included (MusyX sample streaming in races), reads no ROM image
    SB2="$LOG/no_rom_start_visible.sb"
    grep -v 'Resources/start' "$SB" | sed 's|(subpath "/tmp/m64ctl")|(subpath "/tmp/m64ctl"))|' > "$SB2"
    for t in physics walls interp framesync hleinterp audio; do
      RUSH_CARTLOG="$LOG/cart_app_start.log" RUSH_SELFTEST=$t RUSH_SELFTEST_OUT="$LOG/selftest_${t}_start.out" sandbox-exec -f "$SB2" "$BIN" > "$LOG/selftest_${t}_start.txt" 2>&1
      rc=$?; last=$(grep -v '^\s*$' "$LOG/selftest_${t}_start.txt" | tail -1 | cut -c1-140)
      if [ $rc = 0 ]; then ok "app RUSH_SELFTEST=$t (no ROM, start snapshots readable): $last"
      else bad "app RUSH_SELFTEST=$t (no ROM, start snapshots readable; exit $rc): $last"; fi
    done
  else bad "app build (outside the sandbox): see $LOG/build_gamecore.txt / swift_build.txt"; fi
  note "SKIP  main_thread_oracle / walls_rom (ROM-vs-C oracles: development tools, need the ROM by definition)"
fi

# ---- 4. access logs ---------------------------------------------------------------
cat "$LOG"/cart_*.log > "$LOG/cart_all.log" 2>/dev/null
romr=$(grep -cE '^(ROM-OPEN|ROM-LOAD|ROM-IMAGE)' "$LOG/cart_all.log")
miss=$(grep -cE '^(pi-MISSING|pi-CODE)' "$LOG/cart_all.log")
guard=$(grep -c '^CODE-GUARD' "$LOG/cart_all.log")
sumbad=$(grep '^# summary' "$LOG/cart_all.log" | grep -vc 'rom_image_reads=0$')
nacc=$(grep -vc '^#' "$LOG/cart_all.log")
awk -F'\t' '!/^#/ {k[$1" served_by="($5 ~ /^res\// ? "res/*" : $5 ~ /^code\// ? $5 : $5)]++} END {for (x in k) print k[x], x}' "$LOG/cart_all.log" | sort -rn > "$LOG/cart_summary.txt"
if [ "$romr" = 0 ] && [ "$miss" = 0 ] && [ "$guard" = 0 ] && [ "$sumbad" = 0 ] && [ "$nacc" -gt 0 ]; then
  ok "access logs: $nacc cartridge accesses, all served by named resource files; 0 ROM-image opens/reads, 0 misses, 0 code-guard stops"
else bad "access logs: ROM opens/reads $romr, misses $miss, code-guard stops $guard, bad summaries $sumbad (accesses $nacc; $LOG/cart_all.log)"; fi

printf '\n%s' "$summary"
if [ $fails = 0 ]; then echo "no_rom: PASS (logs $LOG)"; exit 0; fi
echo "no_rom: $fails step(s) FAILED (logs $LOG)"; exit 1
