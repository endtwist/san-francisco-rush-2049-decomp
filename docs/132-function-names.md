# 132. Function names (phase 0, lane D)

Phase 0 of the updated version (docs/121 sec. 5), lane D: a reviewed name for every live function that is still a
placeholder, plus the existing names that are clearly wrong. **Data only: nothing is renamed here.** The phase-1
rewriter applies the table (docs/121 phase 1 step 3); the registry is keyed by ROM address, so a rename can't
break dispatch.

Files:

- `tools/refactor/function_names.tsv`: the table, one row per function, sorted by image and address.
- `tools/refactor/check_function_names.py`: the validator (no arguments; exit 1 on any error).

## 1. The table

Columns: `image addr current proposed source confidence kind summary evidence`.

- **image, addr**: the key. Overlays share an address space (ovl1 and ovl2 both start at 0x8038A400), so the
  address alone is not unique.
- **current**: the name the shipped port uses. That is the production registry name (`tools/port/merge.py`
  manifest), or else the levels.tsv name.
- **proposed**: the new name. A blank is deliberate: no name could be supported, and a blank beats a guess.
- **source**: where the name comes from, in the docs/121 sec. 2.5 order:
  - `rushtherock <file>`
  - `docs/NNN`, `comment` (our port's own C or header names), `evidence`, `string`
  - `decomp`
  - `library <libultra|musyx|libc|zlib>`
  - `behaviour`
  - `-` for a blank
- **confidence**:
  - `high`: docs, evidence or the library confirm the role.
  - `medium`: the call graph and behaviour agree.
  - `low`: behaviour only, still with a concrete summary.
- **kind**:
  - `placeholder`: the current name is `func_XXXXXXXX`, address-suffixed (`fe_car_80391470`), or a phrase that
    isn't an identifier (`HUD handle release (IPA)`).
  - `misnomer`: the current name is clearly wrong.
  - `ledger`: the code name is fine and only the coverage ledgers still say `func_` (1 row).
- **summary**: one line on what the function does.
- **evidence**: where to check it (docs and sections, callers and callees, case files, registration lines).

Run the check with `python3 tools/refactor/check_function_names.py`. It verifies:

- the header;
- every row is a live function in `tools/coverage/data/levels.tsv`, with one row per function;
- proposals are C identifiers with no address in them;
- no name is proposed twice;
- no proposal takes a name that another live function keeps (its levels.tsv or dispatch.tsv name, when that
  function is not itself renamed).

It also lists the **chained renames**: proposals that are the current name of another function renamed in the same
table. There are 24. Almost all are libultra swaps in the static image (for example `osSendMesg`/`osJamMesg` and
`__isinf`/`__isnan`), plus `unl_any_circuit`. The rewriter must apply the whole table in one pass, never row by row.

## 2. Scope and counts

The functions come from `tools/coverage/data/levels.tsv` (1,664 live) joined with evidence.tsv, dispatch.tsv,
the production manifest and the generated-port manifest:

- **869 live functions** have a placeholder name in the code (static 333, game 492, ovl1 36, ovl2 8).
- **1 function** keeps its code name and only needs its ledger entries updated.
- **The "1,134" in docs/121 is evidence.tsv's func_ count.** It also includes 257 **dead** functions (docs/083:
  never shipped and out of every denominator) and 63 rows with no ledger address. Those are not named here. Naming
  dead code buys nothing, and phase 1 drops the non-production copies anyway (docs/121 phase 1 step 2).
- **248 misnomers** come on top. They are mostly reported by the subsystem reviewers while reading neighbours; 41
  were added in the final review (sec. 4).

| kind | high | medium | low | blank | total |
|---|---|---|---|---|---|
| placeholder | 314 | 482 | 31 | 42 | 869 |
| misnomer | 126 | 107 | 10 | 5 | 248 |
| ledger | 1 | | | | 1 |
| **all** | 441 | 589 | 41 | 47 | 1,118 |

