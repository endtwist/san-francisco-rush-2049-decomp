#!/bin/bash
# private copy of the m64ctl recipe (paths -> /tmp/m64-track). $1 = state file, $2 = out prefix dir
ROM="/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64"
D=/tmp/m64-track; OUT=$2; mkdir -p $OUT; rm -f $D/cmd $D/burst
echo "0 0x00000000" > $D/buttons.txt
(
  sleep 12; echo "load $1" > $D/cmd
  sleep 3;  echo "0 0x80" > $D/buttons.txt
  sleep 3;  echo "6 $OUT/a" > $D/burst
  sleep 4;  echo "6 $OUT/b" > $D/burst
  sleep 4;  echo "0 0x00500080" > $D/buttons.txt   # gas + steer right
  sleep 3;  echo "6 $OUT/c" > $D/burst
  sleep 4;  echo "6 $OUT/d" > $D/burst
  sleep 3;  echo "quit" > $D/cmd
) &
M64CTL_REALTIME=1 $D/m64trk "$ROM" > $OUT/log.txt 2>&1
echo "done: $(ls $OUT/*.bin 2>/dev/null | wc -l) dumps"
