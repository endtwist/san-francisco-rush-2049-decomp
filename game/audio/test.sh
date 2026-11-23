#!/bin/sh
# game/audio/test.sh — validation for the audio workstream.
# Fixture checks (in-repo, always run):
#   rush LZ (func_80004AFC) vs RDRAM-resident MusyX pool/proj/sdir,
#   MusyX ADPCM decode vs reference (HLE) decoder (sample 260),
#   decoded sample 260 vs emulator AI-DAC capture (corr >= 0.99; the capture
#   used the HLE RSP plugin, so this checks sample identity, not the decode).
# Mixer (always): fixtures/mixer_{race,release,multiwrap,clip}_tasks.bin.gz + 7 source mutants
# that must be killed (release decay constant, single-wrap loop, cubic at 48 kHz).
# ROM checks (SKIP if the ROM is missing): every LZ file vs the ROM size
# table, all 195 samples vs reference CRCs, song event parser vs the game's
# own sequencer cursors in 64 RDRAM snapshots, all 12 songs structural parse.
# Exit 0 only if every executed check passes. Runs from any cwd.
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -eu
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}   # --build-only / BUILD_ONLY=1: compile and link every program, run none
HERE=$(cd "$(dirname "$0")" && pwd)
CC=${CC:-cc}
BUILD=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}/audio
mkdir -p "$BUILD"
ROM=${RUSH_ROM:-"/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64"}
CFLAGS="-std=c11 -O2 -Wall -Wextra -ffp-contract=off"
$CC $CFLAGS -o "$BUILD/test_audio" "$HERE/test_audio.c" "$HERE/rush_lz.c" \
    "$HERE/musyx_adpcm.c" "$HERE/musyx_data.c" -lz -lm
[ "$BUILD_ONLY" = 1 ] || "$BUILD/test_audio" "$HERE/fixtures" "$ROM"
# high-level mixer + output bridge: fixture test, always runs
$CC $CFLAGS -std=gnu11 -fwrapv -I"$HERE/../runtime" -I"$HERE/../core" -I"$HERE/.." -o "$BUILD/test_mixer" "$HERE/test_mixer.c" "$HERE/mixer.c" "$HERE/audio_out.c" \
    "$HERE/musyx_adpcm.c" -lz -lm
[ "$BUILD_ONLY" = 1 ] || "$BUILD/test_mixer" "$HERE/fixtures"
# mutant self-check: each mutated copy of mixer.c must make
# test_mixer FAIL, so the fixture checks above really see these properties.
#   decay_F800 / decay_F860: release decay constant 0xF850 changed by one step of 0x10
#   no_release:  release offsets never added
#   single_wrap: loop end crossed at most once per subframe (no modulo)
#   cubic48:     mixer ignores the requested mode (4-point cubic at 48 kHz)
#   sinc_off:    sinc branch never taken
#   no_sat:      the finished mix is not saturated to s16
MB="$BUILD/mutants"
mkdir -p "$MB"
mut() {
  name=$1; shift
  sed "$@" "$HERE/mixer.c" > "$MB/$name.c"
  if cmp -s "$HERE/mixer.c" "$MB/$name.c"; then echo "FAIL mixer mutant $name: sed pattern no longer matches mixer.c"; exit 1; fi
  $CC $CFLAGS -w -I"$HERE" -std=gnu11 -fwrapv -I"$HERE/../runtime" -I"$HERE/../core" -I"$HERE/.." -o "$MB/$name" "$HERE/test_mixer.c" "$MB/$name.c" "$HERE/audio_out.c" "$HERE/musyx_adpcm.c" -lz -lm
  [ "$BUILD_ONLY" = 1 ] && return 0
  if "$MB/$name" "$HERE/fixtures" > "$MB/$name.log" 2>&1; then
    echo "FAIL mixer mutant $name survived (test_mixer passed on it; $MB/$name.log)"; exit 1
  fi
  echo "mixer mutant $name killed: $(grep -m1 '^FAIL' "$MB/$name.log" | cut -c1-120)"
}
mut decay_F800  -e 's#63568\.0 / 65536\.0#63488.0 / 65536.0#'
mut decay_F860  -e 's#63568\.0 / 65536\.0#63584.0 / 65536.0#'
mut no_release  -e 's#m->base\[k\] += m->last\[v\]\[k\];#;#'
mut single_wrap -e 's#if (s->end > s->restart) j = s->restart + (k - s->end) % (s->end - s->restart);#;#'
mut cubic48     -e 's#m->interp = interp_mode;#m->interp = GC_MIX_INTERP_CUBIC;#'
mut sinc_off    -e 's#if (mode == GC_MIX_INTERP_CUBIC) {#if (1) {#'
mut no_sat      -e 's#if (gc_mixer_sat_mode >= 0) y = #if (0) y = #'
if [ "$BUILD_ONLY" = 1 ]; then echo "PASS audio (build only)"; else echo "mixer mutants: 7/7 killed"; fi
