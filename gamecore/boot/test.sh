#!/bin/bash
# gamecore/boot/test.sh — boot lane validation (docs/072):
#  1. ROM-vs-C oracle of the boot hand ports (test/oracle_boot.c) on real
#     emulator states + designed perturbations (test/cases_boot.txt),
#     ROM branch coverage per function (uncovered outcomes -> $OUT/branches_unexecuted.txt);
#  2. BOOT_MUTATION=1: mutation check (test/mutate_boot.py) — every mutant of a
#     hand port must be killed by the cases;
#  3. the playable smoke: the game boots from its own spine for 600 fields
#     (tools/playable/run): frames advance, no thread dies, the stub list is printed.
set -e
D=$(cd "$(dirname "$0")" && pwd)
G=$(cd "$D/.." && pwd)
ROOT=$(cd "$G/.." && pwd)
GCB=${GC_BUILD_DIR:-/tmp/boot-build6}
OUT="$GCB/boot-test"; mkdir -p "$OUT"
export DUMPS=${DUMPS:-$ROOT/dumps}
CF="-O2 -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -Wall -Wno-unused-parameter -Wno-unused-function"
BOOT_SRCS="$D/boot_spine.c $D/boot_sched.c $D/boot_libultra.c $D/boot_vi.c $D/boot_gfx.c $D/boot_frontend.c $D/boot_menu.c $D/boot_players.c $D/boot_mode.c"
cc $CF -I"$G" -I"$G/core" -I"$G/ported/rt" -I"$G/ported" -I"$D" -o "$OUT/oracle_boot" \
   "$D/test/oracle_boot.c" "$D/test/oracle_stubs.c" $BOOT_SRCS "$G/ported/rt/pp_registry.c" "$G/ported/rt/pp_fallback_rom.c" \
   "$G/ported/rt/mipsi.c" "$G/core/core.c" "$G/core/os_shim.c" -lz -lm
set +e
"$OUT/oracle_boot" "$D/test/cases_boot.txt" -c "$OUT/branches_unexecuted.txt" | grep -v '^INVALID'; rc=${PIPESTATUS[0]}
rc2=0
if [ "${BOOT_MUTATION:-0}" = 1 ]; then
  python3 "$D/test/mutate_boot.py" "$OUT/oracle_boot" "$D/test/cases_boot.txt" || rc2=1
fi
# LZSS endpoint globals vs the ROM decoder (needs the ROM: $GC_ROM or the repo's .z64)
rc4=0
ROMF=${GC_ROM:-"$ROOT/San Francisco Rush 2049 (USA).z64"}
if [ -f "$ROMF" ]; then
  cc $CF -w -I"$G" -I"$G/core" -I"$G/ported/rt" -I"$G/ported" -I"$D" -o "$OUT/lzss_check" "$D/test/lzss_check.c" "$D/boot_res.c" "$D/boot_spine.c" \
     "$G/ported/rt/pp_registry.c" "$G/ported/rt/pp_fallback_rom.c" "$G/ported/rt/mipsi.c" "$G/core/core.c" "$G/core/os_shim.c" -lz -lm
  RES="${RUSH_RESOURCES:-$GCB/resources}"
  grep -q 'consumed$' "$RES/data/MANIFEST.txt" 2>/dev/null || python3 "$ROOT/tools/playable/make_resources.py" "$RES" >/dev/null
  "$OUT/lzss_check" "$ROMF" "$RES" "$DUMPS/m64ctl/c1.bin" | tail -1; [ ${PIPESTATUS[0]} -eq 0 ] || rc4=1
else
  echo "SKIP lzss_check: no ROM ($ROMF)"
fi
rc3=0
if [ "${BOOT_SMOKE:-1}" = 1 ]; then
  L=$("$ROOT/tools/playable/run" --fields 600 2>/dev/null | grep -E '^(SUMMARY|DIED)')
  echo "$L"
  echo "$L" | grep -q '^SUMMARY' || rc3=1
  fr=$(echo "$L" | grep -oE ' frames=[0-9]+' | cut -d= -f2)
  [ "${fr:-0}" -gt 100 ] || { echo "FAIL playable smoke: frames=${fr:-?}"; rc3=1; }
fi
[ $rc -eq 0 ] && [ $rc2 -eq 0 ] && [ $rc3 -eq 0 ] && [ $rc4 -eq 0 ] && echo "PASS boot" || { echo "FAIL boot"; exit 1; }
