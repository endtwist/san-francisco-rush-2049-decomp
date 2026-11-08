#!/bin/bash
# usage: run_rec.sh <state> <btn> <recsecs> <tag>
D=/tmp/m64-objects
ROM="/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64"
ST=$1; BTN=$2; SECS=$3; TAG=$4
rm -f $D/cmd $D/rec $D/frames/f_*.bin
echo "0 0x00000000" > $D/buttons.txt
(
  sleep 12; echo "load $ST" > $D/cmd
  sleep 3;  echo "0 $BTN" > $D/buttons.txt
  sleep 1;  echo "dump $D/full_${TAG}_a.bin" > $D/cmd
  sleep 1;  touch $D/rec
  sleep $SECS; rm -f $D/rec
  sleep 0.5; echo "dump $D/full_${TAG}_b.bin" > $D/cmd
  sleep 1; echo "quit" > $D/cmd
) &
M64CTL_REALTIME=1 $D/m64ctl "$ROM" $D > $D/log_$TAG.txt 2>&1
echo "done: $(ls $D/frames/f_*.bin 2>/dev/null | wc -l) frame dumps"
