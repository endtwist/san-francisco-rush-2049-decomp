#!/bin/sh
# tools/port2/ui/emu/queue3.sh — stunt3 session (post-run overlays -> stunt results screen)
E=$(cd "$(dirname "$0")" && pwd); cd $E
W2_LOAD_STATE=/tmp/m64-w2-ui/states/m64-modes_st_stunt_start.st sh run_session.sh stunt3 32000 sessions/stunt3.targets; echo "stunt3 done $(date)"
echo ALLDONE3
