#!/bin/bash
# Stunt arenas + obstacle course content validation (docs/053). Runs from any
# cwd; exit 0 only if every executed check passes. Dump/Rice-backed checks SKIP
# when the dumps/ archive (dumps/m64-stunt, dumps/content) is absent. Needs numpy+PIL (/opt/homebrew/bin/python3.13).
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
PY=/opt/homebrew/bin/python3.13
if ! [ -x "$PY" ] || ! "$PY" -c 'import numpy, PIL' 2>/dev/null; then
  echo "FAIL: $PY with numpy+PIL is required"; exit 1
fi
"$PY" "$HERE/test_stunt.py" "$@"; rc=$?
echo "--- GLB read-back vs JSON render, game camera (glb_compare.py)"
"$PY" "$HERE/glb_compare.py" || rc=1
echo "--- ROM provenance: vertex records + texel blocks of every export in the inflated ROM level stream"
if [ -f "$HERE/../../dumps/m64-stunt/stunt1_t08.bin" ]; then
  python3 "$HERE/rom_provenance.py" --json "$HERE/fixtures/rom_provenance.json" | cut -c1-200
  [ "${PIPESTATUS[0]}" = 0 ] || { echo "FAIL: ROM provenance"; rc=1; }
else
  echo "SKIP: RDRAM dumps missing (ROM provenance)"
fi
exit $rc
