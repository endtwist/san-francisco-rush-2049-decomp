#!/bin/sh
# sequential capture sessions (one emulator instance at a time)
E=/Users/joshuagross/Source/rush-2149-rebuild/tools/port2/ui/emu
cd $E
sh run_session.sh pause 9000 sessions/pause.targets; echo "pause done $(date)"
sh run_session.sh effect 7000 sessions/effect.targets; echo "effect done $(date)"
W2_LOAD_STATE=/tmp/m64-w2-ui/states/m64-battle_battle_start.st sh run_session.sh battle 7000 sessions/battle.targets; echo "battle done $(date)"
W2_LOAD_STATE=/tmp/m64-w2-ui/states/m64-modes_st_stunt_start.st sh run_session.sh stunt 8000 sessions/stunt.targets; echo "stunt done $(date)"
sh run_session.sh dense 7000 sessions/dense.targets; echo "dense done $(date)"
echo ALLDONE
