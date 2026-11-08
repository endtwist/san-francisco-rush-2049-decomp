#!/bin/bash
# probe: boot, load player_race.st, dump RDRAM after 2 s, quit
ROM="/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64"
cd /tmp/m64-race; rm -f cmd icmd; echo "0 0x00000000" > buttons.txt
(
  sleep 12; echo "load /tmp/m64-race/$1" > cmd
  sleep 3; echo "dump /tmp/m64-race/probe_$1.bin" > cmd
  sleep 2; echo "quit" > cmd
) &
./m64race "$ROM" /tmp/m64-race > log_probe.txt 2>&1
