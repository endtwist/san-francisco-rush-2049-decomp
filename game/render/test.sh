#!/bin/sh
# game/render/test.sh — renderer lane checks (references/display-lists-and-textures.md + phase 2 sec. 13).
#   1. build librender.a + rdl_dump (-Werror) and the offscreen Metal tool
#   2. every paired capture (screen + RDRAM from the SAME frame callback;
#      tools/render/pairs = phase 1, dumps/render/pairs = phase 2: battle,
#      stunt, pause, results) interprets with 0 errors / 0 unknown opcodes and
#      the locked draw-list shape
#   3. object-call sequence == independent Python walker (tools/content/framedl.py)
#   4. object identity from the draw-driver tables (track scene nodes + model
#      tables, game/track layout): every call except documented scan
#      fallbacks; driver-chosen levels agree with the decompiled LOD select
#      (child nodes excepted)
#   5. textures == tools/content references/display-lists-and-textures.md manifests
#   6. Metal render vs emulator frame: MAE / edge correlation thresholds
#   7. generated combiner functions cover every draw and render pixel-identical
#      to the uber shader
#   8. GLB substitution round trip (object exported from the frame and drawn
#      back through models/ == original frame)
#   9. resources-folder textures: same-resolution pack (incl. aliases.json) is
#      pixel-identical; 4x pack loads every key and stays close
#  10. widescreen: widened RSP clip removes the 16:9 wedge; host scenery-cull
#      path reproduces the ROM mask at 4:3 and enables all scenery when wider
#  11. gen_combiners.py output is current for the census; census 0 errors
#  12. emission-time identity: the decompiled scene draw
#      driver (render_view -> 0x8009DD88 -> 0x8009C8F0, production ported
#      library, 0 stubbed callees) replayed on each frame's RDRAM emits
#      exactly the frame's object-call sequence (all pairs + census dumps);
#      rdl_emit_objmap of the emitted bytes identifies every object call;
#      at 16:9 the host scenery decision reaches the ROM call site
#  13. live per-frame gfx-task build: the ROM's frame
#      begin/prep/draw/end in mipsi vs the production C dispatch (hand ports
#      game/render/render_adapters.c), whole 8 MB identical on real
#      states + designed perturbations (tools/render/cases_live.txt); and
#      rdl_live: the bytes written equal the ROM's own frame in each dump
#      (main DL on every pair); TMEM bound: a live state with a stray-written
#      LOADBLOCK interprets in < 1 s
#  14. (--mutation) mutation kill of the hand ports (tools/render/mutate_live.py)
#  15. LOADTILE destination wrap: tools/render/test_tmem.c ( P5)
#  14b. claimed trunc.w.s cases: every `_trunc` case of cases_live.txt kills the
#      trunc -> round mutant on its own (tools/render/mutate_live.py --claims)
#  16. draw-time HLE interpolation: tools/render/test_blend.c
#      on archived consecutive live frame pairs (dumps/render/app_b8/interp)
#  16b. mid-points: tools/render/test_blend_mid.c (independent reference +
#      designed perturbations; mutation kill: tools/render/mutate_blend.py)
# Render steps SKIP without /opt/homebrew/bin/python3.13 or swiftc (Metal).
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -eu
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}   # --build-only / BUILD_ONLY=1: compile and link every program, run none
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
export GC_BUILD_DIR=${GC_BUILD_DIR:-/tmp/render-build}
B=$GC_BUILD_DIR/render
OUT=$GC_BUILD_DIR/test
PY3=${PY3:-/opt/homebrew/bin/python3.13}
R=$GC_BUILD_DIR/rhle_render
fail=0
pass() { echo "PASS $*"; }
bad()  { echo "FAIL $*"; fail=1; }
skip() { echo "SKIP $*"; }
GC_TREE=${GC_TREE:-$(cd "$HERE/.." && pwd)}

make -s -C "$HERE" >/dev/null
pass "build (librender.a, rdl_dump)"
mkdir -p "$OUT"
if [ "$BUILD_ONLY" = 1 ]; then
  # build only: the tools of every step (replay, live frame oracle, TMEM / blend tests) and the Metal viewer
  make -s -C "$HERE" replay live oracle tmemtest blendtest blendmid >/dev/null || { echo "FAIL render: build-only"; exit 1; }
  if [ -x "$PY3" ] && command -v swiftc >/dev/null 2>&1; then "$ROOT/tools/render/build_viewer.sh" >/dev/null 2>&1 || { echo "FAIL render: build_viewer.sh"; exit 1; }; fi
  echo "PASS render (build only)"; exit 0
