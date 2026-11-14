#!/bin/bash
# tools/playable/playthru_gate.sh — the playthrough gate (docs/095): plays past the start of the race.
#
#   GC_BUILD_DIR=/tmp/<key> tools/playable/playthru_gate.sh [--resources DIR] [NAME ...]
#
# Runs every session script tools/playable/scripts/playthru/*.txt (or only the NAMEs given) in the headless
# runner (tools/playable/run, session language of tools/coverage/emu/m64cov.c: frame-exact presses, waitstate,
# the closed-loop autopilot "auto"), from power-on with pad input only (no Controller Pak):
#   race_end   1P SINGLE RACE to the finish (3 laps on the autopilot), ENTER YOUR NAME, BEST LAPS, GAME OVER
#              menu (LAP TIMES), RACE AGAIN, pause -> QUIT -> ARE YOU SURE -> GAME OVER -> QUIT -> front end
#   totals     MAIN MENU -> RECORDS -> TOTALS walked over every TRACK x STATS value
#   circuit    1P CIRCUIT: circuit select -> first race to the finish -> circuit results
#   ghost      1P GHOST RACE to the finish (ghost recording, SAVE GHOST prompt), race again against the ghost
#   stunt      1P STUNT: wings / ramps, pause walk, to the time limit and the stunt results
#   battle2p   2P BATTLE to the end, pause walk, pause -> QUIT
# (copied from the emulator sessions of the same names in tools/coverage/sessions, see each script's header).
# Per script: one table row (stubs, first stub, final state, wait timeouts, end). FAIL when a run
#   - hits ANY stub (an unported function reached: "STUB" lines, the own-stub list of run.c), or
#   - DIED / TIMEOUT (the machine stopped), or a scripted wait timed out (the screen the script expects never
#     came: the playthrough did not get where it claims), or the session never reached its end.
# Logs: $GC_BUILD_DIR/playable/playthru/<name>.{log,err}, table .../table.txt. Exit 0 iff every row PASSes.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
: "${GC_BUILD_DIR:?set GC_BUILD_DIR}"
OUT="$GC_BUILD_DIR/playable/playthru"; mkdir -p "$OUT"
RES=(); NAMES=()
while [ $# -gt 0 ]; do
  case "$1" in --resources) RES=(--resources "$2"); shift 2;; *) NAMES+=("$1"); shift;; esac
done
[ ${#NAMES[@]} -gt 0 ] || for s in "$HERE"/scripts/playthru/*.txt; do NAMES+=("$(basename "$s" .txt)"); done
fails=0
printf '%-10s %-6s %-5s %-24s %-26s %-6s %-5s %s\n' script verdict stubs first_stub final waits end stub_list | tee "$OUT/table.txt"
for n in "${NAMES[@]}"; do
  s="$HERE/scripts/playthru/$n.txt"
  F=$(grep -oE '^#\s*fields\s+[0-9]+' "$s" | grep -oE '[0-9]+' || echo 40000)
  "$HERE/run" ${RES[@]+"${RES[@]}"} --script "$s" --name "$n" --fields "$F" --timeout "${PLAYTHRU_TIMEOUT:-1800}" > "$OUT/$n.log" 2> "$OUT/$n.err"
  L=$(grep -E '^(SUMMARY|DIED|TIMEOUT)' "$OUT/$n.log" | tail -1)
  ns=$(grep -c '^STUB' "$OUT/$n.log")
  fst=$(grep -m1 '^STUB' "$OUT/$n.log" | grep -oE 'addr=[^ ]+ label=[^ ]+' | sed 's/addr=//; s/ label=/:/')
  sl=$(grep '^STUB' "$OUT/$n.log" | grep -oE 'addr=0x[0-9A-Fa-f]+' | cut -d= -f2 | sort -u | tr '\n' ',' | sed 's/,$//')
  st=$(echo "$L" | grep -oE ' state=[^ ]+' | head -1 | cut -d= -f2)
  case "$L" in DIED*) st="$st(DIED)";; TIMEOUT*) st="$st(TIMEOUT)";; "") st="?(no-summary)";; esac
  wt=$(grep -c '^WAIT .* TIMEOUT ' "$OUT/$n.log")
  en=no; grep -q '^SESSION .* end ' "$OUT/$n.log" && en=yes
  v=PASS
  if [ "$ns" != 0 ] || [ "$wt" != 0 ] || [ $en = no ]; then v=FAIL; fi
  case "$st" in *DIED*|*TIMEOUT*|\?*) v=FAIL;; esac
  [ $v = FAIL ] && fails=$((fails+1))
  printf '%-10s %-6s %-5s %-24s %-26s %-6s %-5s %s\n' "$n" "$v" "$ns" "${fst:--}" "$st" "$wt" "$en" "${sl:--}" | tee -a "$OUT/table.txt"
done
echo "playthrough gate: $([ $fails = 0 ] && echo PASS || echo "FAIL ($fails of ${#NAMES[@]} scripts)")" | tee -a "$OUT/table.txt"
[ $fails = 0 ]
