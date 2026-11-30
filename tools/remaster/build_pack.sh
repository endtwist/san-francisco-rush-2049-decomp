#!/bin/sh
# tools/remaster/build_pack.sh — build the remaster pack from YOUR OWN disc images, on your machine.
#
#   tools/remaster/build_pack.sh [--arcade CHD] [--dc DIR] [--out DIR] [--work DIR] [--resources DIR] [--jobs N] [--rematch]
#                                [--venv] [--n64-data DIR]
#
#   --arcade CHD  an arcade hard-disk image (MAME CHD; the Tournament Edition sf2049te.chd matches best).
#                 Default: sf2049-chd/sf2049te.chd at the repository root, when it is there
#   --dc DIR      a Dreamcast GD-ROM folder (.gdi + tracks), or a folder of such folders; per level the newest
#                 disc (IP.BIN date) that has it is used. Default: dc-versions/ at the repository root, when it is there
#   --out DIR     where the pack goes (default: ~/Library/Application Support/Rush2049/Pack on macOS,
#                 ${XDG_DATA_HOME:-~/.local/share}/rush2049/pack elsewhere). Never inside the repository
#   --work DIR    decoded sources, the N64 tables, match results, review sheets, the Python venv (default: OUT/../PackWork)
#   --resources DIR  the game data ./extract.sh wrote from your ROM (default Rush2049-Mac/Resources)
#   --rematch     match again even where WORK/match/<venue>.json exists
#   --venv        use WORK/venv even when a python3 with the modules exists
#   --n64-data DIR   (development) use these N64 tables (meshes/, textures/) instead of making them in WORK/n64
# At least one of --arcade / --dc (or their defaults). Needs ./extract.sh run first, chdman (MAME tools) for --arcade, and Python 3
# with numpy, Pillow, scipy and opencv-python: the first python3 that has them, else a venv this script makes in WORK/venv
# (pip install into that folder only; nothing is installed system-wide).
#
# Steps:
#   n64       tools/remaster/n64_tables.py: the N64 side, from your ROM's extracted data (the headless runner plays into every
#             venue and car and the content exporters read its memory images): WORK/n64/meshes/*.json, WORK/n64/textures/<KEY>.png
#   textures  tools/remaster/texpack: decode the arcade / Dreamcast textures (sources.py), find each N64 texture key
#             in them (texpack.py match), write OUT/textures/<KEY>.png at the source resolution plus
#             OUT/textures/aliases.json for the N64 mip tiles (texpack.py build), and the coverage table and review
#             sheets in WORK (texpack.py survey / review)
#   fonts     tools/remaster/fonts.py (--dc only): the game's font pages (menu and HUD text) redrawn at 2x from the
#             Dreamcast fonts, in the N64 page layout: OUT/textures/<KEY>.png per page, OUT/fonts.json, review sheets in
#             WORK/review/font_<FONT>.png
#   models    tools/remaster/car_models.py (--dc only): the Dreamcast car bodies with paint maps, repainted by the renderer in
#             any N64 paint: OUT/models/CAR<n>{FRAME1,HOOD,SHEEN}@paint.glb + OUT/models/textures/, OUT/models/car_paint.json
#
# Use: tools/remaster/apply_patch.sh (the renderer side, once), Rush2049-Mac/build.sh, then RUSH_PACK=OUT (Mac app, Windows app
# textures), or `defaults write Rush2049 Pack OUT` (Mac). Off unless set. View only: the game runs the same with or without it.
#
# Everything this writes is derived from your ROM and discs. It stays on your machine: never commit or share it.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
ARCADE= DC= OUT= WORK= RES= JOBS=4 REMATCH= VENV= N64=
while [ $# -gt 0 ]; do
  case "$1" in
    --arcade) ARCADE=$2; shift 2;;
    --dc) DC=$2; shift 2;;
    --out) OUT=$2; shift 2;;
    --work) WORK=$2; shift 2;;
    --resources) RES=$2; shift 2;;
    --jobs) JOBS=$2; shift 2;;
    --rematch) REMATCH=--force; shift;;
    --venv) VENV=1; shift;;
    --n64-data) N64=$2; shift 2;;
    -h|--help) sed -n '2,38p' "$0"; exit 0;;
    *) echo "unknown option $1 (--help)"; exit 2;;
  esac
done
[ -z "$ARCADE" ] && [ -f "$ROOT/sf2049-chd/sf2049te.chd" ] && ARCADE="$ROOT/sf2049-chd/sf2049te.chd"
[ -z "$DC" ] && [ -d "$ROOT/dc-versions" ] && DC="$ROOT/dc-versions"
[ -n "$ARCADE$DC" ] || { echo "error: give --arcade CHD and/or --dc DIR (your own disc images)"; exit 2; }
RES=${RES:-$ROOT/Rush2049-Mac/Resources}
[ -f "$RES/data/MANIFEST.txt" ] || { echo "error: no game data in $RES: run ./extract.sh with your ROM first"; exit 2; }
if [ -n "$ARCADE" ]; then
  command -v chdman >/dev/null 2>&1 || [ -x /opt/homebrew/bin/chdman ] || { echo "error: --arcade needs chdman (MAME tools)"; exit 2; }
