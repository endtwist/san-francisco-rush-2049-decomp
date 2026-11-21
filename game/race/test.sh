#!/bin/bash
# game/race validation: replay of a real emulator race.
# Fixture replay always runs; the full 6,900-frame trace replay runs if
# dumps/race/trace_race1.bin exists (otherwise prints SKIP for that part).
# Then the ROM-vs-C oracle runs (always; fixture fixtures/oracle_base.fix).
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -e
D=$(cd "$(dirname "$0")" && pwd)
# captures archived under dumps/race/ (copies of /tmp/m64-race, references/race-rules.md)
DUMPS_RACE=${DUMPS_RACE:-$(cd "$D/../.." && pwd)/dumps/race}
B=${TMPDIR:-/tmp}/gc_race_test.$$
CC=${CC:-cc}
# race.c keeps ROM stack frames on the pp_rt shadow stack (race_rank_update):
# pp_registry.c provides the scratch memory, pp_fallback_stub.c the (unused) call fallback
PPRT="$D/../runtime/pp_registry.c $D/../runtime/pp_fallback_stub.c $D/test/pp_empty_registry.c"
PPINC="-I$D/../core -I$D/.. -I$D/../runtime"
G=$(cd "$D/.." && pwd)
. "$G/native_branch.sh"
if native_mixed; then
  native_defer "fixture replay and oracle_race link race.c, which calls the converted race_car_tracked / race_car_snapshot (native state)"
  rc=0; rc2=0
else
$CC -std=gnu11 -O2 -ffp-contract=off -Wall -Wextra $PPINC -o "$B" \
    "$D/test_race.c" "$D/race.c" $PPRT "$D/../core/core.c" "$D/../core/os_shim.c" -lm
set +e
# arg 5: the autopilot-driven human race (references/race-rules.md: lap-time records, splits, human finish)
"$B" "$D/fixtures/race1_events.fix" "${RACE_TRACE:-$DUMPS_RACE/trace_race1.bin}" "$D/fixtures/attract_events.fix" "${RACE_ATTRACT_TRACE:-$DUMPS_RACE/trace_attract.bin}" \
    "${RACE_HUMAN_TRACE:-$DUMPS_RACE/trace_human_auto.bin}"; rc=$?
rm -f "$B"
# ROM-vs-C differential oracle (test/oracle_race.c): race_passed_checkpoint and
# race_rank_update run as original MIPS (mipsi) and as C on synthetic states.
set -e
$CC -std=gnu11 -O2 -ffp-contract=off -Wall -Wextra $PPINC -o "$B.orc" \
    "$D/test/oracle_race.c" "$D/test/mipsi.c" "$D/race.c" $PPRT "$D/../core/core.c" "$D/../core/os_shim.c" -lm
set +e
# two base states: Track 1 player race (oracle_base.fix)
# and Track 2 (oracle_track2.fix, cut by `oracle_race --make` from
# dumps/m64-content/track2_race.bin); ROM branch coverage is printed per run
"$B.orc" "$D/fixtures/oracle_base.fix"; rc2=$?
"$B.orc" "$D/fixtures/oracle_track2.fix" || rc2=1
rm -f "$B.orc"
fi
# references/car-physics.md: ROM-vs-C oracle of the racebattle hand ports with no generated twin
# (sim step 0x800E6AF8, ...): real emulator states from dumps/ + designed
# perturbations (test/cases_sim_*.txt), branch coverage; --mutation (env
# RACE_MUTATION=1) also runs the mutation check (test/mutate_hand.py).
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}/race
mkdir -p "$GCB"
G=$(cd "$D/.." && pwd)
# references/race-rules.md hand ports (each with a Target row in test/race_hand_targets.inc)
RACE_HAND_SRCS="$D/race.c $D/branch.c $D/replay.c $D/race_modes.c $D/respawn.c $D/race_frame.c $D/player_update.c $D/race_init.c $D/stunt_frame.c $D/drone_catchup.c $D/race_state.c $D/race_countdown.c"
export DUMPS=${DUMPS:-$(cd "$G/.." && pwd)/dumps}
. "$G/native_branch.sh"
if native_mixed; then
  native_defer "race hand-port oracle (oracle_hand) links race_countdown.c, which is converted and reads the native state"
  rc3=0
else
set -e
$CC -O2 -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -Wall -Wno-unused-parameter \
    -I"$G" -I"$G/core" -I"$G/runtime" -o "$GCB/oracle_hand" \
    -I"$D/test" "$D/test/oracle_hand.c" "$D/sim_step.c" $RACE_HAND_SRCS "$G/runtime/pp_registry.c" "$G/runtime/pp_fallback_rom.c" \
    "$G/runtime/mipsi.c" "$G/core/core.c" "$G/core/os_shim.c" -lz -lm
