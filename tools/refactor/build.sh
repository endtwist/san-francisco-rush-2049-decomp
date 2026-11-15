#!/bin/sh
# tools/refactor/build.sh -- builds rush-rewrite (docs/131) against Homebrew LLVM.
#   tools/refactor/build.sh            -> $OUT/rush-rewrite (default tools/refactor/build/)
# Env: LLVM (default /opt/homebrew/opt/llvm), OUT.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
LLVM="${LLVM:-/opt/homebrew/opt/llvm}"
OUT="${OUT:-$HERE/build}"
SDK="$(xcrun --show-sdk-path 2>/dev/null || true)"
mkdir -p "$OUT"
[ -x "$LLVM/bin/clang++" ] || { echo "no $LLVM/bin/clang++ (Homebrew llvm)" >&2; exit 1; }
SYS=""; [ -n "$SDK" ] && SYS="-isysroot $SDK"
# shellcheck disable=SC2086
"$LLVM/bin/clang++" $SYS -std=c++17 -O2 -fno-exceptions -fno-rtti -Wall -Wno-unused-variable \
  -I"$LLVM/include" "$HERE/src/rewrite.cpp" \
  -L"$LLVM/lib" -lclang-cpp -lLLVM -Wl,-rpath,"$LLVM/lib" -o "$OUT/rush-rewrite.tmp"
mv -f "$OUT/rush-rewrite.tmp" "$OUT/rush-rewrite"
# the parser's builtin headers and SDK, recorded for the driver
{ echo "resource_dir=$("$LLVM/bin/clang" -print-resource-dir)"; echo "sysroot=$SDK"; } > "$OUT/rush-rewrite.env"
echo "built $OUT/rush-rewrite ($("$LLVM/bin/clang" --version | head -1))"
