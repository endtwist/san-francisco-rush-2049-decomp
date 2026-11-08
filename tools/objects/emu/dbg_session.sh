#!/bin/bash
# usage: dbg_session.sh <logname> <iterations> <bp lines...>
D=/tmp/m64-objects
ROM="/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64"
LOG=$D/$1; N=$2; shift 2
rm -f $D/cmd
echo "0 0x00000000" > $D/buttons.txt
(
  sleep 5; echo "run"
  sleep 10; echo "load /tmp/m64ctl/race_state.st" > $D/cmd
  sleep 4
  for b in "$@"; do echo "bp add $b"; done
  sleep 1
  for i in $(seq 1 $N); do
    echo "bp trig"; echo "pc"; echo "regs"; echo "run"; sleep 1.2
  done
  echo "quit"
) | SDL_AUDIODRIVER=dummy /opt/homebrew/bin/mupen64plus \
    --corelib /tmp/m64core-dbg/projects/unix/libmupen64plus.dylib \
    --configdir $D/cfgdbg \
    --datadir /opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus \
    --plugindir /opt/homebrew/lib/mupen64plus \
    --debug "$ROM" > "$LOG" 2>&1
echo "session done"
