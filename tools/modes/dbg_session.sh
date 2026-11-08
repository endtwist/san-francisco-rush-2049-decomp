#!/bin/bash
# usage: dbg_session.sh <log> <statefile> <buttons-hex> <delay-before-bp> "<bp cmd>" [n-triggers]
# Debugger (ui-console --debug, custom debug core) session on the PRIVATE harness /tmp/m64-modes.
ROM="/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64"
LOG=$1; ST=$2; BTN=$3; DLY=$4; BP=$5; N=${6:-6}
rm -f /tmp/m64-modes/cmd
echo "0 0x00000000" > /tmp/m64-modes/buttons.txt
(
  sleep 2; echo "run"
  sleep 6; echo "load $ST" > /tmp/m64-modes/cmd
  sleep 2; echo "0 $BTN" > /tmp/m64-modes/buttons.txt
  sleep $DLY
  echo "$BP"
  sleep 1
  for i in $(seq 1 $N); do
    echo "bp trig"; echo "regs"; echo "run"; sleep 1.5
  done
  echo "dump /tmp/m64-modes/dbg_end.bin" > /tmp/m64-modes/cmd; sleep 1; echo "quit"
) | SDL_AUDIODRIVER=dummy /opt/homebrew/bin/mupen64plus \
    --corelib /tmp/m64core-dbg/projects/unix/libmupen64plus.dylib \
    --configdir /tmp/m64-modes/cfgdbg \
    --datadir /opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus \
    --plugindir /opt/homebrew/lib/mupen64plus \
    --debug "$ROM" > "$LOG" 2>&1
