# 051 — Parallel wave 1: status ledger

Ten workstreams from doc 040 ran in parallel (2026-11-07), each re-checked by an independent skeptic agent that re-ran its tests and tried to refute its claims (mutation tests, disassembly spot-checks). `gamecore/run_all.sh`: 11/11 subsystems PASS; `make` builds libgamecore.a (35 objects).

| area | doc | validated (claimed) | refuted by reviewer | unvalidated/stubs |
|---|---|---|---|---|
| core | 041 | 9 | 4 | 11 |
| frontend | 042 | 41 | 4 | 5 |
| race | 043 | 13 | 2 | 4 |
| track | 044 | 20 | 0 | 6 |
| objects | 045 | 13 | 3 | 7 |
| audio | 046 | 4 | 2 | 5 |
| battle | 047 | 35 | 1 | 0 |
| modes | 048 | 9 | 0 | 4 |
| hudinput | 049 | 11 | 0 | 1 |
| content | 050 | 30 | 5 | 2 |

## Refuted / weakened claims (fix before trusting)

### core
- car_integrate 0x800D0424 'validated': the C does not match the ROM. The timer clamp loop at 0x800D0658..0x800D068C runs 4 times (v0 += 4 while v0 < 0x10, one lwc1 0x5DC(s1) per pass, s1 += 4), so only timers[0..3] are clamped. car_integrate.c loops over all 16 timers (i < 16). The 17/66 integrator replays marked 'not applicable' come from this bug, not from the +0x5DC array being rewritten after the integrator, so that open item's explanation is wrong. Reproduced in /tmp/verify-core/rb: with the loop changed to i < 4 in car_integrate.c and test_physics.c, all 66 replays apply and pass (3799 checks, replay n/a 0). The shipped code gets 49 replays and 17 skips.
- car_rotate_euler + Y/X/Z rotators 'validated to tolerance': the check is circular. The test builds M_pre with its own inv_rot(), using host sinf/cosf in the inverse Z,X,Y order, then runs car_rotate_euler and compares with post M. That only shows car_rotate_euler inverts the test's own inv_rot. It is never compared with independent ROM output, and the rotator C was not compared with the disassembly. The velWorld replay is also circular: velLocal_pre is built as M_preT*vw, then M_pre*velLocal_pre is recomputed.
- ai_throttle_control 0x800E5074 'output law validated': the test never calls ai_throttle_control(). test_ai only checks RDRAM gasFlag(+0x72C) == RDRAM g_throttleIntB[ai], i.e. dump against dump, so no C runs. The identity holds on real data, and my own disassembly check found the C transcription matches 0x800E5074..0x800E52C0. But the C is not exercised, and the check is raw IntB, not clamp(IntB).
- car_pre_phase tail 0x800E3404 'validated': also a dump-field identity only (+0x4FC/+0x558 == engB*2 read from the dump). car_pre_phase() is never run in the test. My disassembly check of 0x800E32CC..0x800E3424, including the axle branches, matches the C, but that is transcription, not fixture validation.

### frontend
- 0x800FBF88 race-load state handler (T3) listed as validated: only 40 of 668 instructions (6%) run in any scenario, which is little more than the entry path. That is not validation in any useful sense.
- 0x80396FA0 players sub (T3) listed as validated: only 103 of 718 instructions (14%) run. This is the very function the open items blame for the players-screen A path failing, so its decision paths are not validated.
- Summary says multi-frame runs give the same state sequence 'matching the emulator trace'. ROM code and port do agree with each other, but neither matches the emulator: fixtures/nav_trace.log goes 0x20->0x40 on A and 0x100->0x80000. flow_main_players_mode stays in 0x20 on both sides, and flow_mode_track_car_race passes through 0x40000, which the trace never shows. fe_nav_demo.c also says it checks 'against the emulator ground truth' while hardcoding 0x40000. The report's open items admit this, but the summary sentence overstates it.
- The A-press scenarios t3_players_a and t3_car_a give exactly the same calls and steps as t3_players_idle and t3_car_idle (5/120 and 4/376). The A input takes no new path in them, so they add no coverage of the A-confirm logic they appear to test.

