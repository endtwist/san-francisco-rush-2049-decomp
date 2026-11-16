# tools/refactor/tree.sh — which source tree a build or gate uses (docs/121 sec. 3, docs/129 sec. 1).
# Sourced (not run) by the tools that build game code, after they set ROOT (the repo root):
#     . "$ROOT/tools/refactor/tree.sh"
#
#   GC_TREE   gamecore (default: the frozen reference) | game (the updated version) | any other tree:
#             a directory name under the repo root, or an absolute path (a scratch copy, e.g. a G-ram proof)
# Sets: GC (absolute path of the tree), GC_TREE_NAME (its basename), and exports GC_TREE=$GC so every tool
#       this one starts (python3 tools/port/*.py, make -C $GC/ported -> merge.py ...) sees the same tree.
# gc_tree_default DIR: the default build dir of a tool for this tree: DIR itself for gamecore (nothing changes
#       for existing users), DIR-<name> for any other tree, so the two trees build side by side.
GC_TREE=${GC_TREE:-gamecore}
case "$GC_TREE" in /*) GC="$GC_TREE";; *) GC="$ROOT/$GC_TREE";; esac
if [ ! -d "$GC/ported" ] && [ ! -f "$GC/runtime/pp_rt.h" ]; then
  echo "GC_TREE=$GC_TREE: no game tree at $GC (expected gamecore, game, or a path to a copy)" >&2
  exit 2
fi
GC=$(cd "$GC" && pwd)
# the tree's layout (docs/133): porting-era (ported/, wave2/) or subsystem (runtime/, tests/, one dir per subsystem).
#   GC_PROD   the directory of the production port-library Makefile (make -C "$GC_PROD" lib)
#   GC_RT     the runtime include directory (pp_rt.h, mipsi.h)
#   gc_batch_dir BATCH   the directory of a wave-2 batch oracle suite: wave2/<batch> | tests/oracle_<batch>
#   GC_RT_IFLAGS  the runtime -I flags of the builds outside the tree's Makefiles (runner, apps)
#   GC_SHIMS      the host shims directory (pp_shims.h)
if [ -d "$GC/ported" ]; then GC_LAYOUT=old; GC_PROD="$GC/ported"; GC_RT="$GC/ported/rt"; GC_RT_IFLAGS="-I$GC/ported/rt -I$GC/ported"
else GC_LAYOUT=subsystem; GC_PROD="$GC/runtime"; GC_RT="$GC/runtime"; GC_RT_IFLAGS="-I$GC/runtime"; fi
GC_SHIMS="$GC_PROD/shims"
gc_batch_dir() { if [ "$GC_LAYOUT" = old ]; then echo "$GC/wave2/$1"; else echo "$GC/tests/oracle_$1"; fi; }
GC_TREE_NAME=$(basename "$GC")
GC_TREE="$GC"; export GC_TREE
gc_tree_default() { if [ "$GC_TREE_NAME" = gamecore ]; then echo "$1"; else echo "$1-$GC_TREE_NAME"; fi; }
# gc_tree_claim DIR: a build dir holds the objects of ONE tree. Make only compares timestamps, so objects of
#       the other tree in the same dir would be linked as they are: refuse that (exit 2). Records $GC in
#       DIR/.gc_tree on first use; a dir with a ported/ build but no record (made before docs/129) is gamecore's.
gc_tree_claim() {
  mkdir -p "$1"
  if [ -f "$1/.gc_tree" ]; then _t=$(cat "$1/.gc_tree")
  elif [ -d "$1/ported" ]; then _t="$ROOT/gamecore"   # (the build subdir keeps the name ported/ in both layouts)
  else _t="$GC"; fi
  if [ "$(cd "$_t" 2>/dev/null && pwd)" != "$GC" ]; then
    echo "build dir $1 holds the objects of tree $_t, not $GC: use another GC_BUILD_DIR (or delete it)" >&2
    exit 2
  fi
  echo "$GC" > "$1/.gc_tree"
}
