#!/bin/bash
# Content pipeline validation. Runs from any cwd; exit 0 only if
# every executed check passes. Dump/Rice-backed checks SKIP when absent.
# references/display-lists-and-textures.md: TMEM texture model, per-tile keys, frame replay vs emulator.
# The GLB-vs-JSON pixel diff needs numpy+PIL (/opt/homebrew/bin/python3.13).
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
python3 "$HERE/test_content.py" "$@"; rc=$?
PY=/opt/homebrew/bin/python3.13
if [ -x "$PY" ] && "$PY" -c 'import numpy, PIL' 2>/dev/null; then
  echo "--- GLB read-back vs JSON render, same camera (glb_compare.py)"
  "$PY" "$HERE/glb_compare.py" || rc=1
  echo "--- per-object render vs emulator, TMEM vs legacy texture model (test_frames.py, references/display-lists-and-textures.md)"
  "$PY" "$HERE/test_frames.py" || rc=1
else
  echo "SKIP: GLB pixel diff ($PY with numpy+PIL not available)"
fi
exit $rc
