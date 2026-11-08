#!/bin/bash
# boot, trace to $1 (for determinism check) and full-dump RDRAM at the frames listed in $2.. ; quit after last
ROM="/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64"
cd /tmp/m64-race; rm -f cmd icmd frameinfo; echo "0 0x00000000" > buttons.txt
OUT=$1; shift
./m64race "$ROM" /tmp/m64-race > log_bootdump.txt 2>&1 &
PID=$!
sleep 1; echo "trace $OUT" > cmd; sleep 1; echo "fast" > cmd
for T in "$@"; do
  while kill -0 $PID 2>/dev/null; do
    F=$(awk '{print $2}' frameinfo 2>/dev/null)
    if [ -n "$F" ] && [ "$F" -ge "$T" ]; then echo "dump /tmp/m64-race/attract_full_$T.bin" > cmd; sleep 1; break; fi
    sleep 0.5
  done
done
echo "untrace" > cmd; sleep 1; echo "quit" > cmd
wait $PID; echo done; ls -la /tmp/m64-race/attract_full_*.bin