set +e
cat "$D"/test/cases_sim_*.txt "$D"/test/cases_race_*.txt >"$GCB/cases_hand.txt"
"$GCB/oracle_hand" "$GCB/cases_hand.txt" -c "$GCB/branches_unexecuted.txt" | grep -v '^INVALID'; rc3=${PIPESTATUS[0]}
fi
rc4=0
if [ "${RACE_MUTATION:-0}" = 1 ] && ! native_mixed; then
  # one mutate_hand.py run per hand-port file; --max high
  # enough to mutate every site of the largest file (respawn.c)
  # race.c under oracle_hand: 0x800ECC18 and 0x800D1CE0 with their call
  # trampolines (the rest of race.c is oracle_race's, below)
  GC_BUILD_DIR="$GCB" python3 "$D/test/mutate_hand.py" "$D/race.c" "$GCB/cases_hand.txt" --target distance_update,finish_place \
      --funcs race_distance_update,call_branch_remap,race_finish_place,call_music_get,call_music_set --max 3000 || rc4=1
  for spec in sim_step.c:sim_step branch.c:branch_remap,branch_map replay.c:replay_step \
              race_modes.c:route_progress respawn.c:respawn_place,car_reset race_frame.c:frame_players,frame_update \
              player_update.c:player_update race_init.c:race_init stunt_frame.c:stunt_frame \
              drone_catchup.c:drone_catchup race_state.c:race_state race_countdown.c:countdown,go_reset,time_limit; do
    GC_BUILD_DIR="$GCB" python3 "$D/test/mutate_hand.py" "$D/${spec%%:*}" "$GCB/cases_hand.txt" --target "${spec#*:}" --max 3000 || rc4=1
  done
  # race.c functions validated by oracle_race (0x800D24C8, 0x800D1AB0 and the C callees)
  GC_BUILD_DIR="$GCB" python3 "$D/test/mutate_race.py" race_passed_checkpoint,race_rank_update,race_finish_place,race_lap_time_record,race_split_time || rc4=1
fi
# references/race-rules.md (load10 lane): ROM-vs-C oracle of the race-load hand ports (race_load.c) and the
# race-frame port 0x800AEB54 (load_frame.c) on the
# real-menu emulator captures dumps/load10/emu (SKIP lines when absent), designed
# perturbations, branch coverage; RACE_MUTATION=1 also runs test/mutate_load.py per port.
# Then the first-race-frame key structures of the app's standalone start vs the emulator
# (tools/gate/first_frame_keys.sh: SKIP without the captures).
if native_mixed; then
  native_defer "race-load oracle (oracle_load) links race_load.c and load_frame.c, which call the converted res_slot_release / trk_edge_near (native state)"
  rc5=0
else
set -e
$CC -O2 -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -Wall -Wno-unused-parameter \
    -I"$G" -I"$G/core" -I"$G/runtime" -o "$GCB/oracle_load" "$D/test/oracle_load.c" "$D/race_load.c" "$D/load_frame.c" \
    "$G/runtime/pp_registry.c" "$G/runtime/pp_fallback_rom.c" "$G/runtime/mipsi.c" "$G/core/core.c" "$G/core/os_shim.c" -lz -lm
set +e
cat "$D"/test/cases_load_*.txt >"$GCB/cases_load.txt"
rc5=0
if [ -f "$DUMPS/load10/emu/v00_grid.bin.gz" ]; then
  perl -e 'alarm shift; exec @ARGV' 1800 "$GCB/oracle_load" "$GCB/cases_load.txt" -i "$G/tests/oracle/test/ipa_maps.txt" -c "$GCB/branches_unexecuted_load.txt" | grep -v '^INVALID'; rc5=${PIPESTATUS[0]}
  if [ "${RACE_MUTATION:-0}" = 1 ]; then
    for spec in slots_reset:race_load_slots_reset,spin_gfx_count venue:race_load_venue,vt_req ghosts:race_load_ghosts \
                cmp_name:race_load_cmp_name cmp_name4:race_load_cmp_name4 slot_release:race_load_slot_release; do
      GC_BUILD_DIR="$GCB" python3 "$D/test/mutate_load.py" "$GCB/cases_load.txt" --target "${spec%%:*}" --funcs "${spec#*:}" --max 400 || rc4=1
    done
    GC_BUILD_DIR="$GCB" python3 "$D/test/mutate_load.py" "$GCB/cases_load.txt" --src "$D/load_frame.c" --target visibility --funcs race_frame_human_visibility || rc4=1
    GC_BUILD_DIR="$GCB" python3 "$D/test/mutate_load.py" "$GCB/cases_load.txt" --src "$D/load_frame.c" --target edge_near --funcs trk_edge_near || rc4=1
  fi
else
  echo "SKIP oracle_load: no captures in $DUMPS/load10/emu (development data)"
fi
fi
if native_mixed; then native_defer "first-frame key structures: the playable runner plays the production ports on the mirror"; rc6=0
else GC_BUILD_DIR="$GCB/keys-build" bash "$G/../tools/gate/first_frame_keys.sh"; rc6=$?; fi
# references/race-rules.md (raceframe lane): ROM-vs-C oracle of the race-frame ports rf_*.c (0x800C0AC0,
# 0x800C04CC, 0x800C00E0, 0x800DFBA0, 0x800DFB08, 0x8008C884) on dumps/load10/emu +
# dumps/crash10/states (SKIP when absent) and designed perturbations; RACE_MUTATION=1 adds
# the all-sites mutation check (rftest/mutate_rf.py).
if native_mixed; then
  native_defer "raceframe oracle (rftest) links rf_sound.c, whose rf_car_surface_layers is converted and reads the native state"
  rc7=0
else
RF_MUTATION=${RACE_MUTATION:-0} GC_BUILD_DIR="${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}" bash "$D/rftest/run_rf.sh"; rc7=$?
fi
[ $rc -eq 0 ] && [ $rc2 -eq 0 ] && [ $rc3 -eq 0 ] && [ $rc4 -eq 0 ] && [ $rc5 -eq 0 ] && [ $rc6 -eq 0 ] && [ $rc7 -eq 0 ]