### race
- race_rank_update 'includes the XOR-swap tie behaviour': this cannot be observed. Replacing the triple-XOR with a plain swap still passes all 27 checks. The tie-break itself (< vs <=) is tested: that mutation fails.
- race_passed_checkpoint 'armed ... bit-exact over 154 crossings': the in-race arming path (CPH_BEFORE == last_cp -> car+0x7DC = 1) never runs. Deleting that write still passes all 27 checks, so the field only matches because race_record_init arms it at race start.

### objects
- 0x800C0AC0 is claimed validated including 'scale', and STATUS.md says 'orient (3x3 incl. scale)'. The scale interpolation block (0x800C141C..0x800C1574) never runs in objseq_r3. Mutations 's[i] = d + a' -> 's[i] = a', '-> d + a + 0.25f' and 'd*fr*1.0001f' all still PASS with 0 mismatches, so scale is unvalidated.
- Inside the validated 0x800C0AC0 and 0x800C085C, several branches are never exercised, though the report implies the whole function except the trigger section is proven. Each mutation below survives with ALL PASS: model id 0x169 texture-timer branch (0.25f -> 0.5f, or the id compare disabled); the 'done' flag in the reverse-at-seg-0 STOPSTART (0x4000) path; the ping-pong direction choice in anim_path_reset (forced to FWD); the per-row key-scale multiply in anim_path_reset (removed; key scales are 1.0); the flipbook reverse-direction wrap in 0x800BD2C8 part 2.
- The headline '38 checks' is padded. test_objects.c line 'GC_CHECK_U32(gc_r32(OBJ_G_SFXDIST2_A), gc_r32(OBJ_G_SFXDIST2_A), "sfx dist present")' compares a value with itself and always passes. Also, g_obj_stubs.at_start is printed among the 'stub calls' but counts calls to the decompiled anim_path_reset, which is misleading labelling (the code comment admits it).

### audio
- musyx_song_* listed as a validated function: weak evidence. The only checks are internal consistency: every region terminator lands on the next 4-aligned block, and the C event counts equal the counts from tools/audio/musyx_song.py, which the same agent wrote. Nothing ties the song event semantics (note, CC and program decoding, delta encoding, tick units) to game code, RDRAM sequencer state or an emulator capture. The parse is structurally plausible, but it should be classed as unvalidated, not as a validated function.
- Overstated wording: 'Against the running game ... correlates 0.997'. The emulator capture used RspPlugin = mupen64plus-rsp-hle.dylib (/tmp/m64-audio/cfg/mupen64plus.cfg), so the AI output was produced by the same HLE MusyX code that serves as the reference decoder. The CPU side was real game code, so the capture does prove sample identity (SFX 43 -> sample 260). It is not an independent hardware or LLE check of the ADPCM decode. The ADPCM ground truth is community HLE code, not the RSP ucode at 0x8002A050, and no RSP disassembly was compared.

### battle
- 0x8038A8CC scorch_reset 'validated by A8CC_* (2)': both cases write 0 bytes in REF, because the target region is already zero in the dumps. In a scratch copy (/tmp/verify-battle/mut) I deleted the C's zeroing loop (0x80399A74..0x80399AD7) and all 165 cases still passed. So the test cannot tell right from wrong for this function. By hand I checked the C against my own capstone disassembly of the ROM-extracted image and it matches, but the claimed test evidence for it does not hold up.

### content
- GLB read-back numbers ('cars 0 px different from the JSON renders, tracks under 0.4%'): no code computes a pixel diff. glb_readback.py only renders, and validate_render.py says outright that it is 'not a pixel diff'. For cars there is no JSON render with a matching camera to compare against (glb_readback.png is 320x240; the render_vs_emulator panels use other cameras and differ by 39-70%). For tracks, comparing glb_readback.png with render_player_view.png pixel for pixel gives T2 1.43% and T3 2.78% (0.26% and 0.77% when differences up to 4 levels are ignored), so the T3 figure is over 0.4% either way. The GLBs themselves are sound: I decoded every GLB and its geometry matches the mesh JSON (scale and mirror applied) to within 1 mm of rounding, with identical triangle counts, for all 13 cars and 12 tracks/arenas.
- 'Every remaining texture is either a palette-only difference or was never dumped by Rice. None mismatches.' This cannot be shown with the comparator. RiceIndex.check only looks up a hash, so a texture decoded wrongly gets the same 'none' verdict as one Rice never dumped. That is 13/26/17/25 (T2/T3/T5/T6) plus 21 battle textures that may simply be wrong, and no 'mismatch' verdict exists. Also, colour-indexed textures are compared on RGB only, so alpha is never checked.
- Battle Rice total is 277/303, not 277/304. Recount per arena: 20+24+31+25+75+45+51+32 = 303 textures.
- 'The extraction recipe now runs automatically': the TRACKS list in extract_all.sh covers only T2/3/5/6 and DM1-DM6. Battle 7 and 8 (DM7/DM8) are missing from capture, export and validate. Their dumps needed the manual Battle-mode unlock, so those two arenas cannot be reproduced from the script.
- 'Unknown F3DEX2 opcodes fail loudly / F3DEX2 semantics validated': opcode 0x07 (G_QUAD) is accepted but decoded wrongly. The code builds the second triangle from (b1,b3,b4), but in the F3DEX2 gbi.h encoding the second triangle (v0,v2,v3) is in w1 bytes 5-7. The docstring repeats the error. It does no harm today: there is no 0x07 in any track census or car stream. But a G_QUAD in future content would silently produce bad geometry instead of an error.

