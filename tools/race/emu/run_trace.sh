#!/bin/bash
# boot, load $1, trace every frame to $2 for $3 frames (unthrottled), quit
ROM="/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64"
cd /tmp/m64-race; rm -f cmd icmd frameinfo; echo "0 ${4:-0x00000000}" > buttons.txt
./m64race "$ROM" /tmp/m64-race > log_trace.txt 2>&1 &
PID=$!
sleep 12; echo "load /tmp/m64-race/$1" > cmd
sleep 2; echo "trace $2" > cmd
sleep 1; echo "fast" > cmd
sleep 1
START=$(awk '{print $2}' frameinfo)
while kill -0 $PID 2>/dev/null; do
  F=$(awk '{print $2}' frameinfo 2>/dev/null)
  if [ -n "$F" ] && [ "$F" -ge $((START + $3)) ]; then echo "untrace" > cmd; sleep 1; echo "quit" > cmd; break; fi
  sleep 2
done
wait $PID
echo "done start=$START end=$(cat frameinfo)"; ls -la $2
