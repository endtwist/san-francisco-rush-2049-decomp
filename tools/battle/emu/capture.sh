#!/bin/bash
# Battle-mode RDRAM capture: load battle_start.st, inject a weapon into P1's
# inventory (player+0x384 kind, +0x385 ammo), hold gas+Z, dump full RDRAM.
cd /tmp/m64-battle
N=python3
$N nav.py start; sleep 14
$N nav.py load /tmp/m64-battle/battle_start.st; sleep 2
$N nav.py hold 0 0x80 1 0x80; sleep 1.5
for k in 0 1 2 3 4 5 6 7; do
  $N nav.py poke 80152B9C 0$k"05"
  sleep 0.3
  $N nav.py hold 0 0xA0 1 0x80          # P1: gas + Z (fire), P2: gas
  sleep 0.5
  $N nav.py dump /tmp/m64-battle/cap/k${k}_a.bin
  sleep 0.4
  $N nav.py dump /tmp/m64-battle/cap/k${k}_b.bin
  $N nav.py shot /tmp/m64-battle/cap/k${k}.png
  $N nav.py hold 0 0x80 1 0x80
  sleep 1.0
  $N nav.py dump /tmp/m64-battle/cap/k${k}_c.bin
done
$N nav.py quit
echo capture-done