## Open items per area

### core
- Capture consecutive frames in the emulator (my own copy in /tmp/m64-core; m64ctl FrameCallback modulus 30 -> 1). Needed for an exact replay of the AI error/integration law, the drive-path engine engSpeed, and phases A-G; not run in this session.
- Port and validate libultra __sinf 0x80008730 / __cosf 0x800088F0 so the rotators become bit-exact. The upstream libm/math.c port is unvalidated and its cosf looks wrong.
- Decode the 12 command opcodes of the 0x800992AC thread (jump table near 0x80099390) into sound commands vs ROM resource-load requests (audio workstream).
- Still stubs: car_pipeline phases A-G (compiled, not validated), wheel_pre_pass 0x800C6404, wheel_force 0x800C6AA0, contact_impulse 0x800BCEE4, car_input_smooth 0x800E2F00, car_pre_sub 0x800E31D4, car_flag_reset 0x800CF290, phase G cartype source (gPlayerCarState1+0x359).
- The gear-table row stride for driveType != 0 is untested: every fixture car is driveType 0.
- The 16 values at +0x5DC (aliasing the suspension arrays) are sometimes rewritten after the integrator; 17 of 66 integrator replays were marked not applicable.
- The Linux gcc build is written for but untested (no Linux toolchain on this machine).
- Integration: Rush2049-Mac/Sources/RushPhysics still contains every upstream error listed in docs/041 section 3.2; replace it with gamecore/physics at integration time. Rename steerA (+0x3F4) to gear at that point.
- Doc 022's claim that dt is a constant 1/30 does not hold: dt is per car and variable. Where it comes from is unknown.

### frontend
- Players screen (0x20 -> 0x40) is not reproduced in multi-frame runs: A stays in 0x20. The per-player sub-states at 0x803BACE0 (jump table 0x803B94EC) take their A path through 0x80396FA0/0x80395E8C, which depend on helpers that are still stubbed.
- Title -> main menu cannot run as one flow from the title dump, because ovl1 is not resident until the module loader (0x800A0FA0/0x800A1288, DMA from cartridge) runs, and the loader is not ported. Validated so far: 8->4 and state 4 -> 0x10 (with the latch value the title leaves).
- The emulator trace never shows the one-frame states 4 and 0x40000 that the ROM-code runs pass through. Suspected cause: 0x800CA3B4 runs twice in a frame (second caller 0x800D5B7C). Not verified.
- In the app, screen setup/teardown is stubbed (0x8038DFEC, 0x803A0FD8, 0x8039EF08, 0x8038FFD8; 0x803998C0 and 0x803993EC are validated but not allowlisted). The draw-element list (0x80140BF0) is therefore not rebuilt after a transition, and car stat labels sit at (10,39) because 0x800B24EC is stubbed.
- Pause, results, options, records and circuit-select screens are mapped and translated, but none are validated or ported.
- Text-to-pixel path is not ported: draw_text 0x800B71D4 -> 0x800B6BEC -> 0x800B6788 -> 0x80087A08 (10 KB display-list builder). The app receives text commands instead, and the pixel check only compares where each string starts. On the players/track/car screens the check is unreliable (light pill borders, gold highlights skipped).
- Hand-written (T1) rewrites still needed for 0x8038E5DC (22% covered) and 0x803A1EAC (25% covered), plus scenarios for their option-editing paths (track, laps, backward, transmission, handling, colour).
- Sound (0x800B5F4C/0x800B5F88/0x800B5FC4 -> 0x80092360) and progression unlocks (0x800F7644) are stubs in the app.
- Integration into Rush2049-Mac is pending (deferred to the integrator per the task rules): add fe_*.c with -ffp-contract=off and use fe_frontend.h. FeUiCmd text commands go to the existing ROMFont.swift renderer.