fi
if [ -z "$OUT" ]; then
  if [ "$(uname)" = Darwin ]; then OUT="$HOME/Library/Application Support/Rush2049/Pack"
  else OUT="${XDG_DATA_HOME:-$HOME/.local/share}/rush2049/pack"; fi
fi
WORK=${WORK:-$(dirname "$OUT")/PackWork}
inside_repo() {   # the folder (made if needed) is the repository or under it
  mkdir -p "$1"
  case "$(cd "$1" && pwd -P)/" in "$(cd "$ROOT" && pwd -P)"/*) return 0;; esac
  return 1
}
inside_repo "$OUT" && { echo "error: --out $OUT is inside the repository; the pack is derived from your discs and must not be committed"; exit 2; }
inside_repo "$WORK" && { echo "error: --work $WORK is inside the repository; it holds data derived from your ROM and discs"; exit 2; }

# Python 3 with numpy, Pillow, scipy and opencv-python: $PY3, else the first python3 that has them, else WORK/venv
MODS='import numpy, PIL, scipy, cv2'
if [ -z "${PY3:-}" ] && [ -z "$VENV" ]; then
  for p in python3 python3.13 python3.12 python3.11 /opt/homebrew/bin/python3 /usr/local/bin/python3; do
    if command -v "$p" >/dev/null 2>&1 && "$p" -c "$MODS" 2>/dev/null; then PY3=$(command -v "$p"); break; fi
  done
fi
if [ -z "${PY3:-}" ]; then
  V="$WORK/venv"
  if ! [ -x "$V/bin/python3" ] || ! "$V/bin/python3" -c "$MODS" 2>/dev/null; then
    BASE=$(command -v python3) || { echo "error: no python3 (https://www.python.org)"; exit 2; }
    echo "[pack] python: making $V (numpy, Pillow, scipy, opencv-python-headless; nothing installed outside it)"
    "$BASE" -m venv "$V"
    "$V/bin/python3" -m pip install --quiet --upgrade pip
    "$V/bin/python3" -m pip install --quiet numpy Pillow scipy opencv-python-headless
  fi
  PY3="$V/bin/python3"
fi
echo "[pack] python: $PY3"
export RUSH_RESOURCES="$RES"

if [ -n "$N64" ]; then
  echo "[pack] n64: the tables in $N64 (--n64-data)"
  RUSH_N64_TABLES=$N64
else
  echo "[pack] n64: tables from $RES -> $WORK/n64 (made once; delete the folder to make them again)"
  "$PY3" "$HERE/n64_tables.py" --resources "$RES" --out "$WORK/n64" --jobs "$JOBS"
  RUSH_N64_TABLES="$WORK/n64"
fi
export RUSH_N64_TABLES

echo "[pack] textures: sources -> $WORK/sources"
[ -n "$ARCADE" ] && "$PY3" "$HERE/texpack/sources.py" arcade --chd "$ARCADE" --out "$WORK/sources"
[ -n "$DC" ] && "$PY3" "$HERE/texpack/sources.py" dc --discs "$DC" --out "$WORK/sources"
echo "[pack] textures: match (cached per venue in $WORK/match; --rematch to redo)"
"$PY3" "$HERE/texpack/texpack.py" match --work "$WORK" --jobs "$JOBS" $REMATCH
"$PY3" "$HERE/texpack/texpack.py" build --work "$WORK" --out "$OUT"
"$PY3" "$HERE/texpack/texpack.py" survey --work "$WORK" >/dev/null
"$PY3" "$HERE/texpack/texpack.py" review --work "$WORK" >/dev/null
if [ -n "$DC" ]; then
  echo "[pack] fonts: Dreamcast fonts in the N64 font pages -> $OUT/textures"
  "$PY3" "$HERE/fonts.py" --dc "$DC" --out "$OUT" --review "$WORK/review"
  echo "[pack] models: repaintable Dreamcast car bodies -> $OUT/models"
  "$PY3" "$HERE/car_models.py" --dc "$DC" --out "$OUT"
fi
echo "[pack] done: $OUT (coverage: $WORK/survey.md, review sheets: $WORK/review)"
echo "[pack] renderer: tools/remaster/apply_patch.sh, then Rush2049-Mac/build.sh"
echo "[pack] run: RUSH_PACK=\"$OUT\" Rush2049-Mac/.build/debug/Rush2049   (or: defaults write Rush2049 Pack \"$OUT\")"
