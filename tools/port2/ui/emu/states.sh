#!/bin/sh
# tools/port2/ui/emu/states.sh — copy (read-only source) savestates other workstreams captured
# into /tmp/m64-w2-ui/states for W2_LOAD_STATE sessions. Missing ones are skipped.
mkdir -p /tmp/m64-w2-ui/states
for s in /tmp/m64-battle/battle_start.st /tmp/m64-battle/modesel_2p.st /tmp/m64-modes/st_stunt_start.st \
         /tmp/m64-modes/st_stunt_track.st /tmp/m64-modes/st_ghost_start.st /tmp/m64-modes/st_player1.st \
         /tmp/m64-race/race_state.st /tmp/m64-hudinput/race.st; do
  [ -f "$s" ] && cp "$s" /tmp/m64-w2-ui/states/$(basename "$(dirname "$s")")_$(basename "$s")
done
ls /tmp/m64-w2-ui/states
