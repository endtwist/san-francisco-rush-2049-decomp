#!/bin/bash
# Rush2049-Win/build.sh — Windows build (Git Bash on Windows, or cross-compiled
# from macOS / Linux with the same llvm-mingw toolchain). Twin of Rush2049-Mac/build.sh.
#
#   ./build.sh            gamecore (in place, its own Makefiles) + the app -> build/Rush2049.exe
#   ./build.sh release    -O2 app build (gamecore is always -O2)
#   ./build.sh clean      drop build/ and the gamecore intermediates first
#
# Toolchain (portable, no install; defaults under $RUSH_TOOLS, default D:/Tools):
#   LLVM_MINGW  llvm-mingw (clang, lld, llvm-ar/nm, winpthreads)   https://github.com/mstorsjo/llvm-mingw
#   SDL2_DIR    SDL2 mingw dev package (x86_64-w64-mingw32/)       https://github.com/libsdl-org/SDL/releases (2.x)
#   ZLIB_DIR    zlib source tree (libz.a is built here if missing)  https://zlib.net
#   MAKE_DIR    GNU make for Windows (bin/make.exe)                 ezwinports make 4.4
#               (macOS / Linux host: the system make)
#   python3 on PATH (gamecore's port merge, tools/port/merge.py)
#   GC_BUILD_DIR  gamecore intermediates (default Rush2049-Win/.gcbuild)
set -euo pipefail
cd "$(dirname "$0")"
APP="$(pwd)"
ROOT="$(cd .. && pwd)"
# GC_TREE=gamecore (default) | game: which tree is linked (tools/refactor/tree.sh, docs/129)
. "$ROOT/tools/refactor/tree.sh"
GCLIB="$(gc_tree_default .gamecore)"
BD="$(gc_tree_default build)"     # build/ for gamecore, build-<tree>/ otherwise
# native Windows tools need Windows-style paths (Git Bash); other hosts: plain paths
winpath() { (cd "$1" && { pwd -W 2>/dev/null || pwd; }); }

T="${RUSH_TOOLS:-/d/Tools}"
LLVM_MINGW="${LLVM_MINGW:-$(ls -d "$T"/llvm-mingw-*-ucrt-* 2>/dev/null | tail -1)}"
SDL2_DIR="${SDL2_DIR:-$(ls -d "$T"/SDL2-2.* 2>/dev/null | tail -1)}"
ZLIB_DIR="${ZLIB_DIR:-$(ls -d "$T"/zlib-* 2>/dev/null | tail -1)}"
MAKE_DIR="${MAKE_DIR:-$T/make}"
for v in LLVM_MINGW SDL2_DIR ZLIB_DIR; do
  [ -n "${!v}" ] && [ -d "${!v}" ] || { echo "error: $v not found (set $v or RUSH_TOOLS)"; exit 1; }
done
# python3: the Windows Store stub is not a real python; prefer a real one through a shim
SHIM="$APP/.tools"; mkdir -p "$SHIM"
if ! python3 -c 'import sys' >/dev/null 2>&1 || [[ "$(command -v python3)" == *WindowsApps* ]]; then
  PY="$(command -v python || command -v py || true)"
  [ -n "$PY" ] || { echo "error: python3 not found"; exit 1; }
  printf '#!/bin/sh\nexec "%s" "$@"\n' "$PY" > "$SHIM/python3"; chmod +x "$SHIM/python3"
fi
export PATH="$SHIM:$LLVM_MINGW/bin:$MAKE_DIR/bin:$PATH"
command -v make >/dev/null || { echo "error: GNU make not found (set MAKE_DIR)"; exit 1; }
export CC=x86_64-w64-mingw32-clang AR=llvm-ar NM=llvm-nm
SDL_INC="$(winpath "$SDL2_DIR/x86_64-w64-mingw32/include/SDL2")"
SDL_LIB="$(winpath "$SDL2_DIR/x86_64-w64-mingw32/lib")"
ZW="$(winpath "$ZLIB_DIR")"
export CPATH="$ZW"            # gamecore units that #include <zlib.h>
export LIBRARY_PATH="$ZW"

