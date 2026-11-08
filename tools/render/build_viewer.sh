#!/bin/sh
# Build the offscreen Metal render tool from the RenderHLE sources (the same
# files SwiftPM compiles into the app target).
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
OUT=${GC_BUILD_DIR:-/tmp/render-build}
mkdir -p "$OUT"
swiftc -O -swift-version 5 -o "$OUT/rhle_render" "$ROOT"/Rush2049-Mac/Sources/RenderHLE/*.swift "$HERE/rhle_render/main.swift" \
    -framework Metal -framework CoreGraphics -framework ImageIO
echo "built $OUT/rhle_render"
