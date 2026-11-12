#!/bin/bash
# tools/sbs/sbs.sh — side-by-side run of the emulator (ROM) and the runner (tools/playable, the game's
# own boot) on the same controller input, compared frame by frame (docs/081). DEVELOPMENT ONLY.
#
#   sbs.sh run SESSION [OUT]          record SESSION (tools/sbs/sessions/SESSION.txt, or a path) in the
#                                     emulator, replay its input log in the runner (timing-synced),
#                                     compare the per-frame hashes -> OUT/report.txt (RESULT line)
#   sbs.sh dump OUT N[,M..]           re-run both sides of OUT dumping frames N.. and diff them
#                                     -> OUT/diff_N.txt (unexpected ranges)
#   sbs.sh watch OUT LO HI FROM TO    re-run both sides with a write watch on [LO,HI) during sbs frames
#                                     FROM..TO -> OUT/emu/watch.txt, OUT/run/watch.txt + OUT/watch_N.txt
#                                     (the writers by ROM function on both sides: tools/sbs/attribute.py)
# env: SBS_FRAMES (stop after that sbs frame; default: the session's end), GC_BUILD_DIR (default
# /tmp/sbs-build), SBS_DIR (emulator, default /tmp/m64-sbs; built by tools/sbs/emu/build.sh),
# ROM (default the repo's z64), RUSH_RESOURCES (default Rush2049-Mac/Resources), SBS_SLOT=1: run the
# emulator through tools/harvest/slot.sh (shared CPU limit); SBS_SLOT_RUNNER=1: the runner too (it is
# one single-threaded process of a few minutes; batch 12 made it optional, docs/089 sec. 6).
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
export GC_BUILD_DIR="${GC_BUILD_DIR:-/tmp/sbs-build}"
SBS_DIR="${SBS_DIR:-/tmp/m64-sbs}"; export SBS_DIR
ROM="${ROM:-$ROOT/San Francisco Rush 2049 (USA).z64}"
RES="${RUSH_RESOURCES:-$ROOT/Rush2049-Mac/Resources}"
MASK="$HERE/expected.txt"
# traced words (frames.txt columns 5..): game state request, frame counter, RNG seed, dt, VI tick (SBS_TRACE adds more)
TRACE="801174B8,8011735C,8002EB94,8002EB64${SBS_TRACE:+,$SBS_TRACE}"
SLOT=""; [ "${SBS_SLOT:-0}" = 1 ] && SLOT="$ROOT/tools/harvest/slot.sh"
RSLOT=""; [ "${SBS_SLOT_RUNNER:-0}" = 1 ] && RSLOT="$ROOT/tools/harvest/slot.sh"
[ -f "$ROM" ] || { echo "SKIP: no ROM ($ROM)"; exit 2; }
# (re)build when missing or older than its sources (batch 12 added sync entries: an old copy gives a weaker sync)
{ [ -x "$SBS_DIR/m64sbs" ] && [ "$SBS_DIR/m64sbs" -nt "$HERE/emu/m64sbs.c" ] && [ "$SBS_DIR/m64sbs" -nt "$HERE/emu/sbshook.c" ]; } || { "$HERE/emu/build.sh" || exit $?; }
python3 "$HERE/gen_expected.py" >/dev/null

