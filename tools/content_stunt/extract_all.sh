#!/bin/bash
# Stunt arenas + obstacle course recipe (docs/053). Step 1 needs the private
# emulator copy in /tmp/m64-stunt (m64c + m64fakeinput.dylib built by
# emu/build.sh, savestate states/tracksel.st at SELECT TRACK).
#   ./extract_all.sh capture   # race dumps + same-frame screenshots (t02/t04/t08)
#   ./extract_all.sh rice      # one Rice texture-dump session per arena (+ obstacle1_b / stunt4_b straight drives)
#   ./extract_all.sh export    # app JSON/RGBA + PNG + GLB + report.json (Rice verdicts)
#   ./extract_all.sh validate  # game-camera renders vs emulator frames, GLB-vs-JSON pixel diffs
#   ./test.sh
# Track indices 14-17 = STUNT 1-4 (loaded through real STUNT mode, SELECT MODE
# item 4: STUNT 2-4 hang from SINGLE RACE), 18 = OBSTACLE (SINGLE RACE).
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
cd "$HERE"
D="${STUNT_DUMPS:-/tmp/m64-stunt/dumps}"
U="$HOME/Library/Application Support/Mupen64plus/texture_dump/Rush 2049"
TD="/tmp/m64-stunt/home/Library/Application Support/Mupen64Plus/texture_dump"
SET="14:stunt1:STUNT1:4 15:stunt2:STUNT2:4 16:stunt3:STUNT3:4 17:stunt4:STUNT4:4 18:obstacle1:OBSTACLE1:-"
ONLY="${2:-}"
for t in $SET; do IFS=: read idx name id mode <<<"$t"
  [ -n "$ONLY" ] && [ "$ONLY" != "$name" ] && continue
  M=(); [ "$mode" != "-" ] && M=(--mode "$mode")
  case "${1:-}" in
  capture) python3 capture.py "$idx" "$name" "${M[@]}" ;;
  rice)
    for v in a b; do
      [ $v = b ] && [ "$name" != obstacle1 ] && [ "$name" != stunt4 ] && continue
      rm -rf "$TD"
      if [ $v = a ]; then python3 capture.py "$idx" "${name}rice" --rice --snaps 2,6 --drive 45 "${M[@]}"; dst="$name"
      else S=100; [ "$name" = stunt4 ] && S=60; python3 capture.py "$idx" "${name}riceb" --rice --snaps 2 --drive $S --straight "${M[@]}"; dst="${name}_b"; fi
      rm -rf "/tmp/m64-stunt/rice/$dst"; mkdir -p /tmp/m64-stunt/rice; mv "$TD/Rush 2049" "/tmp/m64-stunt/rice/$dst"
    done ;;
  export)
    R=(); for r in /tmp/m64-stunt/rice/"$name" /tmp/m64-stunt/rice/"$name"_*; do [ -d "$r" ] && R+=(--rice "$r"); done
    [ -d "$U" ] && R+=(--rice "$U")
    python3 export.py "$D/${name}_t08.bin" "$id" "$name" "${R[@]}" ;;
  validate) /opt/homebrew/bin/python3.13 validate_render.py "$name" ;;
  *) echo "usage: $0 capture|rice|export|validate [name]"; exit 2 ;;
  esac
done
[ "${1:-}" = validate ] && /opt/homebrew/bin/python3.13 glb_compare.py ${ONLY:+$ONLY}
exit 0
