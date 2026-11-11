# 080 — harvest10: real entry captures for reached-but-unproven functions

Lane harvest10. Owned: `tools/harvest/`, the harvest case files
(`gamecore/ported/test/cases_gate_harvest_<shard>.txt`, `gamecore/wave2/<b>/test/cases_gate_harvest_<shard>.txt`),
`dumps/harvest10/` (local, gitignored), `docs/080-*`. Read with docs/059 (oracle gate, evidence levels,
VACUOUS), docs/070 (count), docs/079 (reach map, `tools/coverage/`).

Status: **phase 1 — shared tooling, shards, pilot; batch 11 tooling fixes in sec. 8.** The worklist is split into four shards that run in
parallel (sec. 4); their results go into sec. 6 as they land.

## 1. Problem

~500 functions the real game enters in every session are VACUOUS (the ROM wrote nothing in any
captured context, so the differential proves nothing) or V1 (agree, but < 80 % of the ROM branch
outcomes seen, or one dump). The contexts were mostly parent captures on a few dumps; a function's
rare paths (a wall face, a scene node with a chain index) never ran. harvest10 captures the real
game's own entries of those functions, in the docs/079 scripted sessions, and feeds them to the
same oracles.

## 2. Oracle change: return-value evidence (`gamecore/ported/rt/oracle.c`)

The oracle already compared the return value (v0 masked to the C width, f0, f0:f1; no registry port
returns a 64-bit int, so v1 is never a return register). The evidence rule did not credit it when the
ROM code had a call: "VALIDATED iff the ROM wrote > 0 compared bytes, or the return varies across
differentials and the ROM code has **no non-stack store and no call**". A pure function that calls a
pure helper (`scene_node_visible` -> `scene_chain_visible`, the atan pieces, `entity_name_copy`'s
compare callback, the MusyX 0x800214xx accessors) was VACUOUS by construction.

New rule: **the return varies across differentials and the ROM code has no non-stack store** (calls
allowed). Sound because the ROM wrote 0 bytes in every one of those differentials (else it is
VALIDATED anyway), so the callees wrote nothing either: the varying return is the function's whole
observable output, and it is identical between ROM and port on each. Functions with own stores
still need a writing context. Effect, measured on the full runs (`GC_BUILD_DIR=/tmp/harvest10-build`,
every part's test.sh), functions VACUOUS -> VALIDATED by the rule alone:

| part | flipped | functions |
|---|---|---|
| wave1 | 15 | func_8008C680, func_8008C720, func_8008C768, entity_name_copy, validate_and_call, slot_value_get, entity_state_check, camera_update_c, scene_node_visible, func_800A557C, player_state_get, reverb_setup, audio_channel_alloc, select_screen_update, difficulty_select |
| wave2/musyx | 11 | func_80014E64, func_8001A5D8, func_8001E864, func_8001EDF4, func_800201D0, func_80021150, func_80021428, func_80021448, func_80021468, func_80021488, func_800214A8 |
| wave2/ui | 1 | object_bytes_sum_global |
| wave2/world | 1 | object_bytes23_sum |
| loop, vehicle | 0 | |

`tools/port/report.py` (same build dir): VACUOUS 343 -> **315** (-28), V2+ 652 -> 675, V3 421 -> 422.
Also: `-S` signature lines now carry `ret=` (the REF return value), used by the feeder.

## 3. Tooling (`tools/harvest/`)

| piece | what |
|---|---|
| `worklist.py` | `tools/coverage/data/gaps.tsv` x `evidence.tsv` x `reach/*.tsv` -> `data/worklist.tsv` (VACUOUS first, then V1, each by gap score = feature impact x severity x log calls), `data/worklist_dropped.tsv` (+ why), `shards/<shard>.tsv`. Exclusions: `data/exclude.tsv` (fe10 / load10 / crash10 functions), the ovl1 menu overlay (fe10), lane-level rows with no registry port |
| `emu/caphook.c`, `emu/patch_cap.py`, `emu/build.sh` | entry capture compiled into a private copy of `harness/m64core-dbg` (on top of the cov10 call counter; harness/ is never touched). Core in `/tmp/m64-harvest10`, per shard copy in `/tmp/m64-harvest-<shard>` |
| `tools/coverage/emu/m64cov.c` | the cov10 frontend, extended: with `M64COV_CAPTARGETS` it arms the captures, reports frames / phases / pokes to the hook (optional symbols: the plain cov10 core still works) |
| `capture.py` | per function the sessions where the game enters it most (default 3), runs each session (cov10 scripts, or `tools/harvest/sessions/` first) from power-on in the shard's emulator. Never deletes an earlier run (batch 11): the first run of a session is `<session>/`, every later one `<session>/run-YYYYmmdd-HHMMSS/` (sec. 8) |
| `feed.py` | each capture -> candidate `entry` line, judged ROM vs C by the part's oracle (`-S`); kept only if it agrees and adds evidence; C != ROM -> `dumps/harvest10/<shard>/findings.txt` |
| `eval.py` | reruns the part oracle over all gating lines of the shard's functions; `eval/eval.tsv` before -> after; `eval/branches_<part>.txt` (unexecuted outcomes, input of the next capture round) |
| `run.sh --shard NAME` | capture -> feed -> eval for one shard |
| `slot.sh CMD` | machine-wide heavy-job slots (mkdir locks in `/tmp/harvest-slots`, `HARVEST_SLOTS`, default 4); every emulator session and oracle run of every shard takes one |

### 3.1 What a capture is

The hook runs in `DECLARE_JUMP` of the interpreters (cached interpreter, as cov10). After the delay
slot of a taken call (or a plain `J` tail call) to an armed address, the register file is exactly the
callee's entry state: arguments set, `ra` linked. A capture writes the 8 MB RDRAM (big-endian) and
`rN`/`fN`/`hi`/`lo` — the format of the oracle's `entry NAME DUMP REGS` lines (docs/059). Two kinds:

1. **spread** (live, per session at most `--per-session`, default 4): the first entry from each new call
   site (ra), the first entry of each script phase (frontend, load, race, pause...), then one every 600
   frames; cold functions also at their 8th/64th/512th entry.
2. **guided** (needs the ROM size from `tools/port/data/fninfo.tsv`): one sampled activation per function
   per frame is snapshotted at entry and followed to its return (`jr` to the saved ra with sp back).
   A second hook records every conditional-branch outcome inside the function's own code. The
   snapshot is written (at most 6 per function and session) when the activation took an outcome
   from the function's WANT list (the outcomes no gating line took yet: `eval/branches_*` or the build's
   `branches_unexecuted.txt`), or (VACUOUS functions) was the first that changed RDRAM outside its
   stack, or returned a value not seen before. This is how rare paths are caught: the reach is
   millions of entries per session, the useful ones are a few.

