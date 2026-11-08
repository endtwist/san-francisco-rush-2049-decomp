#!/bin/bash
# Flight sequences: per weapon kind, fire then dump every 3rd frame x 24.
cd /tmp/m64-battle
N=python3
$N nav.py start; sleep 14
for k in 0 1 2 3 4 6 7; do
  $N nav.py load /tmp/m64-battle/battle_start.st; sleep 1.5
  $N nav.py hold 0 0x80 1 0x80; sleep 1.2
  $N nav.py poke 80152B9C 0$k"05"
  sleep 0.2
  $N nav.py hold 0 0xA0 1 0x80; sleep 0.25
  $N nav.py hold 0 0x80 1 0x80
  $N nav.py dumpn /tmp/m64-battle/cap2/k${k} 24 3
  sleep 0.6
  $N nav.py hold 0 0xA0 1 0x80; sleep 0.25          # second press (mine drop / refire)
  $N nav.py hold 0 0x80 1 0x80
  sleep 1.2
  $N nav.py shot /tmp/m64-battle/cap2/k${k}.png
done
$N nav.py quit
echo capture2-done