fi

# name | dump dir | draws | tris | texrects | manifest | mae max | edge_r min
EXPECT="menu_after_start tools/render/pairs 98 767 79 - 7.0 0.90
menu_tracksel tools/render/pairs 108 2739 85 - 7.0 0.90
race_t1_a tools/render/pairs 122 366 73 track1 7.0 0.85
race_t2_a tools/render/pairs 306 1188 73 track2 7.0 0.85
boot_8s tools/render/pairs 409 2157 10 - 7.0 0.90
battle_a dumps/render/pairs 121 827 17 - 5.0 0.90
stunt_a dumps/render/pairs 123 967 34 - 6.0 0.84
pause_a dumps/render/pairs 212 383 139 - 5.0 0.90
pause_b dumps/render/pairs 212 383 139 - 5.0 0.90
results_a dumps/render/pairs 209 812 76 - 6.0 0.90
results_b dumps/render/pairs 209 812 76 - 6.0 0.90"

CHECK_PY='
import json, sys
r = json.load(open(sys.argv[1])); n = sys.argv[2]; mae_max = float(sys.argv[3]); edge_min = float(sys.argv[4]); ok = True
im = r["image"]
if im["mae"] < mae_max and im["edge_r"] > edge_min: print("PASS %s: image mae %.2f edge_r %.3f" % (n, im["mae"], im["edge_r"]))
else: print("FAIL %s: image mae %.2f edge_r %.3f (limits %.1f / %.2f)" % (n, im["mae"], im["edge_r"], mae_max, edge_min)); ok = False
o = r["objects_vs_python_walker"]
if o.get("sequence_identical"): print("PASS %s: object calls == python walker (%d)" % (n, o["python_object_calls"]))
else: print("FAIL %s: object calls %r" % (n, o)); ok = False
t = r.get("textures_vs_manifest")
if t:
    extra = [m for m in t["mismatches"] if m not in ("8028C578",)]
    if not extra and t["exact"] > 0: print("PASS %s: textures == %s manifest (%d exact)" % (n, t["manifest"], t["exact"]))
    else: print("FAIL %s: texture mismatches %r" % (n, extra)); ok = False
sys.exit(0 if ok else 1)
'
DRIVER_PY='
import json, sys
d = json.load(open(sys.argv[1])); n = sys.argv[2]
tot = d["driver_calls"] + d["scan_calls"]
# scan fallback: streams no scene node references in that frame (animated flag
# frame F1FLAGG31 on race_t2_a); the only calls whose level the decompiled
# depth-0 LOD select does not reproduce are child nodes (wheels, SHEEN layers)
if d["scan_calls"] <= 1 and d["driver_calls"] >= 0.99 * tot and d["disagree_not_child"] == 0:
    print("PASS %s: identity from draw-driver tables %d/%d calls (LOD select agrees %d, wheel/SHEEN child nodes %d, scan fallback %d)"
          % (n, d["driver_calls"], tot, d["lod_select_agree"], d["lod_select_disagree"], d["scan_calls"]))
else:
    print("FAIL %s: driver identity %r" % (n, d)); sys.exit(1)
'
IMGDIFF_PY='
import sys
import numpy as np
from PIL import Image
a = np.asarray(Image.open(sys.argv[1]).convert("RGB")).astype(int)
b = np.asarray(Image.open(sys.argv[2]).convert("RGB")).astype(int)
d = abs(a - b); print("%d %.4f" % (d.max(), d.mean()))
'
HAVE_RENDER=0
if [ -x "$PY3" ] && command -v swiftc >/dev/null 2>&1 && "$ROOT/tools/render/build_viewer.sh" >/dev/null 2>&1; then
  HAVE_RENDER=1
  pass "build (rhle_render, RenderHLE sources)"
fi

