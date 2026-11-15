#!/bin/bash
# capture_hit.sh — per-frame RDRAM trace around a battle hit (docs/068 sec. 5).
# Private emulator copy /tmp/m64-battle (tools/battle/emu/README.md), one
# instance. From battle_start.st both players accelerate; P1 gets weapon
# kind $1 (default 4 = homing missile) with 5 ammo; P2 accelerates away for
# $3 s (default 1.5) while P1 waits, then P1 fires from behind;
# every VI frame is dumped for $2 frames (default 150) to /tmp/m64-battle/hit.
# hit_scan.py then picks the frames around the first health drop.
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -e
K=${1:-4}; N=${2:-150}; W=${3:-1.5}; P1H=${4:-0x00}  # $5: P2 pos bytes (12 B hex)
cd /tmp/m64-battle
mkdir -p hit; rm -f hit/h_*.bin
P="python3 nav.py"
$P start; sleep 14
$P load /tmp/m64-battle/battle_start.st; sleep 1.5
$P hold 0 $P1H 1 ${P2H:-0x80}; sleep $W
$P poke 80152B9C 0${K}05
# designed perturbation (docs/068 sec. 5): with $5 set, P2's car (+0x22C pos,
# +0x238 previous) is placed 60 units ahead of P1's start position during
# the countdown, so the shot meets it; the emulator runs everything else.
if [ -n "$5" ]; then $P poke 8014AC84 $5$5; fi
sleep 0.2
$P dumpn /tmp/m64-battle/hit/h $N 1
$P hold 0 $(printf 0x%x $((P1H | 0x20))) 1 0x80; sleep 0.25
$P hold 0 0x80 1 0x80
sleep 6
$P quit
echo capture-hit-done