Not deterministic run to run (the end frame of a session varies by a few hundred frames), so a
capture is used directly, never replayed.

### 3.2 Poke rule

A precondition that input cannot reach may be poked by the session script (`poke`/`pokeh`/`pokeb`).
The frontend reports every poke to the hook; the manifest lists, per capture, the pokes made before
it; `feed.py` adds them as `ignore=ADDR:LEN` to the case line, so the poked bytes are never compared
and never counted as ROM-written evidence, and the comment says `poked(precondition)=`. Outputs are
never poked.

### 3.3 Feeding rule (`feed.py`)

Baseline = the function's existing gating lines (the build's `cases_all.txt`, split per hit). A
candidate is kept iff the ROM runs cleanly, the port agrees on every hit, and it adds what the
baseline lacks: ROM-written bytes (none yet, or with new branch outcomes), a new ROM branch outcome,
a return value not seen yet (for functions with no write), or a second dump. Greedy, `--keep` (4)
per function. wave 1 lines get their IPA arguments from the oracle's `-A` capture maps; wave-2 lines
copy `args=` from the function's existing lines. `--prune` deletes unused captures (1.8 MB each).
The files are auto-gating: `gather_cases.py` globs `test/cases_gate*.txt`, and `w2_evidence.sh` now
adds `test/cases_gate_harvest_*.txt` of each wave-2 batch. Without `dumps/harvest10/` the lines SKIP.

## 4. Shards

`python3 tools/harvest/worklist.py` (498 functions: 130 VACUOUS, 368 V1; 12 dropped):

| shard | functions | VACUOUS | V1 | rule |
|---|---|---|---|---|
| walls | 85 | 15 | 70 | track / physics / input / AI / camera / race / math + pins 0x8009DD18, 0x8009DC50, 0x8009D45C, 0x800C3AD0, 0x80094DB0, 0x8010C6C8, 0x800D1248, 0x8008B964, 0x800D52CC |
| musyx | 202 | 72 | 130 | wave2/musyx + the game-side audio subsystem |
| render | 45 | 2 | 43 | render / effects / objects / HUD + pins 0x8009C8F0, 0x80087110, 0x8008705C |
| misc | 166 | 41 | 125 | the rest + pins 0x800B3D18, 0x8009508C, 0x80092C58 |

The class column is the docs/079 class (before the sec. 2 rule).

## 5. Pilot (walls: scene_node_visible, scene_chain_visible, func_8009D45C)

`GC_BUILD_DIR=/tmp/harvest10-build sh tools/harvest/run.sh --shard walls --names scene_node_visible,scene_chain_visible,func_8009D45C`
— 5 sessions (attract, battle2p, race1p, race2p, race4p; 26-69 s each), 62 captures, 6 kept lines, 0 findings.

| function | before | after | evidence |
|---|---|---|---|
| scene_node_visible 0x8009DD18 | VACUOUS, 3/6 outcomes | **V2**, 5/6, 21 dumps | rule (sec. 2) + one guided capture (race2p frame 658) of the rare path where the node has a chain (`lh 22(a0) >= 0` -> scene_chain_visible); the last outcome (chain visible) was not seen |
| scene_chain_visible 0x8009DC50 | VACUOUS, 6/8 | **V2**, 7/8 | rule + one attract capture with a new return value |
| func_8009D45C | V1, 7/14 | V1, 11/14 (78.6 %) | 4 guided captures, each new branch outcomes |