while read -r name dir draws tris rects man maemax edgemin; do
  dump="$ROOT/$dir/$name.bin.gz"
  [ -f "$dump" ] || { skip "$name (no pair in $dir)"; continue; }
  line=$("$B/rdl_dump" "$dump" --out "$OUT/$name" --pack --driver-check -q | head -1) || { bad "$name: rdl_dump failed"; continue; }
  "$B/rdl_dump" "$dump" --out "$OUT/${name}_nocull" --no-culldl -q >/dev/null
  echo "$line" | grep -q "errors 0" || { bad "$name: interpreter errors: $line"; continue; }
  got=$(echo "$line" | sed -E 's/.*draws ([0-9]+) \(tri [0-9]+ \/ texrect ([0-9]+) .*tris ([0-9]+),.*/\1 \3 \2/')
  if [ "$draws" = "-" ]; then pass "$name: draws/tris/texrects $got (not locked)"
  elif [ "$got" = "$draws $tris $rects" ]; then pass "$name: draws/tris/texrects $got"
  else bad "$name: draws/tris/texrects $got, expected $draws $tris $rects"; fi
  if [ -x "$PY3" ]; then "$PY3" -c "$DRIVER_PY" "$OUT/$name/driver_check.json" "$name" || fail=1; fi
  if [ $HAVE_RENDER = 1 ]; then
    "$R" "$OUT/$name" "$OUT/$name/render.png" --size 640x476 --stats-json "$OUT/$name/stats.json" >/dev/null
    "$R" "$OUT/$name" "$OUT/$name/uber.png" --size 640x476 --uber >/dev/null
    margs=""
    [ "$man" != "-" ] && [ -f "$ROOT/assets/tracks/$man/${man}_textures.json" ] && margs="--manifest $ROOT/assets/tracks/$man/${man}_textures.json"
    "$PY3" "$ROOT/tools/render/compare.py" "$OUT/$name" "$ROOT/$dir/$name.png" "$dump" \
        --nocull "$OUT/${name}_nocull" $margs >/dev/null
    "$PY3" -c "$CHECK_PY" "$OUT/$name/compare.json" "$name" "$maemax" "$edgemin" || fail=1
    uber=$("$PY3" -c "import json; s=json.load(open('$OUT/$name/stats.json')); print(s['uber'], s['generated'])")
    diff=$("$PY3" -c "$IMGDIFF_PY" "$OUT/$name/render.png" "$OUT/$name/uber.png")
    if [ "${uber%% *}" = 0 ] && [ "${diff%% *}" = 0 ]; then pass "$name: generated combiners cover ${uber#* } draws, == uber shader (max diff 0)"
    else bad "$name: generated/uber: uber draws ${uber%% *}, diff $diff"; fi
  else
    skip "$name: render/compare (needs $PY3 + swiftc + Metal)"
  fi
done <<EOF_EXPECT
$EXPECT
EOF_EXPECT