### race
- Respawn re-placement 0x800E543C -> 0x800D3B28 (4700 B) is not decompiled. It also calls race_passed_checkpoint; respawn/crash frames are excluded from the replay and reported.
- Human-only paths need a capture where a human car completes laps: 0x800D2054, 0x800D2458, the local-player branch of 0x800D24C8, the music fade in 0x800D1CE0.
- Branch remap 0x800D3430 -> 0x800D2FA8 never ran in 7 races (no car took a shortcut branch); it is a loud stub.
- Race/car init 0x800EC2F8 (1564 B, touches many subsystems) is not decompiled. Integration must set starting last/next checkpoint, laps and record fields itself, labelled as a stand-in.
- The second race-tick increment site (0x800E5D64) is not decompiled; the trace shows 2 ticks per frame.
- Not done: HUD place display 0x800F93A0, per-player update 0x800EB90C, race-mode variants 0x800C2BE0 (mode 4), 0x800D169C (mode 5), ovl2 (mode 6).
- M2 acceptance screenshot (3-lap race in Rush2049-Mac vs emulator) is left for integration; Rush2049-Mac was not edited.
- Correction for core: core.h GC_MAIN_ROM 0x87650 is not a usable mapping. The main segment is compressed in the ROM; resident code must be read from RDRAM dumps.
- The two fixtures are about 1.4 MB each because they include per-track road graphs and per-frame checkpoint tables. Shrink them if the repo needs smaller files.

### track
- Wall collision 0x800C6404 (+0x800C5644 per poly, 0x800C36A0 resolve): not started. It is the main gap for M3's 'player cannot leave the road'; the same consecutive-frame comparison method applies.
- Tube surface 0x800AD128: needs a scripted player drive or savestate on the tube (x 2500-2700, z 1350-1750 on Track 1) to validate.
- Rest of the scene walker 0x8009DD88 (recursion, child transforms relative to the parent, fog/light, bounding-box cull output) and the display-list output tail of 0x8009C8F0.
- ROM-side loader that places the collision and scene tables per track; today the tables come from race RAM dumps (the fixtures are ROM-derived bytes).
- Integration: call trk_mem_attach(gc_rdram), run trk_wheel_ground from the phase-A wheel loop to replace ground_path.json, and drive the draw set from trk_scenery_cull, trk_node_visible, trk_node_matrix and trk_node_lod_select (recipe in doc 044 section 5).
- For the physics workstream: the player car runs two 1/60 s physics steps per frame, AI cars one step of about 1/30 s (car+0x634/+0x638).
- For the modes workstream: 0x800A377C is a controller-pak/save service, not track rendering.
- Tracks 2/3/5/6: run test.sh once RAM dumps exist (Track 4 render checks already pass).

### objects
- Object spawner (creates DynObj/AnimRec/tasks from PTHD at race start) not decompiled; app must seed the object state from an RDRAM slice (objseq_r3 frame 0). Next step: write-watch AnimRec+0 during track load from carselect.sav
- Trigger section (trap doors etc.) needs a recording with the car driving through a TRIGGER volume (TRAPDOOR2 near (2301,545,1790))
- Sound helpers and moving collision body 0x800AB750 are stubbed; they belong to the audio and track/collision workstreams
- Palette types 0-8 of 0x800BD2C8 need a track with TLUT entries (tables at 0x8011A840[1..])
- Track workstream: the mesh extractor should follow DE01 (G_DL no-push branch); it currently includes 462 Track 1 triangles in 29 skipped blocks (AL_BARRIER textures). What enables those blocks is unknown (hypothesis: race options)
- Identify the 5 unverified ROM track containers (tracks 2/3/5/6 and battle/stunt) by dumping RDRAM on each track
- 0x8002EB98 ticks must be passed as 2 when calling tex_anim_update; the meaning of the frame-end value (a running counter) is unexplained
- Integration into Rush2049-Mac not done (per the parallel-safety rules)

