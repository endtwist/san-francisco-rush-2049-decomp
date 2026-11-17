#!/bin/bash
# tools/gate/shipped.sh — shipped-port audit gate (docs/126).
#
# Every live function the coverage report counts as done (tools/coverage/data/levels.tsv: V3 / NOMUT / NOOUT /
# EMPTY / REPLACED) must have its credited code run in production. This script asks the production programs
# themselves what they dispatch, then compares:
#   1. tools/playable/run --list-ports   the headless runner (the apps' boot path: boot_run -> boot_install)
#   2. tools/gate/standalone_app.sh --list-ports   the Mac app's GameCoreBridge (gcb_init + boot_install,
#                                                    RUSH_BOOT=1 as GameCore.swift sets it); skip with --no-app
#   3. tools/coverage/shipped.py   -> tools/coverage/data/shipped.tsv (findings) + shipped_ports.tsv (the table)
# Exit 0 when every finding is REVIEWED_* (tools/coverage/data/shipped_review.tsv), else 1.
#
#   tools/gate/shipped.sh [--no-app] [--resources DIR] [--levels FILE]
# Build dirs: $GC_BUILD_DIR (default /tmp/shipped-build) for the runner, $GC_BUILD_DIR-app for the app library.
# Resources: --resources, $RUSH_RESOURCES, else $GC_BUILD_DIR/resources (tools/playable/run makes it once).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
. "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
export GC_BUILD_DIR="${GC_BUILD_DIR:-$(gc_tree_default /tmp/shipped-build)}"
APP=1; RES="${RUSH_RESOURCES:-}"; LEVELS=()
while [ $# -gt 0 ]; do
  case "$1" in
    --no-app) APP=0; shift;;
    --resources) RES="$2"; shift 2;;
    --levels) LEVELS=(--levels "$2"); shift 2;;
    *) echo "shipped.sh: unknown argument $1" >&2; exit 2;;
  esac
done
OUT="$GC_BUILD_DIR/shipped"; mkdir -p "$OUT"
RARGS=(); [ -n "$RES" ] && RARGS=(--resources "$RES")
# the runner: 60 fields is enough (boot_install has run; the table is listed after the run ends)
"$ROOT/tools/playable/run" "${RARGS[@]}" --fields 60 --name shipped --list-ports "$OUT/ports_run.tsv" >"$OUT/run.log" 2>"$OUT/run.err" \
  || { tail -20 "$OUT/run.err"; echo "shipped.sh: runner failed" >&2; exit 1; }
grep '^LISTPORTS' "$OUT/run.log"
PORTS=(--ports "run=$OUT/ports_run.tsv")
if [ $APP = 1 ]; then
  GC_BUILD_DIR="$GC_BUILD_DIR-app" "$HERE/standalone_app.sh" --list-ports "$OUT/ports_app.tsv" >"$OUT/app.log" 2>"$OUT/app.err" \
    || { tail -20 "$OUT/app.err"; echo "shipped.sh: standalone_app failed" >&2; exit 1; }
  grep '^LISTPORTS' "$OUT/app.log"
  PORTS+=(--ports "app=$OUT/ports_app.tsv")
fi
exec python3 "$ROOT/tools/coverage/shipped.py" "${PORTS[@]}" "${LEVELS[@]}"
