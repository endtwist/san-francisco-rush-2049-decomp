#!/bin/bash
# Rush2049-Mac/scripts/build_gamecore.sh — builds ONE static library with all
# of the game code that the app links. Sources are NOT copied into
# the app: they are compiled in place from ../game by game's own
# Makefiles; this script only merges the resulting archives.
#
#   game/Makefile          -> libgamecore.a          (hand ports: core, physics,
#                                                      race, hud, input, track, ...)
#   game/runtime/Makefile  -> libgamecore_ported.a   (the game's functions, the native state and the runtime state
#                                                      pp_rt.c; no call registry: libgamecore_registry.a is test
#                                                      infrastructure and is not linked into the app)
#
# Output: Rush2049-Mac/.gamecore-game/libgamecore_app.a (Package.swift links it).
# Intermediates: $GC_BUILD_DIR (default /tmp/app-build-game).
# Tree: $GC_TREE (tools/refactor/tree.sh): game (default) or a path to a scratch copy; another tree builds
# into /tmp/app-build-<tree> and .gamecore-<tree>/. Build the app with the same GC_TREE set (Package.swift reads it).
set -euo pipefail
APP="$(cd "$(dirname "$0")/.." && pwd)"
ROOT="$(cd "$APP/.." && pwd)"
. "$ROOT/tools/refactor/tree.sh"
export GC_BUILD_DIR="${GC_BUILD_DIR:-$(gc_tree_default /tmp/app-build)}"
gc_tree_claim "$GC_BUILD_DIR"
B="$GC_BUILD_DIR"
OUT="$APP/$(gc_tree_default .gamecore)"
mkdir -p "$OUT" "$B/app"
J=${JOBS:-8}

echo "[gamecore] hand ports"
# game/Makefile does not track headers: an edited game/render header
# (rdl.h / rdl_internal.h change RdlFrame / RdlCtx layouts) must rebuild every
# render object, or stale objects with the old layout get linked
for h in "$GC"/render/*.h; do
  for o in "$B"/lib/obj/render/*.o; do [ -f "$o" ] && [ "$h" -nt "$o" ] && rm -f "$o"; done
done
# game units that run on the ported runtime (render/rdl_live.c, audio/...)
# include pp_rt.h: give libgamecore the runtime include dir (CSTD is the one
# Makefile variable that is appended to CFLAGS and may be set from here)
make -s -C "$GC" BUILD="$B/lib" CSTD="-std=gnu11 $GC_RT_IFLAGS" -j$J lib >/dev/null 2>"$B/app/make_lib.log" || { cat "$B/app/make_lib.log"; exit 1; }
echo "[gamecore] wave 1 (ported)"
make -s -C "$GC_PROD" -j$J lib >/dev/null 2>"$B/app/make_ported.log" || { cat "$B/app/make_ported.log"; exit 1; }


X="$B/app/x"; rm -rf "$X"; mkdir -p "$X"
( cd "$X" && mkdir hand && cd hand && ar x "$B/lib/libgamecore.a" )
( cd "$X" && mkdir w1 && cd w1 && ar x "$B/ported/libgamecore_ported.a" )
# libgamecore_ported.a compiles hand-port sources that libgamecore.a compiles too (HAND_SRCS: race/sim_step.c,
# render/rdl_hud.c, ...): a libgamecore object whose global definitions are all defined by the ported archive is
# dropped (same source, one definition); a partial overlap is an error.
echo "[gamecore] sources in both archives"
HA="$X/handreg"; mkdir -p "$HA"
defs() { nm -g --defined-only "$@" 2>/dev/null | awk 'NF>=3 && $2 ~ /^[TDSBC]$/ {print $3}' | sort -u; }
defs "$X"/w1/*.o > "$HA/.defs"
for o in "$X"/hand/*.o; do
  mine=$(defs "$o"); [ -z "$mine" ] && continue
  both=$(comm -12 <(echo "$mine") "$HA/.defs")
  [ -z "$both" ] && continue
  if [ "$both" = "$mine" ]; then echo "[gamecore]   $(basename "$o") also in libgamecore_ported.a: dropped"; rm -f "$o"
  else echo "[gamecore] $(basename "$o") partly redefined by libgamecore_ported.a:"; echo "$both"; exit 1; fi
done
rm -f "$HA/.defs"; rmdir "$HA"
rm -f "$X"/*/__.SYMDEF*
# archive members can share basenames across subdirs: prefix them
N="$B/app/objs"; rm -rf "$N"; mkdir -p "$N"
for d in "$X"/*/; do p=$(basename "$d"); for o in "$d"*.o; do cp "$o" "$N/${p}__$(basename "$o")"; done; done
# duplicate-symbol guard (would mean two implementations of one ROM function);
# checked BEFORE the app's archive is replaced, so a failed build keeps the old one
# (weak definitions are allowed)
DUP=$(nm -m -g --defined-only "$N"/*.o 2>/dev/null | grep -v ' weak external ' | awk '/ external / {print $NF}' | sort | uniq -d)
if [ -n "$DUP" ]; then echo "[gamecore] DUPLICATE SYMBOLS (archive not replaced):"; echo "$DUP"; exit 1; fi
rm -f "$OUT/libgamecore_app.a.tmp"
ar rcs "$OUT/libgamecore_app.a.tmp" "$N"/*.o
mv -f "$OUT/libgamecore_app.a.tmp" "$OUT/libgamecore_app.a"
echo "[gamecore] $(ls "$N" | wc -l | tr -d ' ') objects -> $OUT/libgamecore_app.a"
