# tools/refactor/tree.sh — which source tree a build or gate uses (docs/138; before it, docs/129 sec. 1).
# Sourced (not run) by the tools that build game code, after they set ROOT (the repo root):
#     . "$ROOT/tools/refactor/tree.sh"
#
#   GC_TREE   game (default) | a path to a scratch copy of the tree (a directory name under the repo root, or an
#             absolute path): the refactor gates build the base revision of game/ in a scratch directory and
#             run the tools against it (tools/refactor/gram.py, gobj.py)
# Sets: GC (absolute path of the tree), GC_TREE_NAME (its basename), and exports GC_TREE=$GC so every tool
#       this one starts (python3 tools/port/*.py, make -C $GC/runtime ...) sees the same tree.
# gc_tree_default DIR: the default build dir of a tool: DIR-<tree name> (DIR-game for game/), so a scratch copy
#       builds side by side with game/ and no default dir is shared with the old gamecore/ builds.
GC_TREE=${GC_TREE:-game}
case "$GC_TREE" in /*) GC="$GC_TREE";; *) GC="$ROOT/$GC_TREE";; esac
if [ ! -f "$GC/runtime/pp_rt.h" ]; then
  echo "GC_TREE=$GC_TREE: no game tree at $GC (expected game, or a path to a copy of it)" >&2
  exit 2
fi
GC=$(cd "$GC" && pwd)
#   GC_LAYOUT the subsystem layout of docs/133 (the only one)
#   GC_PROD   the directory of the production port-library Makefile (make -C "$GC_PROD" lib)
#   GC_RT     the runtime include directory (pp_rt.h, mipsi.h)
#   gc_batch_dir BATCH   the directory of a batch oracle suite (tests/oracle_<batch>)
#   GC_RT_IFLAGS  the runtime -I flags of the builds outside the tree's Makefiles (runner, apps)
#   GC_SHIMS      the host shims directory (pp_shims.h)
GC_LAYOUT=subsystem; GC_PROD="$GC/runtime"; GC_RT="$GC/runtime"; GC_RT_IFLAGS="-I$GC/runtime"
GC_SHIMS="$GC_PROD/shims"
gc_batch_dir() { echo "$GC/tests/oracle_$1"; }
GC_TREE_NAME=$(basename "$GC")
GC_TREE="$GC"; export GC_TREE
gc_tree_default() { echo "$1-$GC_TREE_NAME"; }
# gc_tree_claim DIR: a build dir holds the objects of ONE tree. Make only compares timestamps, so objects of
#       another tree in the same dir would be linked as they are: refuse that (exit 2). Records $GC in
#       DIR/.gc_tree on first use. (A dir recorded for the old gamecore/ tree, or holding a build with no record,
#       belongs to no tree now: use a new one.)
gc_tree_claim() {
  mkdir -p "$1"
  if [ -f "$1/.gc_tree" ]; then _t=$(cat "$1/.gc_tree")
  elif [ -d "$1/ported" ]; then _t="(unrecorded build)"
  else _t="$GC"; fi
  if [ "$(cd "$_t" 2>/dev/null && pwd)" != "$GC" ]; then
    echo "build dir $1 holds the objects of tree $_t, not $GC: use another GC_BUILD_DIR (or delete it)" >&2
    exit 2
  fi
  echo "$GC" > "$1/.gc_tree"
}
