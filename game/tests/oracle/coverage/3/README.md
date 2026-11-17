# game/tests/oracle/coverage/3: oracle coverage for physics, frontend, objects, camera, track, input, inflate, effects, hud, battle

Run: `sh run.sh` (oracle verdicts) / `sh run.sh --cov` (executed lines) / `sh run.sh --findings`.
The build goes to `/tmp/m64-cov3/build/ported` and nothing is written to the tree. `${M64CTL}` dumps are read only.
Reports: `reports/functions.tsv` (one row per function), `reports/group_<subsystem>.tsv`, `reports/groups.tsv`,
`reports/weak.tsv`, `reports/mutation.json`, and `reports/cov_before.json` / `reports/cov_after.json`.

## Result (2026-11-08, after round 2)

| subsystem | fns | executed before -> after | oracle PASS after | lines executed before -> after | mutants killed (executed lines) |
|---|---|---|---|---|---|
| physics | 81 | 50 -> 79 | 79 | 1640 -> 3332 of 4455 (37% -> 75%) | 509/760 (67%) |
| frontend | 66 | 16 -> 64 | 64 | 570 -> 1557 of 2831 (20% -> 55%) | 266/443 (60%) |
| objects | 41 | 17 -> 38 | 38 | 725 -> 1315 of 2785 (26% -> 47%) | 245/387 (63%) |
| camera | 30 | 21 -> 29 | 28 (+tire_force_calc XPASS) | 887 -> 1176 of 1600 (55% -> 74%) | 212/287 (74%) |
| track | 30 | 19 -> 30 | 30 | 1225 -> 2160 of 4296 (29% -> 50%) | 215/318 (68%) |
| input | 17 | 11 -> 17 | 17 | 276 -> 490 of 648 (43% -> 76%) | 80/148 (54%) |
| inflate | 10 | 3 -> 10 | 10 | 41 -> 689 of 765 (5% -> 90%) | 71/109 (65%) |
| effects | 9 | 7 -> 9 | 9 | 169 -> 213 of 233 (73% -> 91%) | 67/76 (88%) |
| hud | 5 | 3 -> 5 | 5 | 137 -> 246 of 463 (30% -> 53%) | 28/58 (48%) |
| battle | 4 | 2 -> 4 | 4 | 45 -> 63 of 77 (58% -> 82%) | 27/41 (66%) |
| **total** | 293 | 149 -> 285 | 284 + 1 XPASS | 5715 -> 11241 of 18153 (31% -> 62%) | 1720/2627 (65%) |

`run.sh`: 10861 differentials pass, 0 fail, 0 invalid. 0 unexpected FAILs.

## Case files (all fed identically to the ROM in mipsi (REF) and to the port (CAND))
- `cases_real.txt`: real capture contexts on real dumps (round 1).
- `cases_direct.txt`: direct calls on real dumps with argument vectors the ROM computed on the same dump (round 1).
- `cases_oracle3.txt`: `poke=` perturbed real states and `ipa=` direct register maps (round 1).
- `cases_pregs.txt` (round 2): `pregs=` seeds a parent's entry registers, so a parent that takes arguments runs on real
  parameters. Covers the real render path for scene_node_model_draw, and compress() with the game's own parameters for
  all the deflate internals.
- `cases_synth.txt` (round 2): perturbed or synthetic states. Each line says what is synthetic.
- `cases_findings.txt`: cases where the port is WRONG (not gated).
- `capture_maps.txt` (round 2): capture-argument IPA maps by address (`oracle3 -A`).

## Extensions to the oracle (only in tools/oracle3.c, a copy of rt/oracle.c)
1. `pregs=REG:VAL,...` on capture lines seeds the parent's registers, `f12`/`f14`, and `sp+N` stack words.
2. Caller stack slots 0..15 are replicated to REF; the original copies 4..11. This was the cause of every INVALID:
   - scene_node_model_draw reads its first parameter from the caller's home slot sp+0.
   - tire_force_calc reads slot 12. Its known_failures entry now XPASSes, so the KFAIL was the harness.
3. `-A capture_maps.txt` gives IPA maps for capture lines that have no `args=`.
4. `-S` stack compare and `poke=` (round 1).

## Changes needed outside this directory (not made here; not my paths)
- **rt/oracle.c `differential()`**: replicate caller stack slots 0..15, not 4..11. Then:
  - remove `tire_force_calc` from known_failures.txt;
  - the 14 scene_node_model_draw cases in test/cases.txt become valid. They are INVALID today.
- **tools/port/discover.py**: emit `args=` for these -O3 IPA callees. The standard oracle runs them with o32 args,
  which is wrong. Maps are in `capture_maps.txt`:
  - scene_node_model_draw `sp+0,a1,a2,a3,s7,t0,t1`
  - car_crash_detect `s4,s7`
  - pqdownheap `a0,t1,a1`
  - longest_match `a1,a0`
  - compress_block `a0,t5,s5`
  - send_tree `a0,a2,t0`
  - event_free `s0`

  Note that `-a ipa_maps.txt` only maps CAND->ROM fallback calls. It is never used for capture args.
- **test.sh** does not glob `coverage/*/`. To gate these cases, it needs to run `coverage/3/run.sh`, or adopt
  oracle3's `pregs=`, `poke=` and `-A` and append the case files.
- **Subsystem tags.** The `inflate` group and the `car_crash_*` / `car_cg_height_set` / `car_collision_*` names
  (0x800A8174-0x800AAE68) are zlib **deflate**. car_angular_velocity_clamp is compress(); its only caller is the ghost
  packer pak_ghost_compress.

## Not executed (8) and why
- sound_node_state_assign, scene_node_flags_get, scene_node_model_id_set, func_800D18C8 are FINDINGS. The ROM at the address is `jr ra; nop`,
  but the port has a body (lock/address mismatch). See cases_findings.txt.
- tex_image_load_emit is a FINDING. It reads an uninitialized `mode` for types other than 0/2/3/4/5, so REF==CAND only at -O0.
- wheel_params_set cannot run in a single-threaded differential. voices_stop_all sets 0x8011028C=1, and only the audio
  thread clears it. The ROM spins until the budget runs out, and the port would hang the same way.
- profile_progress_erase, ghost_slot_bind_back_select: the object table 0x8013F1F8 is empty in all 1798 dumps scanned. Objects
  exist only during Controller Pak ghost/save dialogs; the allocator pak_entry_alloc is called only by pak_note_scan and
  pak_ghost_compress. On synthetic objects, the ROM reaches the async loader drone_set_catchup or OS thread dispatch (eret),
  which mipsi cannot run. A real capture needs an emulator session with a Controller Pak during a ghost save.

## Weakly covered (reports/weak.tsv)
- **kill<50%**: mutants survive on executed lines. Inputs never tell the mutated value or branch apart. This is mostly
  menu/input handlers with one real state each, and float paths where `+`/`-` survive because the operand is 0 in
  every captured state, e.g. the physics_velocity_integrate_* family.
- **lines<50%**: big render or menu functions where real states take one mode. Examples: scene_node_model_draw (552/1409),
  scene_walk, ghost_entry_images_release, profile_load_or_init (static callee copies count as coverable).
- **no mutable site**: 4-line stubs.
- Round-2 synthetic object-family cases (func_800CC848, menu_render_list, ghost_entry_images_release, pak_note_image_release)
  execute only the zero-field paths. They stay weak until a real pak-dialog capture exists.
