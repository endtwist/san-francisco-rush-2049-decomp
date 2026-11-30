#!/bin/sh
# tools/remaster/test_smoothing.sh: the high-quality round wheel and rounded car bodies. Python tests of the scripts that write their
# data (smooth_wheel.py, smooth_bodies.py; on the real bodies with RUSH_N64_TABLES, against the pack's files with RUSH_PACK), then
# the renderer side (test/smoothing/main.swift) on a pack's models/ folder (RUSH_PACK; build_pack.sh writes it).
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${GC_BUILD_DIR:-/tmp/smoothing-test}
mkdir -p "$OUT"
python3 "$HERE/test_smooth_wheel.py"
python3 "$HERE/test_smooth_bodies.py"
if [ -z "${RUSH_PACK:-}" ] || [ ! -f "$RUSH_PACK/models/WHEELWHEEL1_LOD_LOD0.glb" ]; then
  echo "test_smoothing: renderer side skipped: no RUSH_PACK with models/WHEELWHEEL1_LOD_LOD0.glb (build_pack.sh makes it)"
  exit 0
fi
SRC=$("$HERE/renderhle_src.sh" "$OUT")   # the renderer with tools/remaster/renderer.patch
swiftc -O -swift-version 5 -o "$OUT/smoothing" "$SRC"/*.swift "$HERE/test/smoothing/main.swift" \
    -framework Metal -framework CoreGraphics -framework ImageIO 2>/dev/null
"$OUT/smoothing" "$RUSH_PACK"
