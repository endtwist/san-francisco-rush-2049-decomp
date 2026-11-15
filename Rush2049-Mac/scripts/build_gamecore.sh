#!/bin/bash
# Rush2049-Mac/scripts/build_gamecore.sh — builds ONE static library with all
# of gamecore that the app links (docs/061 sec 2). Sources are NOT copied into
# the app: they are compiled in place from ../gamecore by gamecore's own
# Makefiles; this script only merges the resulting archives.
#
#   gamecore/Makefile          -> libgamecore.a          (hand ports: core, physics,
#                                                        race, hud, input, track, ...)
#   gamecore/ported/Makefile   -> libgamecore_ported.a   (wave 1, 917 matched fns +
#                                                        pp runtime + LOUD stub fallback)
#                                                        (merged registry since docs/071:
#                                                        wave 1 + wave 2 + hand adapter lanes)
#
# Output: Rush2049-Mac/.gamecore/libgamecore_app.a (Package.swift links it).
# Intermediates: $GC_BUILD_DIR (default /tmp/app-build).
# Tree: $GC_TREE (tools/refactor/tree.sh, docs/129): gamecore (default, the frozen reference) or game (the
# updated version). Another tree builds into /tmp/app-build-<tree> and .gamecore-<tree>/; build the app with the
# same GC_TREE set (Package.swift reads it): GC_TREE=game ./build.sh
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
# gamecore/Makefile does not track headers: an edited gamecore/render header
# (rdl.h / rdl_internal.h change RdlFrame / RdlCtx layouts) must rebuild every
# render object, or stale objects with the old layout get linked
for h in "$GC"/render/*.h; do
  for o in "$B"/lib/obj/render/*.o; do [ -f "$o" ] && [ "$h" -nt "$o" ] && rm -f "$o"; done
done
# gamecore units that run on the ported runtime (render/rdl_live.c, audio/...)
# include pp_rt.h: give libgamecore the runtime include dir (CSTD is the one
# Makefile variable that is appended to CFLAGS and may be set from here)
make -s -C "$GC" BUILD="$B/lib" CSTD="-std=gnu11 -I$GC/ported/rt -I$GC/ported" -j$J lib >/dev/null 2>"$B/app/make_lib.log" || { cat "$B/app/make_lib.log"; exit 1; }
echo "[gamecore] wave 1 (ported)"
# ported/Makefile does not track sources an adapter unit #includes from another
# directory (render_adapters.c -> gamecore/render/rdl_hud.c): drop stale objects
for pair in render:render/rdl_hud.c; do
  k=${pair%%:*}; src=$GC/${pair#*:}; o="$B/ported/obj/hand/${k}_adapters.o"
  [ -f "$o" ] && [ "$src" -nt "$o" ] && rm -f "$o"
done
make -s -C "$GC/ported" -j$J lib >/dev/null 2>"$B/app/make_ported.log" || { cat "$B/app/make_ported.log"; exit 1; }

# wave 2: since the merge pass (docs/071) the production libgamecore_ported.a
# carries the ONE merged registry (wave 1 + every wave-2 batch's PASS set,
# tools/port/merge.py; KFAIL/FAIL/UNTESTED rows left out there). The wave-2
# archives are no longer linked separately.

X="$B/app/x"; rm -rf "$X"; mkdir -p "$X"
( cd "$X" && mkdir hand && cd hand && ar x "$B/lib/libgamecore.a" )
( cd "$X" && mkdir w1 && cd w1 && ar x "$B/ported/libgamecore_ported.a" )
# hand-port adapter lanes (gamecore/ported/hand/*_adapters.c, docs/059 sec. 12).
# Since the merge pass (docs/071) the production libgamecore_ported.a itself
# carries every discovered lane (hand_adapters.o, <key>_adapters.o,
# hand_discovered.o) and the hand-port sources their .mk files list
# (HAND_SRCS, e.g. race/branch.c, track/track_render.c). Adapter units also
# #include hand-port sources that libgamecore.a compiles (race/sim_step.c,
# render/rdl_hud.c, ...): a libgamecore object whose global definitions are
# all defined by the ported archive is dropped (same source, one definition);
# a partial overlap is an error.
echo "[gamecore] hand adapter lanes (from libgamecore_ported.a)"
HA="$X/handreg"; mkdir -p "$HA"
KEYS=$(cd "$X/w1" && ls *_adapters.o 2>/dev/null | sed 's/_adapters\.o$//' | grep -v '^hand$' | tr '\n' ' ')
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
echo "[gamecore] hand lanes: $KEYS"
rm -f "$X"/*/__.SYMDEF*
# archive members can share basenames across subdirs: prefix them
N="$B/app/objs"; rm -rf "$N"; mkdir -p "$N"
for d in "$X"/*/; do p=$(basename "$d"); for o in "$d"*.o; do cp "$o" "$N/${p}__$(basename "$o")"; done; done
# duplicate-symbol guard (would mean two implementations of one ROM function);
# checked BEFORE the app's archive is replaced, so a failed build keeps the old one
# (weak definitions, e.g. rt/pp_registry.c's default pp_registry_init_hook, are allowed)
DUP=$(nm -m -g --defined-only "$N"/*.o 2>/dev/null | grep -v ' weak external ' | awk '/ external / {print $NF}' | sort | uniq -d)
if [ -n "$DUP" ]; then echo "[gamecore] DUPLICATE SYMBOLS (archive not replaced):"; echo "$DUP"; exit 1; fi
rm -f "$OUT/libgamecore_app.a.tmp"
ar rcs "$OUT/libgamecore_app.a.tmp" "$N"/*.o
mv -f "$OUT/libgamecore_app.a.tmp" "$OUT/libgamecore_app.a"
echo "[gamecore] $(ls "$N" | wc -l | tr -d ' ') objects -> $OUT/libgamecore_app.a"
