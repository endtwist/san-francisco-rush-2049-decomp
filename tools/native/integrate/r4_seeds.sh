#!/bin/bash
# tools/native/integrate/r4_seeds.sh -- the round 4 seed generators that r3_seeds.sh does not reach: the specs of the U1 text and options units, which
# name no TEMPLATE address. Run after r3_seeds.sh, from the repository root:
#
#   W=/tmp/native-integrate tools/native/integrate/r4_seeds.sh
#
# audio_options_slide_draw and results_standings_stunt_draw also take inject_in.py: the words their text callee reads, stated by the spec (ins()).
set -u
W=${W:-/tmp/native-integrate}
C=$W/cases
REF=$W/ref/game
T=tools/native/targeted
export DC_CASES=$C
mkdir -p "$C/targeted"

addr_of() { awk -F'\t' -v n="$1" '$1 == n { print $2; exit }' "$W/fnlist.tsv"; }

sc() {        # FUNCTION SPEC [ENTRY]
  fn=$1; spec=$2; shift 2
  a=$(addr_of "$fn")
  echo "== $fn ($a, $spec)"
  python3 $T/seed_cases.py --cases "$C" --ref-tree "$REF" --tree game --fn "$a" --spec "$T/$spec" "$@" 2>&1 | tail -2 | cut -c1-200
}

for p in "options_screen_draw r4_u1_options_screen_draw.py" "text_printf r4_u1_text_printf.py" "video_options_names_layout r4_u1_video_options_names_layout.py" \
         "viewport_setup r4_u1_viewport_setup.py"; do
  set -- $p
  sc $1 $2
done
for p in "audio_options_slide_draw r4_u1_audio_options_slide_draw.py" "results_standings_stunt_draw r4_u1_results_standings_stunt_draw.py"; do
  set -- $p
  sc $1 $2
  a=$(addr_of "$1")
  python3 $T/inject_in.py --cases "$C" --fn "$a" --spec "$T/$2" 2>&1 | tail -2 | cut -c1-200
done
