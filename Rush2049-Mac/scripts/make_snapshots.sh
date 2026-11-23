#!/bin/bash
# Rush2049-Mac/scripts/make_snapshots.sh — builds the RAM-snapshot TEST FIXTURES
# dumps/standalone/fixtures/start/snap_*.gz (references/rom-and-resources.md: the app has no start
# snapshots any more; it starts every venue from the game's own code. These images
# feed development oracles only, e.g. tools/gate/main_thread_oracle.sh)
# from in-race RDRAM dumps captured from the real ROM in mupen64plus by other
# workstreams (read-only inputs;  lists provenance per venue):
#   /tmp/m64-content/dumps   (references/tracks-and-roads.md: car_NN_race = Track 1 start grid, car NN;
#                             trackN_race, battleN_race)
#   /tmp/m64-stunt/dumps     (references/tracks-and-roads.md: stuntN_t02, obstacle1_t02)
#   /tmp/m64ctl/rdram_T4.bin (Track 4 in race)
# Output: de-swapped 8 MB images, gzip -9. Track 1 car variants are stored as
# XOR against the car_00 image (snap_t1_car00.gz) -> snap_t1_carNN.xor.gz.
set -euo pipefail
APP="$(cd "$(dirname "$0")/.." && pwd)"
GC="$(cd "$APP/../game" && pwd)"
B="${GC_BUILD_DIR:-/tmp/app-build}/snap"; mkdir -p "$B"
OUT="$APP/../dumps/standalone/fixtures/start"; mkdir -p "$OUT"
cc -O2 -std=c11 -I"$GC/core" "$APP/Tools/snapshot_tool.c" "$GC/core/core.c" "$GC/core/os_shim.c" "$GC/core/pi_map.c" -lz -o "$B/snapshot_tool"
C=/tmp/m64-content/dumps; S=/tmp/m64-stunt/dumps
mk() { "$B/snapshot_tool" "$2" "$B/$1.raw" && gzip -9 -c "$B/$1.raw" > "$OUT/snap_$1.gz" && echo "snap_$1.gz <- $2"; }
mk t1_car00 $C/car_00_race.bin
for n in 01 02 03 04 05 06 07 08 09 10 11 12; do
  "$B/snapshot_tool" $C/car_${n}_race.bin "$B/t1_car$n.raw"
  python3 -I -c "import sys,gzip;a=open(sys.argv[1],'rb').read();b=open(sys.argv[2],'rb').read();gzip.open(sys.argv[3],'wb',9).write(bytes(x^y for x,y in zip(a,b)))" \
    "$B/t1_car00.raw" "$B/t1_car$n.raw" "$OUT/snap_t1_car$n.xor.gz"
  echo "snap_t1_car$n.xor.gz <- $C/car_${n}_race.bin (xor car00)"
done
for t in 2 3 5 6; do mk track$t $C/track${t}_race.bin; done
mk track4 /tmp/m64ctl/rdram_T4.bin
for t in 1 2 3 4 5 6 7 8; do mk battle$t $C/battle${t}_race.bin; done
for t in 1 2 3 4; do mk stunt$t $S/stunt${t}_t02.bin; done
mk obstacle1 $S/obstacle1_t02.bin
# Main menu with the menu song playing (song 6; references/audio-musyx.md: the native audio
# proof's start state, recorded by tools/audio/rec/run.sh menuwav, archived in
# dumps/musyx/rec/menuwav). The app's menus play their music from this image
# until the game boots through its own spine ( P5).
M=$APP/../dumps/musyx/rec/menuwav/rdram_f02400.bin.gz
gunzip -c "$M" > "$B/menu_music.bin" && mk menu_music "$B/menu_music.bin"
