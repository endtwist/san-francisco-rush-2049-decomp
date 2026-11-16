#!/bin/sh
# tools/refactor/link_game_data.sh — give game/ the untracked test data gamecore/ has (docs/129 sec. 2).
#
# The fixtures, RDRAM excerpts and captures the suites read are gitignored (ROM-derived, never committed),
# so `git` gives game/ none of them. They are frozen ROM data, identical for both trees: this script makes
# every untracked, ignored data file under gamecore/ (fixtures/, test/fixtures/, coverage/*/fixtures/,
# test/*.bin ...) visible at the same path under game/ as a RELATIVE symlink into gamecore/, so it works in
# the main checkout and in any worktree whose gamecore/ data is present (links or files). Build outputs
# (__pycache__, *.o, *.a) are skipped. Idempotent; existing files are left alone. The links are gitignored.
#   tools/refactor/link_game_data.sh [TREE]     (TREE default game; a directory at the repo root)
set -eu
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
TREE=${1:-game}
cd "$ROOT"
[ -d "$TREE" ] || { echo "no tree $TREE" >&2; exit 1; }
n=0; k=0
L="${TMPDIR:-/tmp}/lgd.$$"
git ls-files --others --ignored --exclude-standard gamecore | grep -vE '(/__pycache__/|\.pyc$|\.o$|\.a$|/\.DS_Store$)' > "$L" || true
# a tree in the subsystem layout (docs/133) keeps the data at the mapped path (tools/refactor/layout_map.tsv);
# gamecore/ itself is read in its own layout (while it is in the porting-era one, every rel is an old path)
M="${TMPDIR:-/tmp}/lgd-map.$$"
python3 - "$L" "$ROOT/$TREE" > "$M" <<'PY'
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(sys.argv[2])), 'tools', 'refactor'))
import layout
new = layout.is_new(sys.argv[2])
for f in open(sys.argv[1]):
    rel = f.rstrip('\n')[len('gamecore/'):]
    print('%s\t%s' % (rel, (layout.map_rel(rel) or rel) if new else rel))
PY
while IFS="$(printf '\t')" read -r rel nrel; do
  dst="$TREE/$nrel"
  if [ -e "$dst" ] || [ -L "$dst" ]; then k=$((k + 1)); continue; fi
  mkdir -p "$(dirname "$dst")"
  up=$(echo "$dst" | sed 's#[^/]*/#../#g; s#[^/]*$##')   # one ../ per directory level of $dst
  ln -s "${up}gamecore/$rel" "$dst"
  n=$((n + 1))
done < "$M"
rm -f "$L" "$M"
echo "link_game_data: $n linked, $k already present ($TREE <- gamecore)"
