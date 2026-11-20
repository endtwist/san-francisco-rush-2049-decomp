#!/bin/bash
# tools/native/integrate/r3_seeds.sh -- the seed generators of the converted functions that no session calls (or calls on too few branches), run on the
# reference tree after the recording (step 3 of README.md). Run from the repository root:
#
#   W=/tmp/native-integrate tools/native/integrate/r3_seeds.sh
#
# W holds cases/ (the recording of step 2) and ref/game (the reference tree). Everything written is ROM-derived (the reference records the result of every seed)
# and stays under $W. The order matters only for targeted/<ADDR>.dcc, which every generator appends to or replaces.
set -u
W=${W:-/tmp/native-integrate}
C=$W/cases
REF=$W/ref/game
T=tools/native/targeted
export DC_CASES=$C
mkdir -p "$C/targeted"

sc() {        # FUNCTION SPEC [ENTRY] [extra seed_cases.py options]: one spec through the reference
  fn=$1; spec=$2; shift 2
  echo "== $fn ($spec)"
  python3 $T/seed_cases.py --cases "$C" --ref-tree "$REF" --tree game --fn "$fn" --spec "$T/$spec" "$@" 2>&1 | tail -2 | cut -c1-200
}

# 1. the specs with TEMPLATE + seeds (every lane's r2_*, r3_*, u5r3/*, u6_* file), and the r2u6 entries
python3 tools/native/integrate/tg.py
python3 tools/native/integrate/tg_entries.py
# the spec that needs a recording of another function
HFL_CASES=$C python3 $T/seed_cases.py --cases "$C" --ref-tree "$REF" --tree game --fn 0x8010FCC0 --spec $T/r2_B3/heap_free_locked_tail.py 2>&1 | tail -1

# 2. specs without a TEMPLATE line (named by function and entry here)
sc pak_note_flush_locked r3_u1_pak_note_flush_locked.py --dc-tree game
sc pak_port_flush r3_u1_pak_port_flush.py --dc-tree game
sc prompt_box_title_draw r3_u4_prompt_box_title.py
sc code_string_encode r3u6_code.py
sc stunt_detect_flip r3u6_stunt.py --entry seeds_flip
sc stunt_detect_spin r3u6_stunt.py --entry seeds_spin
sc unl_recompute r3u6_unl.py --entry thresholds
sc prompt_box_mark_done r3_int_prompt_box_mark_done.py
sc prompt_box_mode_clear r3_int_prompt_box_mode_clear.py
sc options_defaults_init r3_int_options_defaults_init.py
sc 0x80109A60 r2_B6_AnimateDot.py          # AnimateDot: the 60k-seed specs of r2_B6 are left to the recorded cases, this one is small
for t in 0 1 2 3; do
  echo "== car_spark_update_tire$t"
  python3 $T/r2_b4_seed.py --cases "$C" --ref-tree "$REF" --fn car_spark_update_tire$t --spec $T/r3_b7_car_spark_update.py --entry seeds_t$t 2>&1 | tail -2 | cut -c1-200
done

# 2b. the U1 specs whose functions call the pak ports directly (dc-inline): the reference tree needs files of their own for those ports (splitref.py, on a copy)
REF2=$W/ref2/game
if [ ! -d "$REF2" ]; then mkdir -p "$W/ref2"; cp -R "$REF" "$REF2"; python3 tools/native/integrate/splitref.py "$REF2"; fi
for p in "pak_note_flush r3_u1_pak_note_flush.py" "pak_error_box r3_u1_pak_error_box.py" "profile_ctrl_config_set r3_u1_profile_ctrl_config_set.py" \
         "profile_progress_erase r3_u1_profile_progress_erase.py" "profile_track_set r3_u1_profile_setters.py"; do
  set -- $p
  echo "== $1"
  python3 $T/seed_cases.py --cases "$C" --ref-tree "$REF2" --tree game --fn $1 --spec $T/$2 --dc-tree game 2>&1 | tail -2 | cut -c1-200
done

# 3. generators with their own command line
python3 $T/b2_cases.py "$C"
python3 $T/u3_cases.py "$C"
python3 $T/frontend1_cases.py "$C"
python3 $T/r2_u3_audio.py --cases "$C" --ref-tree "$REF"
python3 $T/r3_u3_audio.py --cases "$C" --ref-tree "$REF"
mkdir -p "$C/synth"
for s in synth synth2 synth3 synth5; do SYNTH_OUT=$C/synth python3 $T/r1_B3_synth/$s.py; done

# 4. exact seeds (b1_cases, u2_cases, u5_cases): seeds -> the reference records each one (DC_PERTURB_EXACT) -> cases/targeted
for g in b1_cases u2_cases u5_cases; do
  S=$W/seed_$g; rm -rf "$S"; mkdir -p "$S"
  python3 $T/$g.py "$S" > "$S.list" 2>&1
  for a in $(grep -o '0x[0-9A-F]\{8\}' "$S.list" | sort -u); do
    DC_PERTURB_EXACT=1 tools/native/diffcheck --tree "$REF" --cases "$S" --perturb 1 --ref-tree "$REF" --build "$W/dcbuild_ref" -t 20 $a > "$S/$a.out" 2>&1
    [ -s "$S/perturbed/${a#0x}.dcc" ] && cat "$S/perturbed/${a#0x}.dcc" >> "$C/targeted/${a#0x}.dcc"
  done
done

# 5. b8_cases: seeds the reference varies (24 variants of each; the variants are the cases)
B8=$W/cases_b8; rm -rf "$B8"; mkdir -p "$B8"
python3 $T/b8_cases.py "$B8"
for f in "$B8"/b8seed/*.dcc; do
  a=$(basename "$f" .dcc)
  tools/native/diffcheck --tree "$REF" --cases "$B8" --perturb 24 --ref-tree "$REF" --build "$W/dcbuild_ref" -t 20 0x$a > "$B8/$a.out" 2>&1
  [ -s "$B8/perturbed/$a.dcc" ] && cat "$B8/perturbed/$a.dcc" >> "$C/targeted/$a.dcc"
done