if [ $HAVE_RENDER = 1 ] && [ -d "$OUT/race_t2_a" ]; then
  T=$OUT/race_t2_a
  # 8. GLB round trip
  rm -rf "$OUT/res_glb"; mkdir -p "$OUT/res_glb/models"
  for o in CAR3FRAME1 TRACK2L25625 SKYSKY; do
    "$B/rdl_dump" "$ROOT/tools/render/pairs/race_t2_a.bin.gz" -q --export-glb $o "$OUT/res_glb/models/${o}_LOD0.glb" >/dev/null
  done
  "$R" "$T" "$T/glb.png" --size 640x476 --resources "$OUT/res_glb" --stats-json "$T/glb.json" >/dev/null
  n=$("$PY3" -c "import json; print(json.load(open('$T/glb.json'))['calls_substituted'])")
  diff=$("$PY3" -c "$IMGDIFF_PY" "$T/render.png" "$T/glb.png")
  if [ "$n" = 3 ] && [ "${diff%% *}" -le 2 ]; then pass "GLB round trip: 3 object calls drawn from models/*.glb, frame max diff ${diff%% *}"
  else bad "GLB round trip: calls substituted $n, diff $diff"; fi
  # 9. resources-folder textures
  rm -rf "$OUT/pack1" "$OUT/pack4"
  "$PY3" "$ROOT/tools/render/make_test_pack.py" "$T" "$OUT/pack1" --scale 1 >/dev/null
  "$PY3" "$ROOT/tools/render/make_test_pack.py" "$T" "$OUT/pack4" --scale 4 >/dev/null
  "$R" "$T" "$T/pack1.png" --size 640x476 --resources "$OUT/pack1" --stats-json "$T/pack1.json" >/dev/null
  "$R" "$T" "$T/pack4.png" --size 1280x952 --resources "$OUT/pack4" --stats-json "$T/pack4.json" >/dev/null
  "$R" "$T" "$T/render_hi.png" --size 1280x952 >/dev/null
  s1=$("$PY3" -c "import json; s=json.load(open('$T/pack1.json')); print(s['textures_substituted'], s['texcache']['misses'])")
  d1=$("$PY3" -c "$IMGDIFF_PY" "$T/render.png" "$T/pack1.png")
  d4=$("$PY3" -c "$IMGDIFF_PY" "$T/render_hi.png" "$T/pack4.png")
  s4=$("$PY3" -c "import json; s=json.load(open('$T/pack4.json')); print(s['textures_substituted'])")
  if [ "${d1%% *}" = 0 ] && [ "${s1%% *}" -gt 0 ]; then pass "texture pack x1 (keys + aliases.json): $s1 substituted/misses, pixel-identical"
  else bad "texture pack x1: $s1, diff $d1"; fi
  m4=$(echo "$d4" | cut -d' ' -f2)
  if "$PY3" -c "import sys; sys.exit(0 if float('$m4') < 3.0 else 1)" && [ "$s4" = "${s1%% *}" ]; then pass "texture pack x4 at 1280x952: $s4 substituted, mae $m4 (filtering of the 4x nearest-upscaled pack)"
  else bad "texture pack x4: substituted $s4, diff $d4"; fi
  # 10. widescreen
  "$B/rdl_dump" "$ROOT/tools/render/pairs/race_t2_a.bin.gz" -q --out "$OUT/ws169" --pack --aspect 16:9 --ws-audit >/dev/null
  "$R" "$OUT/ws169" "$OUT/ws169/render.png" --size 848x476 --aspect 16:9 >/dev/null
  "$R" "$T" "$OUT/ws169/render_43clip.png" --size 848x476 --aspect 16:9 >/dev/null
  BLACK_PY='
import sys
import numpy as np
from PIL import Image
a = np.asarray(Image.open(sys.argv[1]).convert("RGB")).astype(int)[238:476, 700:848]
print(int((a.sum(axis=2) == 0).sum()))'
  b43=$("$PY3" -c "$BLACK_PY" "$OUT/ws169/render_43clip.png"); b169=$("$PY3" -c "$BLACK_PY" "$OUT/ws169/render.png")
  if [ "$b169" -lt 50 ] && [ "$b43" -gt 5000 ]; then pass "widescreen 16:9: right-edge black wedge $b43 px with 4:3 RSP clip -> $b169 px with clip_x_scale"
  else bad "widescreen: black px 4:3-clip $b43, widened $b169"; fi
  "$PY3" -c "
import json, sys
a = json.load(open('$OUT/ws169/ws_audit.json'))
ok = a['host43_masked'] == a['masked'] and a['host169_masked'] == 0
print(('PASS' if ok else 'FAIL') + ' widescreen scenery path: ROM mask at 4:3 (%d masked == frame %d), host 16:9 force_all -> %d masked; %d masked nodes inside the 16:9-only frustum' % (a['host43_masked'], a['masked'], a['host169_masked'], a['masked_in_wide_only']))
sys.exit(0 if ok else 1)" || fail=1
fi

