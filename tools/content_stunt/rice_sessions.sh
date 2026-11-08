#!/bin/bash
# One Rice (texture-dumping) session per arena with the private emulator; each
# session's texture_dump is moved to /tmp/m64-stunt/rice/<name>/ so every
# arena's textures are compared against dumps from its OWN session.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
TD="/tmp/m64-stunt/home/Library/Application Support/Mupen64Plus/texture_dump"
mkdir -p /tmp/m64-stunt/rice
for t in ${@:-"14:stunt1:4" "15:stunt2:4" "16:stunt3:4" "17:stunt4:4" "18:obstacle1:-"}; do
  IFS=: read idx name mode <<<"$t"
  rm -rf "$TD"
  M=(); [ "$mode" != "-" ] && M=(--mode "$mode")
  ok=0
  for try in 1 2 3; do
    if python3 "$HERE/capture.py" "$idx" "${name}rice" --rice --snaps 2,6 --drive 45 "${M[@]}"; then ok=1; break; fi
  done
  [ $ok = 1 ] || { echo "FAILED $name"; continue; }
  rm -rf "/tmp/m64-stunt/rice/$name"
  mv "$TD/Rush 2049" "/tmp/m64-stunt/rice/$name"
  echo "rice $name: $(ls "/tmp/m64-stunt/rice/$name"/* | wc -l) files"
done