Mutation (`tools/port/mutgate.py --names ... --per 8`, after `gather_cases.py` put the harvest lines
into the build's `cases_all.txt`; archived in `tools/port/data/mutation/wave1.json`):
scene_node_visible 5/6 = 83 % -> **V3**; func_8009D45C 5/7 (stays V1: 78.6 % outcomes);
scene_chain_visible: no mutant measured in this pass (stays V2).

Caution: `mutgate.py --names` REPLACES `$GCB/ported/mutation_gate.json` with just those functions, and
report.py prefers that file over the archive. Move it aside after a `--names` run (the archive keeps
the merged result), or report.py counts V3 from those functions only.

## 6. Results

Count after phase 1 (oracle rule + pilot), `GC_BUILD_DIR=/tmp/harvest10-gate`, full `run_all.sh`
oracles, `tools/port/report.py`: 1604 ported | V2+ 677 | V1 only 459, V2 254, V3 423 | **VACUOUS 314** |
0 FAIL | 13 KFAIL | 141 UNTESTED (docs/070 start: V2+ 652, V3 421, VACUOUS 343).

Per shard: filled as the shards run.

### render

45 functions (2 VACUOUS, 43 V1). `GC_BUILD_DIR=/tmp/harvest-render-build`; eval tables
`dumps/harvest10/render/eval_before/` (baseline), `eval_round1..3/`, `eval/` (final).

**Sessions** (`tools/harvest/sessions/render_*`, input only, no pokes). On a fresh profile SELECT TRACK
D-Right reaches venues 0-3 only (tracks 5-6 locked) and STUNT stays on venue 14; locked venues are unlocked
with the CHEATS-menu ALL TRACKS code (`render_alltracks.inc`, the path of tools/gate/emu/capture_load10.py:
main-menu code record 21, CHEATS item 15, its code, D-Right ON, B). The venue byte s8 0x8014978C was checked
in a race-phase capture of every session:

| session | measured venue | content |
|---|---|---|
| render_crash1 | 0 (TRACK 1) | 5 wall wrecks (`render_crash.inc`, the docs/078 "wall" recipe), reverse, autopilot |
| render_t2 .. render_t6 | 1, 2, 3, 4, 5 | wrecks + autopilot laps + pause; t5/t6 through ALL TRACKS |
| render_3p / render_4p | 14 (STUNT 1, not the intended track: the 3P/4P menu path lands on STUNT) | 3- / 4-way split-screen HUD, wrecks |
| render_stunt2..4 | 15, 16, 17 | ramps, wings, wrecks, results (ALL TRACKS) |
| render_battle1 / 4 / 5..8 | 8 (not 6: the fresh-profile arena cursor), 9, 10..13 | 2P battle, fire, wrecks (battle explosion debris) |
| render_b_* / render_c_* | as the cov10 originals | re-runs of race1p/race2p/race4p/circuit/pakcreate/attract/battle2p under their own names |

**Result** (eval.py, before -> after; 11 + 2 functions newly V2, 0 VACUOUS left):

| class | before | after |
|---|---|---|
| VACUOUS | 2 | 0 |
| V1 | 43 | 32 |
| V2 (eval) | 0 | 13, of which V3 after mutation: 8 |

Moved: func_8009C3F8 VACUOUS -> V2 (3/12 -> 11/12 outcomes, 32 dumps), minimap_render VACUOUS -> V2 (1/10 ->
9/10), particles_update 20/42 -> 37/42 V2 (after the fix below), dust_cloud_effect 10/22 -> 20/22, func_800B7FF8
14/22 -> 20/22, Effects_UpdateEmitters, results_time_display, gfx_setup_fc (all outcomes), func_800F92C8,
func_8008A46C, camera_build_view_matrix, func_800CDA60 / func_800C0828 (no branches; second dump). Big V1 gains
without reaching 80 %: hud_render 31 -> 54/68, object_render 20 -> 67/214, billboard_render 10 -> 27/46,
emitter_update 32 -> 42/72, camera_look_at_point 14 -> 26/38, anim_state_update 35 -> 44/56.
Case lines: `gamecore/ported/test/cases_gate_harvest_render.txt` (65), `gamecore/wave2/world/test/...` (38),
`gamecore/wave2/ui/test/...` (2).

**Port bug found and fixed** (the only finding; 8 FINDING lines, all in the 3P/4P sessions):
`gamecore/wave2/world/overrides/particles_update.c` (0x800B7A40, really the per-player HUD icon task) used
the per-player camera record 0x80150B70 + p*184; the ROM computes p*152 (0x800B7B5C..0x800B7B88:
`((p*5)*4 - p)*8`, the camera array stride 0x98 that battle_hud2.c and the generated track ports use).
Player >= 1 icons differed (176 bytes at 0x80154214.., player 1's icon record). 1P / 2P contexts never
exposed it. After the fix every 3P/4P capture agrees and wave2/world passes 46/46.

**Still stuck** (V1):
- func_8008705C 5/8, track_geometry_process 68/100, func_8008A148 11/16, func_80099B30 3/4: round 1 caught the
  missing outcomes in race2p (guided captures, frontend frames 388-590), but re-running a session under the
  SAME name replaces its directory (capture.py) and those captures were lost; four later re-runs
  (render_b_*, render_c_*) never sampled those activations again. Re-run sessions only under a new name. (Fixed in batch 11, sec. 8: re-runs go to `<session>/run-*/`.)
- high_scores_display, game_results_render, particle_render: every capture is "not run" by the oracle (REF
  invalid / skipped), so no capture can add evidence; not diagnosed further.
- render_display_list 103/194, Input_ProcessGameplayPad 52/114, func_80109468 65/114, race_setup_1 38/74,
  func_80087110 16/40, game_results_render 1/30: the missing outcomes are not taken in any scripted session
  (no capture added an outcome in 5 rounds).
- explosion_effect 24/42, emitter_update 42/72, skid_mark_render 19/38, display_list_flush 34/70: gains, still < 80 %.

**Mutation** (`GC_BUILD_DIR=/tmp/harvest-render-gate`, after that dir's test.sh runs gathered the harvest
lines; `mutgate.py --per 8 --names ...`, its mutation_gate.json moved aside to
`mutation_gate.render_names.json`, the archive keeps the merge): 66/82 killed. **V3 (>= 80 %): 8** —
Effects_UpdateEmitters 8/8, results_time_display 8/8, func_800C0828 8/8, func_800B7FF8 7/8, gfx_setup_fc 7/8,
camera_build_view_matrix 6/7, func_800CDA60 6/7, minimap_render 6/7. Stay V2: func_8009C3F8 6/8, func_8008A46C
2/5, func_800F92C8 2/8 (the survivors are all `<` / `<=` boundary mutants: no capture hits the equality case).
wave2/world (dust_cloud_effect, particles_update): `mutgate_w2.py world --names` measures 0 lines. Its `body()`
looks for the generator's "mechanically ported" marker, which hand overrides do not have. So neither function
can reach V3 through that tool as it is (the archive already held 0/0 for both).

**Gate** (`GC_BUILD_DIR=/tmp/harvest-render-gate`): `gamecore/ported/test.sh` PASS (65 render lines run, 0 FAIL,
12 KFAIL known); `gamecore/wave2/world/test.sh` PASS 46/46, differentials 1302/1302, 0 lines skipped;
`gamecore/wave2/ui/test.sh` PASS (evidence 35 VALIDATED, 1596/1596, 0 skipped).

Commands:
```
GC_BUILD_DIR=/tmp/harvest-render-build sh tools/harvest/run.sh --shard render --prune
GC_BUILD_DIR=/tmp/harvest-render-build python3 tools/harvest/capture.py --shard render --sessions-per-fn 20 \
    [--per-session 8] --sessions render_t2,...      # --sessions-per-fn: else only 3 sessions are armed
GC_BUILD_DIR=/tmp/harvest-render-build sh tools/harvest/run.sh --shard render --steps feed,eval --prune
GC_BUILD_DIR=/tmp/harvest-render-gate sh gamecore/{ported,wave2/world,wave2/ui}/test.sh
GC_BUILD_DIR=/tmp/harvest-render-gate python3 tools/port/mutgate.py --per 8 --jobs 3 --names <V2 wave-1 functions>
```

### 6.x misc

Shard misc: 166 functions (41 VACUOUS, 125 V1; wave1 102, wave2 loop 26 / ui 17 / world 18 / vehicle 3).
Build `GC_BUILD_DIR=/tmp/harvest-misc-build`, gate `/tmp/harvest-misc-gate`.

Sessions: the 14 cov10 scripts (round 1), then new harvest scripts `tools/harvest/sessions/misc_*`:
`misc_race3p` (3P split screen, the docs/079 multiplayer_4p gap), `misc_pakload` (CREATE PLAYER then
back out and select the player: reaches pak_create 0x800A2D4C, pak flush 0x800A1F18, 0x800CD104),
`misc_pakpoke` (precondition pokes of port 0's pak state 0x80144030: free bytes +0x78 = 0 / 0x800 /
0x7B00, flags +0/+5/+6; sec. 3.2), and round 2 `misc_r2_<s>` (= the cov10 script `<s>` under a new name
so the round-1 captures that gating lines reference survive; guided by the round-1 eval WANT lists).
The null video plugin makes `shot` frames black: the scripts were checked through the `trace.log`
game-state lines only (misc_race3p reaches the 3P race 0x400000 and QUIT; misc_pakpoke backs out to
the title after the first phase, so its later flag phases ran on the title/attract loop).

Eval (`dumps/harvest10/misc/eval/eval.tsv`, before = worklist class):

| before | -> V2 | -> V1 | -> VACUOUS | total |
|---|---|---|---|---|
| VACUOUS | 15 | 7 | 19 | 41 |
| V1 | 34 | 91 | - | 125 |

Case lines: `gamecore/ported/test/cases_gate_harvest_misc.txt` 165, `gamecore/wave2/{loop,ui,world,vehicle}/test/
cases_gate_harvest_misc.txt` 40 / 15 (+2 hand lines) / 49 / 4.

Mutation (`mutgate.py --names` / `mutgate_w2.py --names`, on the gate build; archived by mutarchive,
the `--names` mutation_gate.json files moved aside): wave 1, 38 V2 functions, 179/217 killed (82 %),
**20 V3**: entity_state_check, func_80086A50, func_8008B3A0, func_800A35BC, func_800A8284, func_800A9054,
func_800B4E68, func_800B669C, func_800C2944, func_800C36A0, func_800D1004, func_800E92C8, func_800EAFDC,
func_800F2888, lookup_with_output, player_state_get, slot_value_get, sound_update_channel,
struct_fields_init, time_of_day_select. Below 80 %: entity_name_copy 5/8, func_8008C680 6/8, func_8008C720
0/1, func_8008C768 4/8, func_80094FC4 2/3, func_800A1644 5/7, func_800A3424 6/8, func_800A557C 2/6,
func_800A928C 6/8, func_800AA224 3/6, func_800B4DA4 4/8, func_800C220C 5/7, func_800C2430 2/3,
func_800E8D50 5/7; no mutable executed site: pointer_compare_thunk, input_aux_handler,
scene_cleanup_slots, state_change_preprocess. Wave 2: loop 6 functions 42/43 (98 %): **V3** entity_process_main 8/8, func_80096CA8 6/6,
func_800B5688 8/8, func_800DA0BC 8/8, func_800F87A0 8/8 (world_trigger_activate 4/5 but still V1, 15/20 outcomes);
ui 3 functions 7/15: **V3** object_bytes_sum_global 6/7, func_800DED78 1/8, func_80101D84 no mutant;
world 5 functions 10/14: func_80109F54 6/8, func_801084D4 4/6 (both V1), func_8010221C / func_80108AB0 /
func_800E762C no mutable executed site (stay V2). Shard total after: **V3 26**, V2-not-V3 23, V1 98, VACUOUS 19.

Port bugs found (ROM vs C on real captures) and fixed, each with the ROM evidence in its header:

| function | part | bug | fix |
|---|---|---|---|
| pointer_compare_thunk 0x8009508C, pointer_offset_wrapper 0x8008AD48 | wave1 | the bsearch (0x80092C58) comparators: ROM `jal strcmp` and return its v0 untouched; the decomp types them void, so the port returned 0 = "equal" (the docs/075 race-load bug, so far only worked around by the hand entries race_load_cmp_name/4) | `gamecore/ported/overrides/{pointer_compare_thunk,pointer_offset_wrapper}.c` return the strcmp result, registry ret 'i' (gen/sources.mk, gen/registry.c, gen/manifest.json as gen_all.py writes them); the hand entries in `gamecore/ported/hand/snapfree_adapters.c` follow ('v' -> 'i', regcheck: hand = registry signature). pointer_compare_thunk VACUOUS -> V2 (return varies, no store) |
| world_trigger_activate 0x800EE5DC | wave2/loop | message type 2 toggles 0x801161CC (ROM 0x800EE774); the attempt source toggled 0x80115BCC | `gamecore/wave2/loop/overrides/world_trigger_activate.c` (+ gen/sources.mk, gen/registry.c, choice.txt) |
| func_80109F54 | wave2/world | map-marker record base: ROM 0x80151CE8 + idx*80 (idx = lh 0x80151CEC), floats at +0xC / +0x14; the candidate based it at 0x80151CEC (4 bytes too far) | `gamecore/wave2/world/overrides/func_80109F54.c` |
| func_801084D4 | wave2/world | after each player's 9 time glyphs the ROM calls func_800ED66C(-1.0f) (0x80108A18), resetting 0x80114748 and bit 0x20 of 0x80149B88 after the fade; the candidate dropped the call | `gamecore/wave2/world/overrides/func_801084D4.c` |

All 27 former finding lines of those three wave-2 functions agree after the fixes; the batch suites pass
with their old cases.

Not port bugs: func_8009F058 (wave2/loop, 33 finding lines): its entry lines lacked the IPA argument map
(a0 view, a3 eye, `gamecore/wave2/loop/test/ipa_maps.txt`; feed.py copies `args=` only from existing entry
lines and this function had capture lines only), so the C read the eye pointer from a1; with
`args=a0,a3` all 41 lines agree, and the kept lines carry it. Open: mode_select_handler 0x800DEF68
(wave2/ui, 2 finding lines from misc_r2_cheats / misc_r2_race1p races): the C side leaves a new impact
record in slot 3 of 0x80140808 + p*120 (force / vector / time) that the ROM run does not write; the
callee func_800DED78 reads its threshold from f18 (IPA), but adding `800DED78 a0,a1,a2,f18` to the
runtime map did not remove the difference — not diagnosed; the lines stay in findings.txt, not gating.

Still stuck:
- pak path 0x800A2D4C pak_create, 0x800A1F18 pak flush, 0x800CD104 (wave2/ui unvalidated candidates,
  UNTESTED): misc_pakload captures them, but the REF run spins (fault budget at osRecvMesg 0x80007270 /
  0x800C9B78 even with os=1): the Controller Pak I/O is served by another thread through message queues and
  mipsi has no thread model. The clean-slot early exit of the flush is testable (handle in a2, ROM 0x800A1F1C;
  the candidate's (handle, mode) needs `args=a2,a1`): two hand lines, VACUOUS (return 1, no write). The
  wave-2 ui candidate of 0x800A1F18 also mis-reads its handle from a0 without that map.
- 19 VACUOUS: the pak accessors func_800A3508 (pages of a constant 0x810 note size), func_800A35F8 /
  func_800A361C (flags +5 / +0: the poke phases ran after the script had left the PLAYER screen),
  pointer_offset_wrapper (every captured venue lookup compares equal on the first probe),
  func_80100D24, func_800CDC3C/DDE8/DE88/DED8, func_800CCEFC (constant returns in every reached state),
  void no-write bodies in the reached states (func_800BF01C, func_800FBE30, resource_slot_clear,
  resource_slots_clear_multiple), func_8010C02C, func_8008ABE4, struct_init_and_call, string_copy_format,
  func_800E7DD0 (the ROM wrote nothing in any capture).
- 98 V1: ROM branch outcomes no scripted session reaches (error and rare-state branches; 35 of them at
  >= 70 % outcomes, e.g. game_mode_handler 3/4, player_state_set 3/4, func_800F56E0 92/116).

Commands:
```
GC_BUILD_DIR=/tmp/harvest-misc-build sh tools/harvest/run.sh --shard misc --prune     # round 1 (14 cov10 sessions)
GC_BUILD_DIR=/tmp/harvest-misc-build python3 tools/harvest/capture.py --shard misc --sessions misc_race3p,misc_pakload,misc_pakpoke --jobs 3
GC_BUILD_DIR=/tmp/harvest-misc-build python3 tools/harvest/capture.py --shard misc --names <V1+VACUOUS> \
    --sessions misc_r2_race1p,misc_r2_race2p,misc_r2_circuit,misc_r2_ghost,misc_r2_pakcreate,misc_r2_options,misc_r2_cheats,misc_r2_stunt,misc_r2_practice --sessions-per-fn 9 --jobs 3
GC_BUILD_DIR=/tmp/harvest-misc-build python3 tools/harvest/feed.py --shard misc [--names ...]; python3 tools/harvest/eval.py --shard misc
GC_BUILD_DIR=/tmp/harvest-misc-gate sh gamecore/ported/test.sh; sh gamecore/wave2/{loop,ui,world,vehicle}/test.sh
GC_BUILD_DIR=/tmp/harvest-misc-gate python3 tools/port/mutgate.py --names <wave-1 V2> --per 8     # then move mutation_gate.json aside
GC_BUILD_DIR=/tmp/harvest-misc-gate python3 tools/port/mutgate_w2.py <batch> --names <V2> --per 8
```

### 6.1 walls (85 functions)

| class | worklist | after round 1 | round 2 (62 re-fed names only) |
|---|---|---|---|
| VACUOUS | 15 | 6 | 10 → 4 |
| V1 | 70 | 56 | 52 → 53 |
| V2 | 0 | 23 | 0 → 5 |
| V3 | — | not measured | not measured (see below) |

Round 2 (wrong-way, battle v10/v12, stunt v16, obstacle v18 via CHEATS-menu unlocks, 2P finish;
venues checked from s8 0x8014978C) gave diminishing returns: 5 more V2, 6 fewer VACUOUS.

Port bugs found by ROM-vs-C findings and fixed (ROM addresses in each file header):
* `car_stats_display` 0x800D197C (`gamecore/ported/overrides/car_stats_display.c`): varargs read
  from the port's own frame instead of the caller's o32 stack; checkpoint HUD lap numbers were wrong.
* `menu_controller_remap` 0x800CF69C (wave2/ui override): child route point array at +0xC, not +4;
  faulted on 6 real states.
* `func_800E7134` (wave2/ui override): per-pad analog x/y floats go to 0x80140620+8i / +4; the port
  wrote every pad's x into pad 1's slot.
* Not a port bug: 5 `entity_physics_update` findings came from missing cross-batch IPA maps in
  wave2/vehicle (`80090308 sp+0`); `tools/port2/vehicle/discover.py` now carries them (20 maps).

Stuck, with reasons: `func_800D52CC` is `jr ra; nop`; `input_status_update`'s `bltz a2` is
unreachable (a2 comes from `lbu`), its other outcomes need controller-pak states; `steering_apply`'s
`*a3` store never runs in the game (only call site passes a3 = 0) and is covered by designed `direct`
lines only.

Tooling fixed: `feed.py` keeps earlier kept lines (incl. `direct`) on re-feed and protects referenced
captures on prune. Remaining hazard: `capture.py` deletes a session's directory on re-capture (fixed in batch 11, sec. 8).

Mutation NOT valid yet: the finishing run called `mutgate.py --names` without first running
`gather_cases.py` (sec. 7), so wave 1 reported 0/0 mutants; vehicle `func_8010D680` 2/5. Re-run with
`gather_cases.py` before claiming any V3. Gates (`GC_BUILD_DIR=/tmp/harvest-walls-gate`):
`gamecore/ported/test.sh`, `wave2/vehicle/test.sh`, `wave2/ui/test.sh` all PASS.

### 6.y musyx (202 functions: 187 wave2/musyx, 15 wave 1 game-side audio)

Build `GC_BUILD_DIR=/tmp/harvest-musyx-build`, gate `/tmp/harvest-musyx-gate`. 30 sessions, 4 rounds
(the run was paused once by the owner and resumed from disk; partial session dirs were dropped and
re-captured, kept captures were never re-captured, sec. 6.1's hazard).

**Tooling gap found (fixed in the shard's own wrapper).** `capture.py` arms a *guided* capture only
when `tools/port/data/fninfo.tsv` knows the function's ROM size; fninfo covers the wave-1 images,
so 81 of the shard's targets — the whole per-frame voice engine (func_80021150, func_80020A04,
func_8001E688, func_80012D18, ...) — only ever got spread captures (boot / phase entries) in
rounds 1-2. `tools/harvest/shards/musyx_capture.py` runs `capture.main()` unchanged with the sizes
the wave-2 port headers state (`ROM addr 0x... size N`, gen/ and overrides/; 185 added, fninfo
wins). Rounds 3-4 used it. Other wave-2 shards hit the same gap; fninfo.py could read those headers.

Sessions (`tools/harvest/sessions/musyx_*`): `musyx_jukebox` (AUDIO menu: every song id 0..11 in
turn, ~600 fields each, then music / sfx volume and stereo rows swept both ways), `musyx_crash`
(full throttle into walls at both stick extremes, stop-start, reverse, wrong-sign autopilot),
`musyx_g_*` (guided re-runs under new names of race1p / battle2p / pakcreate / stunt / race4p /
jukebox / crash, and of render's track routes t3, t5, t6, battle5: per-track songs and ambience),
`musyx_ready0` (the poke session below), plus the 14 cov10 sessions. Results and credits screens:
race1p reaches the results screen; no input route to credits is known (docs/063 sec. 11.6).

**Poke (precondition).** `musyx_ready0` sets the MusyX engine-ready flag u8 `0x8002C630` to 0 for
2-4 fields around sound-starting input, then back to 1 (its value in every captured RDRAM after
start-up). Every sound-API entry returns early on 0, which only happens before engine start-up, and
no caller reaches the API then. `ignore=8002C630:1` on every resulting line. Gained the early-return
outcome of func_8001FE58, func_8001FEA4, func_8001FFA0, func_80020174, func_80013D70 (all -> V2).

| | VACUOUS | V1 | V2 |
|---|---|---|---|
| before (worklist class, before the sec. 2 rule) | 72 | 130 | 0 |
| after (`eval.py`) | 33 | 113 | 56 |

Transitions: V1->V2 35, VACUOUS->V2 21, VACUOUS->V1 18, V1->V1 95, VACUOUS->VACUOUS 33 (some of
the VACUOUS->V2 flips, the func_800214xx accessors, are the sec. 2 rule plus the extra dumps).
Batch evidence oracle, same rule both sides (`wave2/musyx/test.sh`): **260 -> 286 VALIDATED,
86 -> 60 VACUOUS**, 0 FAIL, 39,602 differentials. `report.py` wave2/musyx: V2+ 122 -> **162**,
V3 72 -> **105**, VACUOUS 86 -> **60**. Case lines: 204 in
`gamecore/wave2/musyx/test/cases_gate_harvest_musyx.txt`, 27 in
`gamecore/ported/test/cases_gate_harvest_musyx.txt`. **Findings: 0** (no ROM vs C disagreement on
any capture, so no port fix).

Mutation (all newly V2, after the batch test.sh / `gather_cases.py` saw the harvest lines; the
`--names` results moved aside to `mutation_gate.musyx_names.json`): wave2/musyx 45 functions
194/232 (32 at >= 80 %) + 5 more 5/5 (func_80013D70; the four API wrappers have no mutable executed
site); wave 1 6 functions 34/37, all >= 80 % (func_800956BC, music_fade, audio_helper,
collision_sound_play, music_tempo_set, sfx_position_3d -> V3). Below 80 %: engine_sound_sync 4/8,
func_80011910 6/8, func_80011F60 4/6, func_8001671C 4/6, func_8001824C 4/6, func_80020820 2/8,
func_80021844 3/8, func_800223D0 4/7, sound_position_update 6/8. One wave-1 attempt run in the stale
build dir linked against objects other lanes had added since (`LINK ERROR`, 0/0) and overwrote 5
archive entries; they were restored from HEAD, then re-measured in the gate build.

Per-frame voice block (26 functions, > 1 M calls): V2 now func_8001A5D8, func_80021428/48/68/88,
func_800214A8, func_8001EAA0, func_800201D0, func_80011A64, func_80012234, sound_position_update.
Still below V2, with the reason (scan of all 229 kept RDRAM captures, every session including the
jukebox, crash, battle and track routes: the 32 voice records at 0x8004BEB8 + 0x1A0 i, the 9 control
inputs at +196 + 18 k):
- func_80021150 V1 21/52: every input is count 0 (idle voice, never passed: the callers check) or
  count 1 with one source, combine 0, scale 256 (one 179), controller fixed per input
  (7, 10, 131, 128, 132, 1, 64, 65, 91). The LFO controllers 0xA0/0xA1, combine modes 1/2 and the
  clamps only those modes reach are never in the game's data.
- func_80020A04 V1 30/38: same data; controllers 129/133, 96-101 and the set == 255 table are never
  asked for.
- func_800214C8, func_800214E8, func_80021508, func_80021528 VACUOUS (return constant): they read
  CC 1 / 64 / 65 / 91 (mod wheel, sustain, portamento, reverb), which no song or SFX in any session
  ever changes. func_80019AD4 VACUOUS (1/18): the glide ramp flag 0x800 is never set (portamento).
- func_8001E688 V1 3/8: f64 -> u32 conversion; the >= 2^31 / negative paths never occur.
- func_80012D18 62/92, func_80011D74 16/24, audio_doppler_calc 28/40, func_8001E0E0 13/22,
  func_8001E50C 9/16: guided captures in 11 sessions found no new outcome; rare voice states
  (loop / end-of-sample cases, out-of-range doppler) not reached by input.
- func_80096288 is a `jr ra` debug no-op (void, no write: VACUOUS by construction); func_80020FDC
  (MIDI CC table store) always stores the byte already there.

Other stuck VACUOUS (store-only functions whose stores never change RDRAM in the real game):
func_8001D928, func_8001E0C0 (zero already-zero globals), func_80014CF4 / func_80014D14 (empty),
func_80014CFC / func_80014D08 (spill to the caller's home slots only), func_800118C0 /
func_80011CD8 (yield flags always 0 when polled), osAiSetFrequency (writes AI registers, not
RDRAM), the voice-list / ramp helpers func_8001DC08, func_8001DDE0, func_8001C3CC, func_8001C508,
func_80018448, func_80018A30, func_80018AEC (early-out in every activation seen). A poke cannot help
these: poked bytes are ignored, so pre-setting an output byte cannot create evidence. Still 1/2:
func_8001FF4C, func_8001FFF4, func_8002043C, func_80018E2C (not called inside a poke window).

Commands:
```
GC_BUILD_DIR=/tmp/harvest-musyx-build sh tools/harvest/run.sh --shard musyx --prune     # rounds 1-2
GC_BUILD_DIR=/tmp/harvest-musyx-build python3 tools/harvest/shards/musyx_capture.py --shard musyx \
    --names <size-0 targets> --sessions musyx_g_race1p,...,musyx_g_battle5 --sessions-per-fn 99 --per-session 2
GC_BUILD_DIR=/tmp/harvest-musyx-build python3 tools/harvest/shards/musyx_capture.py --shard musyx --sessions musyx_ready0 --sessions-per-fn 99
GC_BUILD_DIR=/tmp/harvest-musyx-build sh tools/harvest/run.sh --shard musyx --steps feed,eval --prune
GC_BUILD_DIR=/tmp/harvest-musyx-gate sh gamecore/wave2/musyx/test.sh; ... sh gamecore/ported/test.sh   # PASS both
GC_BUILD_DIR=/tmp/harvest-musyx-gate python3 tools/port/mutgate_w2.py musyx --per 8 --names ...; mutgate.py --names ... --per 8
```

## 7. Commands

```
python3 tools/harvest/worklist.py                       # worklist + shards
sh tools/harvest/emu/build.sh [SHARD]                    # private emulator (SKIP without harness/)
GC_BUILD_DIR=/tmp/harvest10-build sh gamecore/ported/test.sh      # + gamecore/wave2/<b>/test.sh: the part oracles
GC_BUILD_DIR=/tmp/harvest10-build sh tools/harvest/run.sh --shard walls [--names a,b] [--steps capture,feed,eval] [--prune]
GC_BUILD_DIR=... python3 tools/port/gather_cases.py $GCB/ported/cases_all.txt $GCB/ported/shard_fns. 6   # then:
GC_BUILD_DIR=... python3 tools/port/mutgate.py --names a,b --per 8     # wave 1 V3 (mutgate_w2.py for wave 2)
GC_BUILD_DIR=... python3 tools/port/report.py                          # the count
```

## 8. Batch 11: tooling lane (pipeline fixes from batch 10, then used)

Owner: lane "tooling" (batch 11). Build dirs: `/tmp/tool-base` (fresh full ported + wave-2 build at the start,
the "before" count), `/tmp/tool-g1` (the gate). Local logs and run scripts: `dumps/harvest10/tooling/`.

### 8.1 Fixes

| problem (batch 10) | fix |
|---|---|
| `capture.py` re-run of a session wiped `dumps/harvest10/<shard>/<session>/` (render lost its round-1 race2p captures) | `capture.run_dir()`: the first run of a session is `<session>/`, every later run `<session>/run-YYYYmmdd-HHMMSS[-n]/` (atomic mkdir, never reused, never deleted); the emulator scratch dir is per run too. `feed.py` globs every `**/cap/manifest.tsv` under the shard (session = run path), `--prune` walks every run and keeps any capture referenced by ANY `cases_gate_harvest_*.txt` of any part (it used to look only at the files it had just written) |
| `mutgate_w2.py` measured 0 sites in wave-2 hand overrides: `body()` looked for the generator's "mechanically ported" marker | `body()`: generated ports as before; a file without the marker is measured from the end of its `#include` block to the thunk (static helpers count). 39 VALIDATED hand overrides (loop 16, ui 6, world 17) had no valid record and are measured now (8.3) |
| `fninfo.tsv` had no ROM size for most wave-2 MusyX ports, so `capture.py` never armed a guided capture for them (the shard used its own wrapper `shards/musyx_capture.py`) | `tools/port/fninfo.py` adds the ROM range each wave-2 port header states (`function : NAME  ROM addr 0x...  size N`): 185 sizes (all musyx; loop/ui/vehicle/world were already covered; only `osAiSetFrequency` has none), incl. 0x80021150 (728), 0x80020A04 (932), 0x80012D18 (3148). The wrapper is marked superseded. The oracle reads the same table (`-z`): the musyx evidence was unchanged by it (286 VALIDATED / 60 VACUOUS before and after) |
| 3P / 4P sessions (`race4p`, `misc_race3p`, `render_3p`, `render_4p`) raced on venue 14 (STUNT 1) | not a script bug: the shipped SELECT MODE has no 3P / 4P SINGLE RACE (8.2). `_mp_race_enable.inc` pokes the menu enable byte (precondition); every such script checks the venue in its race phase (`waitw 8014978C FF000000 VV000000 5`: trace `ok` / `TIMEOUT`) |
| feed lines carried the same `ignore=` range once per poke step (up to 13x `8002C630:1`), and the oracle silently kept only the first 16 ranges (and silently truncated an `ignore=` value longer than its 511-byte buffer) | `feed.ignore_ranges()`: unique, sorted, overlapping / adjacent merged (11 existing lines rewritten, max 2 ranges now); `oracle.c`: `ORACLE_MAX_IGN` 64, its own buffer, exit 2 with a message on more ranges, a too-long value or a malformed range |
| a mutation run in a stale build dir (objects other lanes added since the build: LINK ERROR on every mutant) was archived as 0/0 over valid records (walls: camera_reset, func_800D0AA0, steering_apply) | `mutarchive.py` refuses a result with 0 mutants whose log shows LINK ERROR / coverage build failed / no source (prints `NOT archived: failed run`); `--drop-invalid` removed the 3 such entries. It fired again in this batch: `save_slot_valid.c` (another lane) landed after the `/tmp/tool-base` build and the wave-1 pass linked against the live source list; nothing was archived from it |
| machine-wide slots: long jobs of other lanes kept winning the mkdir race against older waiters | `slot.sh` serves waiters first come, first served (ticket queue `/tmp/harvest-slots/queue`). Note in the file: replace it with `mv`, never rewrite in place (a running `sh` re-reads its script by byte offset) |

### 8.2 3P / 4P: the menu has no track race

`fe_mode_enabled` 0x80399394 (gamecore/boot/boot_mode.c) returns s8 `0x803B4679[players * 7 + mode]`. In every
frontend capture (fresh profile):

| players | SINGLE RACE | 1 | 2 | 3 | STUNT | OBSTACLE | BATTLE |
|---|---|---|---|---|---|---|---|
| 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 |
| 2 | 1 | 1 | 0 | 0 | 1 | 0 | 1 |
| 3, 4 | 0 | 0 | 0 | 0 | 1 | 0 | 1 |

So with 3 or 4 players the cursor lands on STUNT and SELECT TRACK on STUNT 1 (venue 14): the batch-10 "4P T1"
race was a 4P stunt. No input reaches a 3P / 4P track race. `tools/coverage/sessions/_mp_race_enable.inc` pokes
`0x803B468E` / `0x803B4695` (SINGLE RACE of rows 3 / 4) to 1 on the players screen; the race then runs the game's
own code with 3 / 4 local players. The poke is menu data, never an output of a tested function; feed.py turns it into
`ignore=803B468E:1,803B4695:1`. Measured venues: race4p 0 (TRACK 1), race3p 2 (TRACK 3), misc_race3p 0, render_3p 1,
render_4p 3, musyx_g_race4p / render_b_race4p (include race4p) 0; the old input-only path is kept as `stunt4p`
(venue 14). In 3P / 4P, pause QUIT goes straight to state 0x02000000, so the scripts' GAME OVER steps time out
(2 TIMEOUTs, harmless).
**Not player-reachable (batch 11 integration):** the 3P / 4P track-race sessions (coverage `race3p`, `race4p`; harvest
`race4p`, `misc_race3p`, `render_3p`, `render_4p`, `musyx_g_race4p`, `render_b_race4p`) exist only through this
precondition poke. Their evidence lines are real ROM-vs-C comparisons and stay, but the paths are flagged as not
player-reachable: `tools/coverage/features.json` `not_player_reachable` (race3p, race4p), counted apart in
`reachmap.py` (docs/079 sec. 3.1.1: 1 entered function only there, 0x800C54F0; no gap depends on them alone).

### 8.3 Results

**MusyX guided captures (fninfo sizes).** 75 musyx-shard functions got a ROM size from the headers (the
"159" of the batch-10 note counted every port, not the shard); 54 of them were below V2 and were armed in
6 sessions (`musyx_g_race1p`, `_race4p` (stopped: the 4P race with 54 guided targets ran at ~1 frame/s on the
loaded machine; its 119 captures were used), `_jukebox`, `_crash`, `_t5`, `_battle5`; all in `run-*` dirs):
768 captures, 3,636 candidate lines, **2 kept, 0 findings**. func_8001EF8C 12 -> 13 of 18 outcomes;
func_80021150 one more line (no new outcome). No function moved: rounds 3-4 of sec. 6.y had already run
guided captures through the wrapper, and the missing outcomes are game data the scripts never produce
(LFO controllers, portamento, combine modes 1/2: sec. 6.y).

**3P / 4P track races.** Recaptured in `<session>/run-20261111-094920/` (the earlier STUNT-1 captures stay where
the case lines point): walls race4p (80 targets, 310 captures), render_3p / render_4p (32, 121 / 111), misc_race3p
(117, 320); fed with `feed.py --runs` (only those runs' candidates). **22 new lines, 0 findings**: walls
func_8008B424 4, input_deadzone_apply 2, func_800E7134 1, entity_update_callback 1 (pads 3-4 analog paths);
render camera_fov_control, func_80109468, camera_look_at_point, skid_mark_render 1 each; misc func_8009F058 3,
string_copy_format 3, menu_options_screen 2, func_800F56E0 1 (-> V2), func_80109F54 1.

**Mutation.** Wave 2 (`mutgate_w2.py --names`, `/tmp/tool-base`): loop 18 functions 90/126, ui 7 32/42, world 18
96/127, musyx 31 9/10 (28 of them have no mutable executed site). Wave 1 (`mutgate.py --names`, after the fresh
`/tmp/tool-g1` ported run, i.e. `gather_cases.py` had just put every harvest line into `cases_all.txt`): 65 V2
functions without a valid record + the 4 walls functions, 43/54 killed; 57 have no mutable executed site (0
sites: thunks, constant returns). **21 functions V2 -> V3** (list and kill rates: docs/070 2026-11-11). Not all
of the wave-2 ones are hand overrides: func_800979A0 is a generated port (`gamecore/wave2/loop/gen/func_800979A0.c`,
`tools/port2/loop/gen.py` output with the "mechanically ported" marker; record `src` in
`tools/port/data/mutation/wave2-loop.json`), measured on the generated-port path as before the body fix; likewise
func_80101D84, object_bytes23_sum and the three musyx functions are `gen/` ports. Of the 15 wave-2 V3s, 8 are hand
overrides (docs/070 lists which). Below
80 %: physics_velocity_integrate_b 4/8, scene_chain_visible 5/7; loop RaceStateMachine_Update 5/8,
func_800B4FB0 6/8, func_800DB1E0 3/8, func_800EF288 3/7, func_80100564 6/8, func_80106B3C 6/8,
func_8010A7A4 4/7, game_results_exit 4/8, game_results_update 3/7, slot_state_lookup 4/8; ui
attract_video_handler 4/8, explosion_effect 3/6, func_800DD0C0 6/8; world camera_look_at_point 5/8,
display_list_flush 4/8, dust_cloud_effect 5/8, func_800D348C 4/8, func_80105480 6/8, func_80105EA8 5/8,
func_80108AB0 5/8, func_8010B5D0 5/8, particle_render 5/7, skid_mark_render 5/7. `car_stats_display` (wave-1
override) still measures 0 executed lines in `mutgate.py`'s instrumented run although it is V2: not diagnosed
(mutgate.py is not this lane's file).

**Count** (docs/070 2026-11-11): V2+ 802 -> **803**, V3 501 -> **522**, VACUOUS 265 -> 265.
**Reach map** (`tools/coverage`, 16 sessions, evidence from `/tmp/tool-g1`): 1,343 entered; gaps (entered, below
V3) 1,009 -> **909** (docs/079 sec. 4 regenerated; most of the drop is the committed evidence snapshot catching up
with the batch-10 harvest).

### 8.4 Commands (batch 11)

```
python3 tools/port/fninfo.py                                     # + wave-2 header sizes
GC_BUILD_DIR=... python3 tools/harvest/capture.py --shard S --names ... --sessions s1,s2 --sessions-per-fn 99
sh tools/harvest/slot.sh sh -c "python3 tools/harvest/feed.py --shard S --runs race4p/run-2026 --names ... --jobs 1"
GC_BUILD_DIR=... python3 tools/port/mutgate_w2.py <batch> --names ... --per 8      # hand overrides measured now
python3 tools/port/mutarchive.py --drop-invalid                  # failed-run 0/0 entries out of the archive
sh tools/harvest/slot.sh timeout 5400 python3 tools/coverage/run_sessions.py race4p race3p stunt4p --gfx null
python3 tools/coverage/reachmap.py build; python3 tools/coverage/reachmap.py evidence --build-dir /tmp/tool-g1; sh tools/coverage/run_all.sh
```

Lessons: (1) put a job's time limit inside the slot (`slot.sh timeout N cmd`), never around it: on a loaded machine
the wait for a slot ate a 1800 s limit and killed a coverage session the moment it started (capture.py, feed.py
and eval.py now do this); (2) a whole feed / eval in ONE slot (`HARVEST_IN_SLOT`, nested slot.sh calls reuse it)
instead of one slot per oracle call (108 queue waits for one musyx feed); (3) the cov10 core stalls at the pause
of a 4P track race (2 of 2 runs, glide and null), the harvest core does not; (4) `eval.py --names` rewrites
`eval.tsv` / `branches_*.txt` with only those names (the musyx `eval.tsv` was merged back by hand).
