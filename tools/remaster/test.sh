#!/bin/sh
# tools/remaster/test.sh — every test of the remaster pack tools and of the renderer side (renderer.patch):
#   texpack/test.sh     the matcher, the screens set, the by-name matches, the Dreamcast texture decoder, the pack overlay
#   test_fonts.py, test_hud.py   the font pages and the HUD redrawn at 8x (need ./extract.sh's game data)
#   test_repaint.sh     the repaintable car bodies (car_models.py, car_paint.py, the renderer's repaint)
#   test_smoothing.sh   the round wheel and the rounded car bodies
#   Rush2049-Win/tests/run.sh   the Windows host's GLB reader, smoothing and glyph cells (when renderer.patch is applied)
# With a pack build's data the tests that need it run too: RUSH_N64_TABLES=WORK/n64 and RUSH_PACK=OUT (build_pack.sh); without
# it they skip and say so. Builds go to $GC_BUILD_DIR (default /tmp/remaster-test).
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
if [ -z "${PY3:-}" ]; then
  for p in python3 python3.13 /opt/homebrew/bin/python3.13 /opt/homebrew/bin/python3; do
    if command -v "$p" >/dev/null 2>&1 && "$p" -c 'import numpy, PIL, scipy, cv2' 2>/dev/null; then PY3=$(command -v "$p"); break; fi
  done
fi
[ -n "${PY3:-}" ] || { echo "error: no python3 with numpy, Pillow, scipy and opencv-python (set PY3)"; exit 2; }
export PY3
B=${GC_BUILD_DIR:-/tmp/remaster-test}
echo "== texpack/test.sh"; GC_BUILD_DIR="$B/texpack" "$HERE/texpack/test.sh"
echo "== test_fonts.py"; "$PY3" "$HERE/test_fonts.py"
echo "== test_hud.py"; "$PY3" "$HERE/test_hud.py"
echo "== test_repaint.sh"; GC_BUILD_DIR="$B/repaint" "$HERE/test_repaint.sh"
echo "== test_smoothing.sh"; GC_BUILD_DIR="$B/smoothing" "$HERE/test_smoothing.sh"
if [ -x "$ROOT/Rush2049-Win/tests/run.sh" ]; then
  echo "== Rush2049-Win/tests/run.sh"; TMPDIR="$B" "$ROOT/Rush2049-Win/tests/run.sh"
else
  echo "== Rush2049-Win/tests/run.sh: skipped (renderer.patch not applied)"
fi
echo "remaster tests: ok"
