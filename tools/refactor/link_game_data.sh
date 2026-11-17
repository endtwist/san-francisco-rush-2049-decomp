#!/bin/sh
# tools/refactor/link_game_data.sh — put the untracked test data (ROM-derived fixtures) at game/'s paths.
#
# The fixtures, RDRAM excerpts and captures the suites read are gitignored (ROM-derived, never committed), so a
# fresh checkout or worktree has none of them. They live in the main checkout, once, under game/ (docs/138). This
# script links them into this checkout:
#
#   tools/refactor/link_game_data.sh [MAIN_CHECKOUT]     link (default: the main checkout of this repository)
#
# It is rehome_data.py with the data source filled in (see its header for the old gamecore/ paths it also
# understands). The links are gitignored. Idempotent; a path that already exists is left alone.
set -eu
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
MAIN=${1:-}
if [ -z "$MAIN" ]; then
  # the main checkout: the directory that holds the repository's .git directory
  COMMON=$(cd "$ROOT" && git rev-parse --git-common-dir)
  MAIN=$(cd "$ROOT" && cd "$COMMON/.." && pwd)
fi
if [ "$MAIN" = "$ROOT" ]; then
  exec python3 "$ROOT/tools/refactor/rehome_data.py"
fi
# the other gitignored data of the main checkout a worktree needs (RAM dumps, harness, the decomp checkout,
# ROM files, the render comparison pairs): linked when absent
for f in dumps harness SFRush2049-decomp dc-versions sf2049-chd sf2049.u27 "San Francisco Rush 2049 (USA).z64" tools/render/pairs; do
  [ -e "$MAIN/$f" ] && [ ! -e "$ROOT/$f" ] && [ ! -L "$ROOT/$f" ] && ln -s "$MAIN/$f" "$ROOT/$f" && echo "linked $f"
done
exec python3 "$ROOT/tools/refactor/rehome_data.py" --from "$MAIN"
