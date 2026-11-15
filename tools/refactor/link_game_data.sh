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
while IFS= read -r f; do
  rel=${f#gamecore/}
  dst="$TREE/$rel"
  if [ -e "$dst" ] || [ -L "$dst" ]; then k=$((k + 1)); continue; fi
  mkdir -p "$(dirname "$dst")"
  up=$(echo "$dst" | sed 's#[^/]*/#../#g; s#[^/]*$##')   # one ../ per directory level of $dst
  ln -s "${up}gamecore/$rel" "$dst"
  n=$((n + 1))
done < "$L"
rm -f "$L"
echo "link_game_data: $n linked, $k already present ($TREE <- gamecore)"