| source | placeholder | misnomer |
|---|---|---|
| behaviour | 266 | 50 |
| docs/NNN | 223 (+1 ledger) | 128 |
| library | 214 (MusyX 195, zlib 11, libc 8) | 37 (libultra 29, zlib 7, libc 1) |
| comment (our port's names) | 62 | 10 |
| rushtherock | 61 | 17 |
| decomp | 1 | 1 |
| blank | 42 | 5 |

**Blanks: 47 rows, 4.3%; 42 of the 869 placeholders, 4.8%.** Every blank still has a summary. They fall into
three groups:

- **Empty or trivial functions with no role to name** (8). Two MusyX empty stubs; the macro opcode 0x35 handler,
  which sets a voice flag nothing reads; three empty game functions; a function that only returns whether its
  argument is 8; and one with no known caller.
- **Small setters of unidentified data** (about 20). Per-car or per-player fields, a per-track rotating index,
  pool resets, and the slot-callback setup of car records.
- **Functions whose behaviour is clear but whose role isn't pinned** (about 14).
  - The track-object callbacks at 0x8010D680..0x8010E8B4, which are tagged "ai" but are not AI.
  - The per-player prompt slots at 0x80153FD8.
  - A one-time notice box.
  - 5 misnomers whose current name is wrong but no replacement could be supported: `object_data_allocate`,
    `drone_collision_avoid`, `drone_pathfind_main`, `display_settings` and `random_seed_init`.

## 3. How it was made

1. **Inventory.** I built a master table of the 1,664 live functions. For each one it holds every name any ledger
   or the decomp gives, the production C file, docs that cite the address, and callers and callees. Calls were
   read from the port's C (`pp_call_*(0x...)` and `pp_<name>(` calls); indirect calls are not seen.
2. **Eight parallel reviewers by address range**, which follows the subsystems: three for the static image (which
   turned out to be all MusyX above 0x800107E0), four for the game image, and one for the overlays. Each reviewer
   had the four sources and was told to prefer a blank to a guess. Each named its range and flagged clear misnomers
   among the already-named neighbours.
3. **Review and merge** (sec. 4), then the validator.

**rushtherock rules.** Names and facts only. Each of the 78 rushtherock names was checked to be defined in the
cited rushtherock file. No summary or evidence text shares a 7-word run with rushtherock (an automatic scan of
every summary and evidence field).

## 4. Review decisions

- **Duplicates between reviewers.**
  - The text system 0x800B3F50..0x800B74A0 was flagged by both the G2 and G4 reviewers. One row was kept, and the
    family was unified as `text_draw`, `text_width`, `text_font_set`, `text_color_set`, `text_depth_set`,
    `text_line_height` and `text_spacing_set`.
  - 0x800D5C90 was flagged twice with the same name (`snd_start_cmd`).
- **`heap_alloc` was proposed twice.** 0x80097470 searches the free list from `Heap.first` and keeps
  `heap_alloc`. 0x800CC3C0 walks back from `Heap.last` (the inflate window allocation) and becomes
  `heap_alloc_top`.
- **0x800C77C4 becomes `profile_controls_default`, not `profile_name_default`.** It writes 10 button codes
  (1,2,19,9,15,16,14,8,13,7), and `controls_map_apply` 0x800D7E88 maps 10 buttons per player. docs/125's
  wording "the name defaults" looks wrong (an open doc correction).
- **MusyX spelling is consistent across the three static ranges.**
  - Where a function matches a known MusyX function, it keeps the real MusyX spelling (`sndInit`, `seqStartPlay`,
    `voiceAllocate`, `macHandle`, `inpGetVolume`, ...).
  - Static helpers and N64-specific code take snake_case with the MusyX module word as prefix (`hw_`, `seq_`,
    `synth_`, `s3d_`, `vid_`, `data_`, `snd_`).
  - The S3 reviewer had used snake_case for everything and noted each MusyX equivalent. Those rows were switched
    to the MusyX spelling, and the old name is recorded in the evidence column.
  - **Caveat:** the MusyX names come from the later GameCube MusyX. Our docs confirm only a few (`sndPushGroup` /
    `sndPopGroup`, the voice allocator and the sequencer start), so most of these rows are `medium`.
- **Libultra and boot code in the static image: 41 rows added in the final review.** The decomp's `symbol_addrs` names are
  shifted for whole runs of libultra. The shipped hand registrations (`gamecore/boot/boot_os.c`,
  `boot_libultra.c`, `boot_pfs.c`, `boot_adapters.c`, `boot_inflate.c`, all validated lane ports) already use the
  right names. The levels.tsv names still carry the decomp's.
  - The registrations decided 38 rows, for example:
    - 0x8000794C `osViModeNtscLan1` is `osSpTaskLoad`.
    - 0x80007810 `osInvalICache` is `osWritebackDCacheAll`.
    - 0x8000C11C `dll_update` is `__osTimerInterrupt`.
    - 0x800024FC `audio_thread_entry` is `game_thread`.
    - 0x80005464 `inflate_free_window` is `inflate_codes` (docs/119).
  - Three came from the libultra shape in the decomp's asm:
    - 0x8000D7A0 is `osPiRawReadIo` (no lock).
    - 0x8000E390 is `osPiGetCmdQueue` (the decomp marks that label MISATTR).
    - 0x8000DCD0 is `__osPiRawStartDma` (the PI manager callback).
  - Pure synonyms were left alone, for example `__scHandleRetrace` against the registration's `sched_on_retrace`.
- **The pak library (docs/111 sec. 3) and the docs/060 swaps.** These were taken as the docs give them (23 + 9
  rows), with one exception: 0x8000BE50 becomes `osGetThreadId`, not docs/060's `osGetThreadPri`, because the code
  reads `OSThread.id` at +0x14 (an open doc correction).
- **rushtherock citations.** The G2 blit rows were cited without a file; they now cite `LIB/blit.c` (or
  `game/stree.c` for `fPathInterp`).

## 5. Findings worth knowing (from the reviewers)

**The subsystem tags in evidence.tsv are often wrong:** 418 of the placeholders were "unknown", and many others
were mislabelled. These address ranges turned out to be something other than their names say:

| range | real role | evidence |
|---|---|---|
| 0x800A0FDC..0x800A2D4C | Controller-pak, heap and overlay code, despite carrying rushtherock maxpath/drone names (`AdjustSpeed`, `InitMaxPath`, `NextMaxPath`, ...). Becomes `pak_note_*`, `heap_alloc_at`, `game_load_overlay`. | docs/111, 117 |
| 0x800A8174..0x800AAE68 | zlib 1.0.4 **deflate** (ghost save compression), not inflate. Nine `car_*` names here are zlib routines (`car_crash_detect` = `build_tree`, `car_spawn_at_checkpoint` = `deflate_slow`). | |
| 0x800B358C..0x800B37E8, 0x80094EC8 | rushtherock's blit system: `RemoveBlit`, `InitBlit`, `NewBlit`, `NewMultiBlit`, `UpdateBlit`. The current names (`sound_stop`, `collision_sound_play`, `Input_ApplyPadConfig`) are wrong. | |
| 0x800C7818 `draw_speedometer` and helpers | The profile/settings note check-and-repair (`draw_number`, `audio_bus_mix`, `reverb_setup`, `format_string_parse` are its helpers). | docs/125 |
| 0x800CC8C8..0x800CDED8 | The player profile family (`profile_*`). | docs/054, 076, 125 |
| 0x800CE1EC..0x800E3724 | Car physics, one-to-one with rushtherock's model code: the `regular()` pipeline order `road`, `forces1`, `forces2`, `antispin`, `torques`, `accelerations`, `velocities`, `positions`, plus `sym`, `controls`, `drivetrain`, the gearbox/engine helpers, `syminit`, `initialize`, respawn (`interpolate`, `make_quat_from_uvs`, ...). Several are currently menu or track names (`menu_control_settings` = `init_road`, `track_select_handler` = `update_resurrecting_car`). | rushtherock game/drivsym.c, drivetra.c, resurrect.c, initiali.c, collision.c |
| 0x800E9234..0x800EB90C | rushtherock's `camera.c` (`setcamview`, `steady_move_cam`, `DeathCam`, ...). | |
| 0x800EF288..0x80109F54 | The HUD blit callbacks of rushtherock's `hud.c` (`AnimateTach`, `AnimateRadar`, ...). `explosion_effect` is `AnimateSpeed`. | |
| 0x800F0674.. | Name entry from `hiscore.c` (`checkword`, `FilterBadChars`, `GetHighScoreName`). | |

The six wave-2 renames that docs/059 sec. 14.2 recorded but never applied are now in the table:

- `stunt_combo_display` becomes `race_respawn_place`.
- `track_render_process` becomes `pak_poll` (docs/059 had `pak_manager`; the reviewer chose `pak_poll` from
  docs/128's description of its per-frame poll).
- `countdown` becomes `race_state_update`.
- `camera_victory` becomes `wheel_pre_pass`.
- `render_viewport_init` becomes `race_frame_update`.
- `entity_lod_select` becomes `dl_relocate`.

The examples given in the lane brief are in too:

- 0x800A1F18 `track_data_decompress` becomes the pak note flush.
- 0x800A5D34 becomes `audio_init` (docs/063 sec. 11.2). Its old ledger alias `car_shadow_render` is wrong.
- 0x800CF69C `menu_controller_remap` becomes `race_car_reset_check`.

**Doc corrections suggested (not made):**

- docs/125: 0x800C77C4 writes the control defaults, not the name.
- docs/060: 0x8000BE50 is `osGetThreadId`.
- docs/088 misreads two fields:
  - 0x8008FFD0 is `scene_node_find_prev`; +24 is the sibling link.
  - The pak record: byte +0 means the controller has a pak, byte +1 means the pak is in use.
- docs/088 / other_names: `unl_any_circuit` is 0x800F7564; 0x800F7644 is `unl_any_track`.

**No bugs were found in the frozen reference.** One ROM quirk was noted: in 0x8008B000, a negative `part` sets the
0x8000 flag at a negative index. The port reproduces this faithfully.

## 6. Limits and decisions for the owner

1. **Short generic rushtherock names.** `sym`, `road`, `engine`, `controls`, `positions`, `initialize`,
   `interpolate`, `velocities` and similar are kept verbatim for traceability (policy sec. 2.5). In a single
   1,664-function namespace they read ambiguously.
   - **Proposal:** keep them as they are for phase 1. The phase-4 module split (`game/car/...`) gives them context.
   - **Alternative:** prefix them now with `car_` (e.g. `car_sym`).
2. **MusyX names are GameCube-derived and mostly `medium`.** If the owner prefers names only where our own docs
   confirm them, about 180 rows would fall back to their snake_case module form.
   - **Proposal:** keep them. The structure matches closely, and the evidence column names the match.
3. **Names are not yet checked against host-side symbols** (libc, SDL, the shims). The rewriter emits `pp_<name>`,
   so there is no clash today. If phase 4 drops the prefix, names like `strcmp`, `memmove`, `engine` and
   `controls` need a second look.
4. **The call graph covers direct calls in the port's C only.** Callbacks reached through tables (HUD blits, object
   callbacks, menu items) show no callers. This is why several of the blanks remain.
5. **Not reviewed:**
   - The 257 dead functions.
   - The ~795 already-good names, beyond the clear-misnomer pass. Some names are vague but not wrong
     (`math_utility`, `sign_extend_call`, `fe_cir_str_908`) and were left.
   - The 0x800B9194..0x800BADE0 road-graph setup cluster. Its `physics_*` / `audio_*` names are clearly wrong, but
     no replacement could be pinned function by function, so it is not in the table.
6. **The ovl2 0x8038A400 row** (`battle_nop`, an empty function) was reviewed from the battle source. The
   reviewers' scratch inventory had joined it with the ovl1 title screen at the same address. The table is keyed
   by (image, addr) and is correct.

## Owner decisions (2026-11-15)

1. Short rushtherock names (`sym`, `road`, `engine`, `controls`, `initialize`, ...) are kept as the arcade code has
   them; context comes later from the per-subsystem modules (docs/121 phase 4). No prefixes in phase 1.
2. MusyX names from the later GameCube MusyX stay (the library's real API names), including the ~180 rated medium.