echo "========================================="
echo "San Francisco Rush 2049 - Windows build"
echo "========================================="
echo "clang:  $($CC --version | head -1)"
echo "SDL2:   $SDL2_DIR"
echo "zlib:   $ZLIB_DIR"

if [ "${1:-}" = "clean" ] || [ "${2:-}" = "clean" ]; then
  echo "Cleaning..."; rm -rf "$BD" "$(gc_tree_default .gcbuild)" "$GCLIB"
fi

if [ ! -f "$ZLIB_DIR/libz.a" ]; then
  echo "Building zlib..."
  ( cd "$ZLIB_DIR" && mkdir -p obj && for f in adler32 compress crc32 deflate gzclose gzlib gzread gzwrite infback inffast inflate inftrees trees uncompr zutil; do
      $CC -O2 -c $f.c -o obj/$f.o; done && $AR rcs libz.a obj/*.o )
fi

echo ""
echo "Building $GC_TREE_NAME -> $GCLIB/libgamecore_app.a ..."
bash ./scripts/build_gamecore.sh

OPT="-O1 -g"
[ "${1:-}" = "release" ] && OPT="-O2"
GCW="$(winpath "$GC")"
GCW_RT="$(winpath "$GC_RT")"   # ported/rt | runtime (tools/refactor/tree.sh; docs/133)
MAC="$(winpath "$ROOT/Rush2049-Mac/Sources")"
mkdir -p $BD/obj
CFLAGS_APP="$OPT -std=gnu11 -Wall -Wno-unused-function -I$SDL_INC -I$MAC/GameCoreBridge/include -I$ZW"
CFLAGS_GCB="-O2 -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -w -I$GCW -I$GCW/core -I$GCW_RT -I$MAC/GameCoreBridge/include -I$ZW"

echo "Building app..."
pids=()
compile() { "$@" || exit 1; }
rm -f $BD/obj/*.o   # no stale objects of removed sources (frontend / scene, batch 11)
# the bridge is compiled in place from the Mac app's sources
compile $CC $CFLAGS_GCB -c "$MAC/GameCoreBridge/gcb.c" -o $BD/obj/gcb.o &
for f in src/*.c; do
  compile $CC $CFLAGS_APP -c "$f" -o "$BD/obj/$(basename "${f%.c}").o" &
done
fail=0; for j in $(jobs -p); do wait "$j" || fail=1; done
[ $fail = 0 ] || { echo "compile failed"; exit 1; }

echo "Linking..."
$CC -o $BD/Rush2049.exe $BD/obj/*.o "$GCLIB/libgamecore_app.a" \
    -L"$SDL_LIB" -lmingw32 -lSDL2main -lSDL2 -L"$ZW" -lz -lopengl32 \
    -static-libgcc -Wl,-Bstatic -lpthread -Wl,-Bdynamic -lm
cp -f "$SDL2_DIR/x86_64-w64-mingw32/bin/SDL2.dll" $BD/
# the C runtime pieces llvm-mingw links dynamically (libunwind / libc++ are not used by C code)
for d in libwinpthread-1.dll; do [ -f "$LLVM_MINGW/x86_64-w64-mingw32/bin/$d" ] && cp -f "$LLVM_MINGW/x86_64-w64-mingw32/bin/$d" $BD/ || true; done

echo ""
echo "Build complete: Rush2049-Win/$BD/Rush2049.exe"
echo ""
echo "Run (resources are read from Rush2049-Mac/Resources, or \$RUSH_RESOURCES):"
echo "  $BD/Rush2049.exe                         # the game's own boot and menus (default)"
echo "  RUSH_VENUE=track2 $BD/Rush2049.exe       # developer quick start: straight into a venue"