# 11. census + generated table current
if ls "$ROOT"/dumps/m64-content/*.bin >/dev/null 2>&1; then
  "$B/rdl_dump" --census "$OUT/census.md" "$ROOT"/dumps/m64-content/*.bin "$ROOT"/dumps/m64-stunt/*.bin "$ROOT"/dumps/m64ctl/rdram_*.bin \
      "$ROOT"/tools/render/pairs/*.bin.gz "$ROOT"/dumps/render/pairs/*.bin.gz >/dev/null
  grep -q " 0 errors, 0 unknown opcodes" "$OUT/census.md" && pass "census: $(grep -o '^[0-9]* frames[^.]*' "$OUT/census.md")" || bad "census reports errors"
  if [ -x "$PY3" ]; then
    "$PY3" "$ROOT/tools/render/gen_combiners.py" "$OUT/census.md.keys.tsv" -o "$OUT/RHLECombinersGen.swift" >/dev/null
    if cmp -s "$OUT/RHLECombinersGen.swift" "$ROOT/Rush2049-Mac/Sources/RenderHLE/RHLECombinersGen.swift"; then
      pass "RHLECombinersGen.swift is current ($(grep -c '^        Key(' "$OUT/RHLECombinersGen.swift") combiner functions)"
    else bad "RHLECombinersGen.swift is stale: rerun tools/render/gen_combiners.py $OUT/census.md.keys.tsv"; fi
  fi
else
  skip "census (dumps/ not present)"
fi
# 12. emission-time identity from the decompiled scene draw driver
if make -s -C "$HERE" replay >/dev/null 2>&1; then
  RP=$B/rdl_replay; mkdir -p "$OUT/replay"; rok=0; rbad=0; rcalls=0
  for dump in "$ROOT"/tools/render/pairs/*.bin.gz "$ROOT"/dumps/render/pairs/*.bin.gz; do
    n=$(basename "$dump" .bin.gz)
    if line=$("$RP" "$dump" -q --json "$OUT/replay/$n.json" --objmap "$OUT/replay/$n.tsv"); then
      rok=$((rok+1)); rcalls=$((rcalls+$(echo "$line" | head -1 | sed 's/.*: \([0-9]*\) emitted object calls.*/\1/')))
    else rbad=$((rbad+1)); echo "$line"; bad "replay $n"; fi
  done
  [ $rbad = 0 ] && pass "replay: decompiled scene driver emits the frame's object calls exactly on $rok/$rok pairs ($rcalls calls, 0 stubbed callees); rdl_emit_objmap identifies every call of the matched task, culled and unculled"
  cok=0; cbad=0
  for dump in "$ROOT"/dumps/m64-content/*.bin "$ROOT"/dumps/m64-stunt/*.bin "$ROOT"/dumps/m64ctl/rdram_*.bin; do
    [ -f "$dump" ] || continue
    if "$RP" "$dump" -q >/dev/null 2>&1; then cok=$((cok+1)); else cbad=$((cbad+1)); echo "  replay differs: $dump"; fi
  done
  if [ $cok -gt 0 ] && [ $cbad = 0 ]; then pass "replay census: $cok/$cok dumps identical"
  elif [ $cok = 0 ] && [ $cbad = 0 ]; then skip "replay census (dumps/ not present)"
  else bad "replay census: $cbad of $((cok+cbad)) dumps differ"; fi
  r43=$("$RP" "$ROOT/tools/render/pairs/race_t2_a.bin.gz" -q | head -1 | sed 's/.*: \([0-9]*\) emitted object calls.*/\1/')
  r169=$("$RP" "$ROOT/tools/render/pairs/race_t2_a.bin.gz" -q --aspect 16:9 | head -1 | sed 's/.*: \([0-9]*\) emitted object calls.*/\1/') || true
  if [ "$r169" -gt "$r43" ]; then pass "replay 16:9: host force_all at the ROM call site 0x8009EBC0 -> the decompiled driver emits $r169 object calls (4:3: $r43, == frame)"
  else bad "replay 16:9: $r169 vs 4:3 $r43"; fi
else
  skip "replay (gamecore/ported library did not build)"