emu() {  # emu OUTDIR SCRIPT [env...]
  local o="$1" s="$2"; shift 2
  mkdir -p "$o"
  env SBS_MASK="$MASK" ${SBS_FRAMES:+SBS_FRAMES=$SBS_FRAMES} SBS_TRACE="$TRACE" "$@" $SLOT timeout 1800 "$SBS_DIR/m64sbs" "$ROM" "$s" "$o" > "$o/stdout.txt" 2>&1
}
runner() {  # runner OUTDIR INPUT SYNC LASTFRAME [args...]
  local o="$1" in="$2" sy="$3" last="$4"; shift 4
  mkdir -p "$o"
  PLAYABLE_TIMEOUT=1800 $RSLOT timeout 1900 "$ROOT/tools/playable/run" --resources "$RES" --name sbs --fields 1000000 \
     --sbs-out "$o" --sbs-input-vi "$in" --sbs-sync "$sy" --sbs-mask "$MASK" --sbs-frames "$last" --sbs-trace "$TRACE" "$@" > "$o/stdout.txt" 2>&1
  grep -qE '^(SUMMARY|DIED|TIMEOUT)' "$o/stdout.txt" || { echo "FAIL: runner did not run ($o/stdout.txt):"; grep -v '^hand:' "$o/stdout.txt" | head -20; exit 1; }
}
session_path() { case "$1" in */*) echo "$1";; *) echo "$HERE/sessions/$1.txt";; esac; }
last_frame() { tail -1 "$1/frames.txt" | awk '{print $1}'; }

cmd="${1:-}"; shift || true
case "$cmd" in
run)
  S="$(session_path "$1")"; N="$(basename "$S" .txt)"; OUT="${2:-$ROOT/dumps/sbs/$N}"
  mkdir -p "$OUT"; echo "$S" > "$OUT/session"
  t0=$(date +%s)
  emu "$OUT/emu" "$S" || { echo "FAIL: emulator ($OUT/emu/stdout.txt)"; exit 1; }
  L=$(last_frame "$OUT/emu")
  t1=$(date +%s)
  runner "$OUT/run" "$OUT/emu/input_vi.txt" "$OUT/emu/sync.txt" "$L"
  t2=$(date +%s)
  python3 "$HERE/compare.py" hashes "$OUT/emu" "$OUT/run" --show 12 > "$OUT/report.txt"
  rc=$?
  { echo "session $N: emulator ${L} frames $((t1 - t0)) s, runner $((t2 - t1)) s"
    grep -E '^(DIED|TIMEOUT|SUMMARY)' "$OUT/run/stdout.txt" | sed 's/^/runner: /'
    grep -c '^LATE' "$OUT/run/frames.txt" | sed 's/^/runner LATE sync points: /'
    grep -m1 '^SYNCLOST' "$OUT/run/frames.txt" | sed 's/^/runner: /'
    grep '^SYNCSTATS' "$OUT/run/frames.txt" | sed 's/^/runner: /'; } >> "$OUT/report.txt"
  cat "$OUT/report.txt"
  exit $rc;;
dump)
  OUT="$1"; LIST="$2"; S="$(cat "$OUT/session")"
  last=$(echo "$LIST" | tr ',-' '\n\n' | sort -n | tail -1)
  SBS_FRAMES=$last emu "$OUT/emu_d" "$S" SBS_DUMP="$LIST"
  runner "$OUT/run_d" "$OUT/emu/input_vi.txt" "$OUT/emu/sync.txt" "$last" --sbs-dump "$LIST"
  for n in $(echo "$LIST" | tr ',' ' '); do
    case "$n" in *-*) continue;; esac
    python3 "$HERE/compare.py" dumps "$OUT/emu_d/d_$n.bin" "$OUT/run_d/d_$n.bin" --mask "$MASK" --limit 400 --frame "$n" > "$OUT/diff_$n.txt"
    echo "frame $n: $(tail -1 "$OUT/diff_$n.txt")  ($OUT/diff_$n.txt)"
  done;;
watch)
  OUT="$1"; LO="$2"; HI="$3"; FROM="$4"; TO="$5"; S="$(cat "$OUT/session")"
  SBS_FRAMES=$((TO + 1)) emu "$OUT/emu_w" "$S" SBS_WATCH="$LO $HI $FROM $TO"
  runner "$OUT/run_w" "$OUT/emu/input_vi.txt" "$OUT/emu/sync.txt" $((TO + 1)) --sbs-watch "$LO" "$HI" "$FROM" "$TO"
  python3 "$HERE/attribute.py" "$OUT/emu_w/watch.txt" "$OUT/run_w/watch.txt" "$GC_BUILD_DIR/playable/run_bin" | tee "$OUT/watch_${LO}_${FROM}.txt";;
*) sed -n '2,20p' "$0"; exit 2;;
esac
