#!/bin/sh
# tools/refactor/link_game_data.sh — put the untracked test data (ROM-derived fixtures) at game/'s paths.
#
# The fixtures, RDRAM excerpts and captures the suites read are gitignored (ROM-derived, never committed), so a
# fresh checkout or worktree has none of them. They live in the main checkout, once, under game/. This script
# links them into this checkout:
#
#   tools/refactor/link_game_data.sh [MAIN_CHECKOUT]     link (default: the main checkout of this repository)
#
# Data file = any file under a fixtures/ directory of game/, or a *.bin / *.bin.gz directly in tests/oracle/test/.
# The links are gitignored. Idempotent; a path that already exists is left alone (a link whose target is gone is
# replaced). Also linked when absent: the other gitignored data of the main checkout a worktree needs (RAM dumps,
# harness, the decomp checkout, ROM files, the render comparison pairs).
set -eu
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
MAIN=${1:-}
if [ -z "$MAIN" ]; then
  # the main checkout: the directory that holds the repository's .git directory
  COMMON=$(cd "$ROOT" && git rev-parse --git-common-dir)
  MAIN=$(cd "$ROOT" && cd "$COMMON/.." && pwd)
fi
[ "$MAIN" = "$ROOT" ] && { echo "link_game_data: this is the main checkout; nothing to link"; exit 0; }
for f in dumps harness SFRush2049-decomp dc-versions sf2049-chd sf2049.u27 "San Francisco Rush 2049 (USA).z64" tools/render/pairs; do
  [ -e "$MAIN/$f" ] && [ ! -e "$ROOT/$f" ] && [ ! -L "$ROOT/$f" ] && ln -s "$MAIN/$f" "$ROOT/$f" && echo "linked $f"
done
exec python3 - "$ROOT" "$MAIN" <<'PY'
import os, sys
root, main = sys.argv[1], sys.argv[2]
SKIP = ('__pycache__', '.DS_Store')


def is_data(rel):
    parts = rel.split('/')
    if 'fixtures' in parts[:-1]:
        return True
    return rel.startswith('tests/oracle/test/') and parts[-1].endswith(('.bin', '.bin.gz'))


linked = kept = dangling = 0
base = os.path.join(main, 'game')
for d, dns, fns in os.walk(base):
    dns[:] = [x for x in dns if x not in SKIP]
    for f in sorted(fns):
        if f in SKIP or f.endswith(('.pyc', '.o', '.a')):
            continue
        rel = os.path.relpath(os.path.join(d, f), base)
        if not is_data(rel):
            continue
        src = os.path.join(base, rel)
        real = os.path.realpath(src)
        if not os.path.exists(real):
            dangling += 1
            continue
        dst = os.path.join(root, 'game', rel)
        if os.path.islink(dst) and not os.path.exists(dst):
            os.unlink(dst)               # a link whose target moved away: link it again
        elif os.path.lexists(dst):
            kept += 1
            continue
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        os.symlink(real, dst)
        linked += 1
print('link_game_data: %d linked, %d already present, %d dangling in source (game <- %s)' % (linked, kept, dangling, main))
PY
