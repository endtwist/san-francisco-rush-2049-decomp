#!/bin/bash
# tools/loaders/test_standalone.sh -- the native loaders alone (no emulated memory): strict build, ASan + UBSan,
# every resource file of the resources folder. See test_standalone.c.
#   tools/loaders/test_standalone.sh [RESOURCES_DIR]
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
OUT="${NL_TEST_DIR:-$(mktemp -d /tmp/nl-standalone.XXXXXX)}"
mkdir -p "$OUT"
cc -std=c11 -I "$ROOT/game" -O1 -g -Wall -Wextra -Wno-unused-parameter -Werror -fsanitize=address,undefined -fno-sanitize-recover=undefined \
   -o "$OUT/test_standalone" "$HERE/test_standalone.c" "$ROOT"/game/native/loaders/*.c -lz
"$OUT/test_standalone" "${1:-$ROOT/Rush2049-Mac/Resources}"