### audio
- Decompile the CPU-side MusyX synth: func_80013DEC (per-frame update, called through the pointer at 0x8011EAA8) and its callees in the boot tail (~0x8000F680-0x800277D0). This covers the SoundMacro VM, sequencer tick/tempo, voice allocation and how envelopes fill the voice-list (SFD) fields.
- Port the RSP MusyX v1 mixer (voice stage, resampling, envelopes, base volumes, the extra mix buses, delay effect, interleave) as a host mixer, and validate each 192-frame subframe against AI captures with the harness in tools/audio/emu.
- SoundMacro opcode semantics: only 0x00 (end) and 0x10 (start sample) are validated. The other opcodes are stored raw.
- Song tempo field and tick units are unverified (raw tempo is 32 for song 0 and 103-154 for the others). Pitch-wheel and mod-wheel streams are stored raw, not decoded.
- audio_thread_main 0x8008AA40: behaviour is documented from disassembly but not ported or validated. music_thread_main 0x800992AC was not re-verified.
- Map the 37 call sites of func_80092360(sfx_id,0,1,0), plus any ovl1/ovl2 wrappers, to SFX ids and game events.
- GSM 06.10 speech data (decoder code at 0x800277D0..) has not been located in the ROM.
- Sample 59 in the menu dump is not explained by song group 0 or the SFX groups (probably a voice still sounding); worth re-checking with a fresh dump.

### battle
- Not decompiled, image B HUD (7): 0x8038AA8C (7,812 B per-player HUD callback), 0x8038A408 (1,220 B), 0x80391650/0x80391864/0x80391B00 (status icons, battle coins; 0x80391650 keeps an s6 value between calls in a stack spill slot and needs a carried-state parameter), 0x80392894 (score/stunt text), 0x80392FE4 (input).
- Not decompiled, main image: 0x8010C974 (2,636 B; calls 0x8038D798 with radius² 400.0 and magnitude 1600).
- In production, all main-image services the battle code calls go through one entry point, bx_ext_invoke, and are loud STUBs until wired with bx_ext_set_impl. The full call list is in src/bx_ext.h: object pools, scene objects, matrix rotations, atan2 0x8008C768, random 0x8008B2E4, world raycast 0x800ADD58, effects, sound, kill credit 0x800C55E4, score 0x800F7E30.
- The oracle interpreter itself has not been checked against consecutive emulator frames. The C is independent host code, so an oracle bug would have to be reproduced bit-for-bit to hide, but a trace comparison would close this.
- Some branches are reached only through documented state edits in test/cases.c (player 2 moved onto a trajectory, timer forced, armour or fire bits set), not natural captures.
- Mac app wiring (integration step): call b_803908D0_battle_init on battle load and b_8038FCE0_battle_frame then b_80390F60_pickups_frame each frame when gm 0x8014A110 == 6. Bind bx_mem to the core RDRAM mirror; it needs 8 MB + 256 KB of scratch. Compile with -ffp-contract=off.
- The ROM reads an uninitialised stack slot in 0x8038D054 for spark type > 3 (never observed); the port uses 0.0f and says so in the source.

