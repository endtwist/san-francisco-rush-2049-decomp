#!/bin/bash
# Rush2049-Win/scripts/build_gamecore.sh — Windows twin of
# Rush2049-Mac/scripts/build_gamecore.sh: ONE static library with all of
# gamecore that the Windows app links (docs/061 sec 2). Sources are compiled
# in place from ../gamecore by gamecore's own Makefiles (GNU make + llvm-mingw
# clang); this script only merges the resulting archives.
#
#   gamecore/Makefile          -> libgamecore.a          (hand ports)
#   gamecore/ported/Makefile   -> libgamecore_ported.a   (merged registry: wave 1 +
#                                                        wave 2 + hand adapter lanes)
#
# Output: Rush2049-Win/.gamecore/libgamecore_app.a
# Intermediates: $GC_BUILD_DIR (default <repo>/Rush2049-Win/.gcbuild).
# Needs on PATH: make, python3, x86_64-w64-mingw32-clang, llvm-ar, llvm-nm
# (Rush2049-Win/build.sh sets that up).
set -euo pipefail
APP="$(cd "$(dirname "$0")/.." && pwd)"
# tree: $GC_TREE (tools/refactor/tree.sh, docs/129): gamecore (default) | game; another tree than gamecore
# builds into .gcbuild-<tree> and .gamecore-<tree>/ (Rush2049-Win/build.sh links from the same place)
ROOT="$(cd "$APP/.." && pwd)"
. "$ROOT/tools/refactor/tree.sh"
# native tools (clang, make) need Windows-style paths, not /d/...
winpath() { (cd "$1" && { pwd -W 2>/dev/null || pwd; }); }   # Git Bash; other hosts: plain paths
GCW="$(winpath "$GC")"
# the tree's layout (tools/refactor/tree.sh; docs/133): the port-library Makefile dir and the runtime -I flags
GCW_PROD="$(winpath "$GC_PROD")"
if [ "$GC_LAYOUT" = old ]; then GCW_RT_IFLAGS="-I$GCW/ported/rt -I$GCW/ported"; else GCW_RT_IFLAGS="-I$(winpath "$GC_RT")"; fi
mkdir -p "$APP/$(gc_tree_default .gcbuild)"
export GC_BUILD_DIR="${GC_BUILD_DIR:-$(winpath "$APP/$(gc_tree_default .gcbuild)")}"
gc_tree_claim "$GC_BUILD_DIR"
B="$GC_BUILD_DIR"
OUT="$APP/$(gc_tree_default .gamecore)"
mkdir -p "$OUT" "$B/app"
J=${JOBS:-$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 8)}
CC="${CC:-x86_64-w64-mingw32-clang}"
AR="${AR:-llvm-ar}"
NM="${NM:-llvm-nm}"

echo "[gamecore] hand ports"
# gamecore/Makefile does not track headers: an edited gamecore/render header
# must rebuild every render object (stale RdlFrame / RdlCtx layouts)
for h in "$GC"/render/*.h; do
  for o in "$B"/lib/obj/render/*.o; do [ -f "$o" ] && [ "$h" -nt "$o" ] && rm -f "$o"; done
done
make -s -C "$GCW" BUILD="$B/lib" CC="$CC" AR="$AR" CSTD="-std=gnu11 $GCW_RT_IFLAGS" -j$J lib >/dev/null 2>"$B/app/make_lib.log" \
  || { grep -E 'error' "$B/app/make_lib.log" | head -40; exit 1; }
echo "[gamecore] wave 1 + wave 2 merged registry (ported)"
for pair in render:render/rdl_hud.c; do
  k=${pair%%:*}; src=$GC/${pair#*:}; o="$B/ported/obj/hand/${k}_adapters.o"
  [ -f "$o" ] && [ "$src" -nt "$o" ] && rm -f "$o"
done
make -s -C "$GCW_PROD" CC="$CC" AR="$AR" -j$J lib >/dev/null 2>"$B/app/make_ported.log" \
  || { grep -E 'error' "$B/app/make_ported.log" | head -40; exit 1; }

X="$B/app/x"; rm -rf "$X"; mkdir -p "$X"
( cd "$X" && mkdir hand && cd hand && "$AR" x "$B/lib/libgamecore.a" )
( cd "$X" && mkdir w1 && cd w1 && "$AR" x "$B/ported/libgamecore_ported.a" )
# libgamecore objects whose global definitions are all in the ported archive
# are dropped (same source compiled twice); a partial overlap is an error.
echo "[gamecore] hand adapter lanes (from libgamecore_ported.a)"
HA="$X/handreg"; mkdir -p "$HA"
KEYS=$(cd "$X/w1" && ls *_adapters.o 2>/dev/null | sed 's/_adapters\.o$//' | grep -v '^hand$' | tr '\n' ' ')
# COFF: const data is R (.rdata); weak definitions are W/V (not counted)
# (mingw COMDAT helpers .refptr.* / __real@ / __xmm@ are deduplicated by the linker: not definitions)
SYMF='NF>=3 && $2 ~ /^[TDSBCR]$/ && $3 !~ /^(\.refptr\.|__real@|__xmm@|__ymm@|\.rdata\$)/ {print $3}'
defs() { "$NM" -g --defined-only "$@" 2>/dev/null | awk "$SYMF" | sort -u; }
( cd "$X/w1" && ls *.o > ../w1.rsp && defs @../w1.rsp ) > "$HA/.defs"   # rsp: Windows command-line limit
for o in "$X"/hand/*.o; do
  mine=$(defs "$o"); [ -z "$mine" ] && continue
  both=$(comm -12 <(echo "$mine") "$HA/.defs")
  [ -z "$both" ] && continue
  if [ "$both" = "$mine" ]; then echo "[gamecore]   $(basename "$o") also in libgamecore_ported.a: dropped"; rm -f "$o"
  else echo "[gamecore] $(basename "$o") partly redefined by libgamecore_ported.a:"; echo "$both"; exit 1; fi
done
rm -f "$HA/.defs"; rmdir "$HA"
echo "[gamecore] hand lanes: $KEYS"
N="$B/app/objs"; rm -rf "$N"; mkdir -p "$N"
for d in "$X"/*/; do p=$(basename "$d"); for o in "$d"*.o; do cp "$o" "$N/${p}__$(basename "$o")"; done; done
# duplicate-symbol guard (two implementations of one ROM function); weak OK
DUP=$( (cd "$N" && ls *.o > ../objs.rsp && "$NM" -g --defined-only @../objs.rsp 2>/dev/null) | awk "$SYMF" | sort | uniq -d)
if [ -n "$DUP" ]; then echo "[gamecore] DUPLICATE SYMBOLS (archive not replaced):"; echo "$DUP"; exit 1; fi
rm -f "$OUT/libgamecore_app.a.tmp"
# response file: thousands of objects exceed the Windows command-line limit
( cd "$N" && ls *.o > ../objs.rsp && "$AR" rcs "$(winpath "$OUT")/libgamecore_app.a.tmp" @../objs.rsp )
mv -f "$OUT/libgamecore_app.a.tmp" "$OUT/libgamecore_app.a"
echo "[gamecore] $(ls "$N" | wc -l | tr -d ' ') objects -> $OUT/libgamecore_app.a"
