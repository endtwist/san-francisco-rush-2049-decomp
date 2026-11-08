#!/bin/sh
E=/Users/joshuagross/Source/rush-2149-rebuild/tools/port2/ui/emu
cd $E
until grep -q ALLDONE /tmp/m64-w2-ui/queue.log; do sleep 5; done
W2_LOAD_STATE=/tmp/m64-w2-ui/states/m64-modes_st_stunt_start.st sh run_session.sh stunt2 22000 sessions/stunt2.targets; echo "stunt2 done $(date)"
echo ALLDONE2