### modes
- Ghost note on the pak: finish a 3-lap ghost race in the emulator, use SAVE GHOST, and parse the 'G' note. Confirm whether it holds the raw or trimmed streams and identify the first %s of its name (static: ext 'G', name sprintf('%s%d%s', ?, ghost#+1, 'B'|'F'), size = ghost heap-block size).
- Player-note header bytes +0x00..0x0B (00000001 00002409 009E0940) and profile fields: write-watch the cache image 0x8028A580 during CREATE PLAYER and after a race.
- Decompile the remaining stunt detectors (flips/spin/rolls/twist/2-wheel/air/landing) with the same mipsemu differential method.
- Port pak flush/create/manager once core provides an osPfs host shim.
- Stunt HUD/bonus-message draw (strings 264+, 274-284) and results draw 0x80101D84.
- Doc 040 A.4.4 mislabels 0x800A377C as track_render_process; the track/render workstream should be told.
- Savestates and RDRAM dumps used as fixture-generator inputs live in /tmp/m64-modes and are not durable; the generated fixtures are committed.

### hudinput
- Minimap pixel compare does not match: the Rice screenshot shape differs from the byte-exact RDRAM texture even with the display list's vertical flip (display list at 0x80125D40: TEXRECT 248,78-312,142, dtdy=-1). Next step: render that display list with rdp_menu.py rules and compare against Rice and glide64mk2.
- The text system is not decompiled: set_font 0x800B4200, char_width 0x800BDDFC, 0x800B3D18, spacing 0x800B41C0, set_color 0x800B74A0, draw_text 0x800B71D4->0x800B6BEC, depth 0x800B65B4. The HUD validates at the call level, and the font-metric answers used by the test come from the trace.
- Remaining HUD callbacks are mapped but not decompiled: tach 0x800EF62C, SPEEDBG 0x800EFEA8, odometer 0x80106D94, ELAPSEBG 0x801073D8, radar 0x80108DA8/0x80108F40, MAPDOT 0x80109A60, FLAG 0x80109F54, crossbones 0x80105DA8, lap/position (draw_text caller near 0x800B7F1C), 0x800EF288, 0x800EEDB0.
- Branches never exercised by the fixtures: stick-as-dpad (0x80149B74 is 0 in race), input suppression 0x80111960, pedal/steer types 0x15/0x16/0x19, mirror flags, multiplayer HUD layouts, KPH, 4-player minimap.
- Loud stubs: 0x800A43FC, 0x800C9158, 0x800C84C0, 0x80094EC8 (HUD element re-apply), 0x800EF5B0 (4-player map layout).
- Integration in Rush2049-Mac is pending. Host must call in_pad_read twice per 60 Hz frame, each followed by in_car_controls, with in_process_inputs between the two reads. HUD text needs a HudTextSink rendered with ROMFont; the minimap is CI4, displayed vertically flipped, and its TLUT has not been extracted.
- Plan correction for doc 040 A.4.12: 0x801174B4 is gstate and 0x801174BC is a second state mask, not button words. The real button words are 0x8013FED0 (thread side) and 0x80156978 (game side).
- Rice texture dumping was on in the first copied emulator config. One run wrote texture PNGs to ~/Library/Application Support/Mupen64Plus/texture_dump before I turned it off in /tmp/m64-hudinput/cfg; those PNGs may need cleaning up.

### content
- App integration not done: Renderer.swift loads textures.json; new manifests are <name>_textures.json / car_NN_textures.json (unique names needed because SwiftPM flattens resource folders). Swap in the staged corrected T1/T4 sets from assets/tracks/track1|track4, and replace car_mesh.json with car_NN meshes (leave SHEEN out of the solid pass).
- Car-select showcase models (cylinder tires and engine/frame parts, doc 030) are not extracted. Placing the parts would need the car-select frame display list.
- Props and animated objects that live in shared catalogs (coins, cones, meters, flags, the F1FLAG start gantry, windmills, gondola/train) are not merged into the track meshes. Each track's report.json lists them under unplaced_instances.
- Geometry behind display-list jumps (DE01) is kept in <name>_branch_skipped.json (T6: 700 tris, T5: 158, T1: 462) and not in the meshes. Whether the game ever draws it is unverified.
- SKYSKY (sky) is drawn by the frame display list, not placed by the instance table, so it is not in the track meshes.
- Stunt arenas STUNT1-4 (track index 14+) and OBSTACLE1 were not captured.
- Some textures had no Rice dump to compare against (T2 13, T3 25, T5 17, T6 26, battles 21). They are decoded by the same proven rules but are not individually Rice-validated. 'Index-only' verdicts come from the game dimming palettes at runtime.

## Fix wave (2026-11-07, after review)

Each refuted claim was fixed (C corrected against disassembly, test made to run the C, untested branches covered, mutation-checked) or honestly downgraded; an independent reviewer re-checked every fix with its own mutations.

| area | fixed+validated | downgraded | reviewer rejected |
|---|---|---|---|
| core | 4 | 0 | 0 |
| frontend | 4 | 0 | 0 |
| race | 1 | 1 | 0 |
| objects | 3 | 0 | 0 |
| audio | 1 | 2 | 0 |
| battle | 2 | 0 | 0 |
| content | 5 | 0 | 1 |

Notable real bugs found by the fixes: integrator timer clamp 16→4 passes (0x800D0658); AI speed table at 0x801161E4 is a floor (max), not a cap (min); exact ports of libultra __sinf/__cosf (0x80008730/0x800088F0) replace host sinf/cosf.

Open after fix wave: all 21 refuted claims were addressed (some fix reports split one claim in two); content Rice comparator's CI-alpha half rejected by the reviewer; unlocks suite failed only because its agent was stopped mid-write (resumed run in progress).

### core
- **fixed_and_validated** — car_integrate 0x800D0424 'validated': the timer clamp looped over 16 timers, and 17/66 replays were blamed on +0x5DC being rewritten after the integrator
- **fixed_and_validated** — car_rotate_euler + Y/X/Z rotators 'validated to tolerance' (the check was circular: the test built M_pre with its own inv_rot and host sinf/cosf, and the velWorld replay was circular too)
- **fixed_and_validated** — ai_throttle_control 0x800E5074 'output law validated' (the test never ran the C; it only compared gasFlag with IntB from the same dump)
- **fixed_and_validated** — car_pre_phase tail 0x800E3404 'validated' (only a dump identity, +0x4FC/+0x558 == engB*2; car_pre_phase never ran)

### frontend
- **fixed_and_validated** — 0x800FBF88 race-load state handler (T3) listed as validated with only 6% (40/668) of instructions executed
- **fixed_and_validated** — 0x80396FA0 players sub (T3) listed as validated with 14% (103/718); its decision paths were not validated
- **fixed_and_validated** — Summary said multi-frame runs 'match the emulator trace' and fe_nav_demo.c 'checks against the emulator ground truth' while hardcoding 0x40000; the players flow stayed in 0x20
- **fixed_and_validated** — t3_players_a and t3_car_a produce exactly the same calls and steps as their idle scenarios; the A input takes no new path

### race
- **claim_downgraded** — race_rank_update 'includes the XOR-swap tie behaviour' (STATUS.md, doc 043 said the XOR decides ties)
- **fixed_and_validated** — race_passed_checkpoint arming 'bit-exact over 154 crossings' (the in-race write car+0x7DC=1 when the last checkpoint equals CPH_BEFORE)

### objects
- **fixed_and_validated** — 0x800C0AC0 validated including scale; STATUS 'orient (3x3 incl. scale)'
- **fixed_and_validated** — Unexercised branches inside validated 0x800C0AC0/0x800C085C/0x800BD2C8 (0x169 timer, STOPSTART done flag, reset ping-pong direction, reset key-scale multiply, flipbook reverse wrap)
- **fixed_and_validated** — Headline '38 checks' padded: self-compare GC_CHECK_U32(x,x) and misleading at_start in stub counts

### audio
- **fixed_and_validated** — musyx_song_* listed as validated, but the only evidence was internal consistency (region terminators, plus C counts matching the same author's Python parser)
- **claim_downgraded** — Song long-delta escape, cc/program/note field meanings, tempo and tick->time were implicitly covered by the 'validated' parser claim
- **claim_downgraded** — 'Against the running game ... correlates 0.997' presented as validation of the ADPCM decode

### battle
- **fixed_and_validated** — 0x8038A8CC scorch_reset 'validated by A8CC_* (2)'. Refuted because both cases wrote 0 bytes in REF and deleting the zeroing loop still passed.
- **fixed_and_validated** — (Same flaw found in an audit, not in the refuted list) 0x8038D1A8 init_fx_pools validated by D1A8_direct, which writes 0 bytes.

### content
- **fixed_and_validated** — GLB read-back numbers ('cars 0 px different from the JSON renders, tracks under 0.4%') were never computed
- **fixed_and_validated** — 'Every remaining texture is palette-only or never dumped by Rice; none mismatches' (comparator could not tell a wrong decode from never-dumped; CI alpha never checked)
- **fixed_and_validated** — Battle Rice total 277/304 (real total is 303)
- **fixed_and_validated** — 'The extraction recipe now runs automatically' while extract_all.sh omitted Battle 7/8 (DM7/DM8)
- **fixed_and_validated** — 'Unknown F3DEX2 opcodes fail loudly / F3DEX2 semantics validated' while G_QUAD 0x07 decoded the second triangle from (b1,b3,b4)
- REVIEWER REJECTED: Rice comparator / 'none mismatches' (fix 2): REJECTED, but only on its CI-alpha half. The CRC/mismatch half holds up. The CRC model reproduces 1387/1412 file CRCs, and the CRC keys are in real Rice emulator dump names. My own decoder mutations in a scratch copy were caught: CI4 nibble order swapped gave T2 211 mismatches, T3 157, T5 167, T6 151, and every battle failed; IA8 alpha scale x16 instead
