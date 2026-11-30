#!/bin/sh
# tools/remaster/renderhle_src.sh OUT — print the RenderHLE folder (Rush2049-Mac/Sources/RenderHLE) with the remaster renderer:
# this tree's when tools/remaster/renderer.patch is applied, else a copy in OUT/patched with the patch applied to it. The Swift
# tests of tools/remaster build against it, so they run on a clean checkout too.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
OUT=$1
SRC="$ROOT/Rush2049-Mac/Sources/RenderHLE"
if [ -f "$SRC/RHLEGlyphCells.swift" ]; then echo "$SRC"; exit 0; fi
T="$OUT/patched"
rm -rf "$T"; mkdir -p "$T/Rush2049-Mac/Sources"
cp -R "$SRC" "$T/Rush2049-Mac/Sources/"
git init -q "$T"
(cd "$T" && git apply --include='Rush2049-Mac/Sources/RenderHLE/*' "$HERE/renderer.patch")
echo "$T/Rush2049-Mac/Sources/RenderHLE"
