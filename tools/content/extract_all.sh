#!/bin/bash
# Full M6 content recipe (docs/050). Step 1 needs the private emulator copy in
# /tmp/m64-content (m64c + m64fakeinput.dylib built from the .c files there,
# savestates states/tracksel.st + states/carsel.st); steps 2-4 only need the dumps.
#   ./extract_all.sh capture   # ~30 min: race dumps for T2,3,5,6, DM1-8, 13 cars (+Rice sessions)
#   ./extract_all.sh export    # ~1 min: app JSON/RGBA + PNG + GLB + report.json
#   ./extract_all.sh validate  # renders vs emulator frames, GLB-vs-JSON pixel diffs
#   ./test.sh                  # regression + integrity suite
# BATTLE 7/8 (DM7/DM8) hang the game when started from SINGLE RACE, so they are
# captured through real BATTLE mode (capture.py battle: SELECT MODE activity
# unlock poke, battle SELECT TRACK). CONTENT_DUMPS/CONTENT_SHOTS (env) redirect
# capture output; D/S below follow them.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
cd "$HERE"
D="${CONTENT_DUMPS:-/tmp/m64-content/dumps}"
S="${CONTENT_SHOTS:-/tmp/m64-content/shots}"
RICE=("--rice" "$HOME/Library/Application Support/Mupen64plus/texture_dump/Rush 2049"
      "--rice" "/tmp/m64-content/home/Library/Application Support/Mupen64Plus/texture_dump/Rush 2049")
# idx:name:ROM id:route   (route: race = SINGLE RACE track select, battle = BATTLE mode)
TRACKS="1:track2:TRACK2:race 2:track3:TRACK3:race 4:track5:TRACK5:race 5:track6:TRACK6:race
6:battle1:DM1:race 7:battle2:DM2:race 8:battle3:DM3:race 9:battle4:DM4:race 10:battle5:DM5:race
11:battle6:DM6:race 12:battle7:DM7:battle 13:battle8:DM8:battle"
ONLY="${2:-}"     # optional: restrict to one track name or car_NN
case "${1:-}" in
capture)
  for t in $TRACKS; do IFS=: read idx name id route <<<"$t"
    [ -n "$ONLY" ] && [ "$ONLY" != "$name" ] && continue
    if [ "$route" = battle ]; then
      python3 capture.py battle "$idx" "$name"
      python3 capture.py battle "$idx" "${name}rice" --rice --secs 14
    else
      python3 capture.py track "$idx" "$name"
      python3 capture.py track "$idx" "${name}rice" --rice --secs 14
    fi
  done
  for c in $(seq 0 12); do n=$(printf car_%02d "$c")
    [ -n "$ONLY" ] && [ "$ONLY" != "$n" ] && continue
    python3 capture.py car "$c"; done ;;
export)
  for t in $TRACKS; do IFS=: read idx name id route <<<"$t"
    [ -n "$ONLY" ] && [ "$ONLY" != "$name" ] && continue
    python3 track_export.py "$D/${name}_race.bin" "$id" "$name" "${RICE[@]}"; done
  for c in $(seq 0 12); do n=$(printf car_%02d "$c")
    [ -n "$ONLY" ] && [ "$ONLY" != "$n" ] && continue
    python3 car_export.py "$D/${n}_race.bin" "$c" "${RICE[@]}"; done ;;
validate)
  for t in $TRACKS; do IFS=: read idx name id route <<<"$t"
    [ -n "$ONLY" ] && [ "$ONLY" != "$name" ] && continue
    /opt/homebrew/bin/python3.13 validate_render.py "$name" "$D/${name}_race.bin" "$S/${name}_race_a.png" --back 16 --up 6; done
  for c in $(seq 0 12); do n=$(printf car_%02d "$c")
    [ -n "$ONLY" ] && [ "$ONLY" != "$n" ] && continue
    /opt/homebrew/bin/python3.13 validate_car.py "$n" "$S/${n}_select.png" "$S/${n}_race_a.png"; done
  /opt/homebrew/bin/python3.13 glb_compare.py ;;
*) echo "usage: $0 capture|export|validate [name]"; exit 2 ;;
esac