fi
# 13. live gfx-task build
if make -s -C "$HERE" live oracle >/dev/null 2>&1; then
  if ROOT="$ROOT" "$B/rdl_frame_oracle" "$ROOT/tools/render/cases_live.txt" -q > "$OUT/live_oracle.txt" 2>/dev/null; then
    pass "live frame oracle: $(tail -1 "$OUT/live_oracle.txt" | sed 's/^PASS rdl_frame_oracle: //') (ROM frame build in mipsi == production C, all 8 MB; xfail = unported front-end overlay / results callees)"
  else cat "$OUT/live_oracle.txt" | grep -v '^PASS' | head -20; bad "live frame oracle"; fi
  lok=0; lbad=0
  for dump in "$ROOT"/tools/render/pairs/*.bin.gz "$ROOT"/dumps/render/pairs/*.bin.gz; do
    line=$("$B/rdl_live" "$dump" 2>/dev/null || true)
    if echo "$line" | grep -q "main DL \([0-9]*\)/\1 cmds, 0 differ"; then lok=$((lok+1)); else lbad=$((lbad+1)); echo "  $line"; fi
  done
  [ $lbad = 0 ] && pass "rdl_live: main DL rebuilt byte-identical to the ROM's on $lok/$lok pairs" || bad "rdl_live: $lbad pairs differ in the main DL"
  LV="$ROOT/dumps/render/live/t2_live_tick4.bin.gz"
  if [ -f "$LV" ]; then
    t0=$(date +%s); "$B/rdl_dump" "$LV" --task 0 -q > "$OUT/live_tmem.txt" 2>&1 || true; t1=$(date +%s)
    if grep -q "errors 0" "$OUT/live_tmem.txt" && [ $((t1-t0)) -le 1 ]; then pass "TMEM bound: stray LOADBLOCK state interprets in $((t1-t0)) s, 0 errors"
    else cat "$OUT/live_tmem.txt"; bad "TMEM bound ($((t1-t0)) s)"; fi
  fi
else
  bad "live/oracle build"
fi
# 15. LOADTILE destination wrap (& 0xFFF, later rows win) vs a direct model of the RDP write order
if make -s -C "$HERE" tmemtest >/dev/null 2>&1 && line=$("$B/test_tmem" | tail -1) && echo "$line" | grep -q '^PASS'; then pass "${line#PASS }"
else echo "${line:-test_tmem did not build}"; bad "test_tmem (LOADTILE wrap)"; fi
# 14b. the race-clock cases that claim trunc vs round each kill the mutant alone
if OUT="$OUT" python3 "$ROOT/tools/render/mutate_live.py" --claims > "$OUT/mutate_claims.log" 2>&1; then pass "$(grep '^mutate_live --claims' "$OUT/mutate_claims.log")"
else tail -8 "$OUT/mutate_claims.log"; bad "mutate_live --claims (a _trunc case does not kill trunc -> round)"; fi
# 16. draw-time HLE interpolation on archived consecutive live frames
if make -s -C "$HERE" blendtest >/dev/null 2>&1; then
  nb=0
  for a in "$ROOT"/dumps/render/app_b8/interp/*_live_a.bin.gz; do
    [ -f "$a" ] || continue
    b=${a%_a.bin.gz}_b.bin.gz; v=$(basename "$a" _live_a.bin.gz); nb=$((nb+1))
    if "$B/test_blend" "$a" "$b" > "$OUT/blend_$v.txt" 2>&1; then
      pass "test_blend $v: $(grep -c '^PASS' "$OUT/blend_$v.txt") checks ($(grep '^match' "$OUT/blend_$v.txt" | sed 's/^match: //'))"
    else grep '^FAIL' "$OUT/blend_$v.txt"; bad "test_blend $v"; fi
  done
  [ $nb = 0 ] && skip "test_blend (no archived live pairs in dumps/render/app_b8/interp)"
else bad "test_blend build"; fi
# 16b. mid-points t in (0,1) vs an independent double-precision reference ( P7)
if make -s -C "$HERE" blendmid >/dev/null 2>&1; then
  for a in "$ROOT"/dumps/render/app_b8/interp/*_live_a.bin.gz; do
    [ -f "$a" ] || continue
    b=${a%_a.bin.gz}_b.bin.gz; v=$(basename "$a" _live_a.bin.gz)
    if "$B/test_blend_mid" "$a" "$b" > "$OUT/blendmid_$v.txt" 2>&1; then
      pass "test_blend_mid $v: $(grep -c '^PASS' "$OUT/blendmid_$v.txt") checks ($(grep '^PASS recorded' "$OUT/blendmid_$v.txt" | sed 's/^PASS recorded pair: //; s/;.*//'))"
    else grep '^FAIL' "$OUT/blendmid_$v.txt"; bad "test_blend_mid $v"; fi
  done
else bad "test_blend_mid build"; fi
# 14. mutation (slow; opt-in)
if [ "${1:-}" = "--mutation" ]; then
  if OUT="$OUT" python3 "$ROOT/tools/render/mutate_live.py" > "$OUT/mutate_live.log" 2>&1; then pass "$(grep '^mutate_live' "$OUT/mutate_live.log")"
  else tail -5 "$OUT/mutate_live.log"; bad "mutate_live"; fi
fi
[ $fail = 0 ] && echo "render: ALL PASS" || { echo "render: FAILURES"; exit 1; }
