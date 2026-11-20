#!/bin/bash
# usage: dc.sh [diffcheck args...]   (run from the worktree)
cd /Users/joshuagross/Source/rush-2149-rebuild/.claude/worktrees/wf_7aed5c1f-7f7-50
export DC_BUILD=${DCB:-/tmp/native-r3-U5/dcbuild}
exec tools/native/diffcheck --state game/native/native_layout.c --state game/native/native_ser.c --state tools/native/harness/state_native.c --tree game "$@"
