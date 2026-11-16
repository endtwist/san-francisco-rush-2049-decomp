# 121. Readability refactor plan (updated version)

Status: **plan, not started.** Written 2026-11-15, while the final V3 lanes were still running (main at 1494 of 1664
done).

This plan covers the first work in the **updated version**. The order is fixed by the owner (docs/101 sec. 8, docs/056 sec. 9):
reference port finished and frozen, then the updated version, then named state structs, then 16 players, then online.
The reference version is never refactored.

## 1. What makes the code hard to read today

Measured on main at bf7e725 (game C only, tests excluded): 1,871 files and about 227,000 lines.

| Problem | Example | Scale |
|---|---|---|
| State is raw RDRAM addresses | `pp_ld_f32((0x80156958u + (u32)(i) * 8u) + 4 /*.unk4*/)` | 10,535 `pp_ld_u32`, 7,289 `pp_ld_f32`, 6,504 `pp_st_u32` ... calls; over 2,000 distinct constant addresses, plus computed ones |
| Functions have no names | `pp_func_800E7038` | 1,134 of 1,608 tracked functions are still `func_XXXXXXXX` |
| Mechanical-port syntax | `((s32)(pp_ld_s8(((u32)(0x8011195Cu))))) != 0`, `({ u32 _t1 = ...; })`, `0x1.0000000000000p+0f` | every generated file |
| Calls go through the registry with format strings | `pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(...), ...)` | about 3,500 call sites |
| Layout follows how the port was *made*, not what the code *does* | `ported/gen`, `ported/overrides`, `wave2/*/gen` + `wave2/*/overrides`, batch-named oracles | `ported/` 995 files, `wave2/` 718 files; some functions have both a `gen/` and an `overrides/` copy |
| Magic numbers | mode `5`, the controller pattern byte `128`, slot counts | throughout |

The hand-written subsystems (`race/`, `physics/`, `boot/`, `frontend/` ...) are already partly readable. They use
the same address style, so most of the plan applies to them too.

## 2. Principles

1. **Every step is behaviour-preserving and gated.** No step mixes cleanup with fixes or features. A bug found
   during the refactor is fixed in the reference first (with its own evidence), then carried over.
2. **Prove each step with the cheapest gate that works.** Purely syntactic steps are proven by identical
   object code. Steps that move state are proven by identical RDRAM. Later steps are proven by differential runs
   against the frozen reference.
3. **Keep the ROM address on every function** as a one-line tag (`/* ROM 0x800E7038 */`), so evidence, docs and
   the reference stay traceable.
4. **Keep function boundaries until phase 4.** The per-function ROM oracles and the golden traces (sec. 4) work
   function by function, so merging, splitting or inlining functions waits until the state is fully typed.
5. **Names.** The arcade source rushtherock (`../rush-2149-reference/rushtherock`, the engine generation before
   2049) is the first reference for function, variable and struct-field names, as docs/056 already allows: facts
   and names only, never its code, comments or other text (it has no licence, and this repo is public). A
   rushtherock name is used only where the N64 function or field demonstrably does the same thing, checked
   against the ROM behaviour, since 2049 changed a lot; the ROM oracle decides, not the arcade source. Each name
   taken from it is marked in the state map / function map (`source: rushtherock <file>`), so it stays
   traceable. Otherwise names come from what the code does (our docs, the evidence cases, the game's own
   strings), and the SFRush2049-decomp drafts may suggest names.
6. **Work in lanes by subsystem**, as in the decomp: each lane gets one worktree, one merge, and a full gate run.
7. **Stay N64-portable** (owner decision 2026-11-15). The updated version must still be able to compile back to an
   N64 build later, in the 4-player configuration, since 16 players and networking don't fit the console. Rules:
   - The struct layout matches the ROM's: `static_assert` on the size and the field offsets of every phase-2 struct,
     kept through phase 4 for the reference-sized (4-player) arrays.
   - Byte-order neutral: no code reinterprets memory in a byte-order-dependent way. Resources convert at load time,
     which is a no-op on a big-endian host.
   - No host-width types in state: pointers inside game state are 32-bit offsets (phase 2), and there is no
     `size_t`, `long` or host pointer in the block.
   - OS calls keep the libultra-style interface (`osRecvMesg`, ...), so an N64 build can link real libultra or
     libdragon in place of our host versions.
   - Gate **G-mips**: a compile-only build of `game/` with a MIPS cross compiler (big-endian, `-mabi=32`), which also
     checks the layout asserts. It runs at every merge from phase 2 on.
   Sameness on the console (FPU behaviour, compiler differences) is not proven by these gates. When an N64 build is
   made, the check is the side-by-side harness (docs/081, `tools/sbs/`, the local mupen64plus core in
   `harness/m64core-dbg`, development only): the original ROM and the rebuilt ROM run on the same input, and their
   game state is compared every frame. That covers CPU and FPU semantics and game logic. It does not cover exact
   timing (the sbs setup counts no cycles per instruction, `CountPerOp = 0`) or graphics output (null video), so
   anything timing-sensitive gets a final check on real hardware.

## 3. Where the updated version lives

At the freeze, tag the reference (`reference-v1`) and copy `gamecore/` to a new tree `game/` in the same repo.
`gamecore/` stays frozen, with its evidence, oracles and gates. `game/` is the updated version. Keeping both in one
repo lets every gate build and run both side by side, and the differential gates in sec. 4 depend on that. The
Mac, Windows and web hosts get a build switch for which tree they link.

## 4. Gates

| Gate | Proves | Used by |
|---|---|---|
| **G-obj: identical object code.** Build each changed file before and after with the production flags (`-O2 -fwrapv -ffp-contract=off ...`), then compare the `.text`/`.data` bytes. | A syntactic change changed nothing | Phase 1 |
| **G-ram: identical RDRAM.** Run the playthrough and modes scripts and `sbs`, then compare the full RDRAM image every frame against the reference. | The state layout and every write are unchanged | Phases 1–2 |
| **ROM oracles** (wave1, wave2, fe10, boot, battle, render) | Each function still matches the ROM | Phases 1–2 (they read RDRAM at ROM addresses, so they keep working while the bytes stay put) |
| **G-block: typed state-block diff.** The reference's per-frame RDRAM is converted to host byte order field by field, using the struct map, and compared with the updated version's state block. | Same state after the byte-order switch | Phases 3–4 |
| **G-trace: golden traces.** The reference records per-function calls during the gate scripts and a broad sample of oracle cases: arguments, memory read and written, return value. Each refactored function is replayed against them. | Function-level equivalence once the ROM oracles no longer apply | Phases 3–4 |
| **G-mips: MIPS compile-only build** (big-endian, o32) with the struct layout `static_assert`s | The code stays N64-portable (sec. 2.7) | Phase 2 on |
| Existing whole-game gates: `playthru_gate`, `run --modes`, `app_selftest`, `no_rom --strict`, `playable_keys`, `pak.sh`, `rdl_dump` render cases | The game still plays and renders the same | Every phase |

The mutation suites stay with the reference. They measured the quality of the *tests*, and the reference keeps
those tests. The updated version is held to "same behaviour as the reference", which the gates above prove directly.

## 5. Phases

### Phase 0: freeze and tooling

- Tag `reference-v1`, create `game/`, and teach the build, hosts and gates to build either tree.
- Build G-obj and G-ram (both are small: an object-compare script and a per-frame RDRAM hash/diff in `tools/playable/run`).
- Start the **state map** `tools/refactor/state_map.tsv`: address, size, type, struct path, name, and evidence
  (which functions read or write it and the doc that explains it). Seed it from the existing `/*.unkN*/` field
  comments, the decomp struct drafts, our docs and a scan of every constant address in the code.
- Write the **rewriter** `tools/refactor/` on a real C parser (libclang), not regexes. It rewrites calls and
  address expressions that match the state map and leaves everything else alone.
- Add a **progress report**: raw-address accesses left, unnamed functions left, and registry calls left, per subsystem.

### Phase 1: syntax and names (G-obj per file, plus all gates per merge)

1. **Layout by subsystem** (owner decision 2026-11-15, "just do step 1"; done, docs/133): move every file of
   `game/` to the directory of its subsystem (`audio/`, `physics/`, `race/`, `render/` ...; the port runtime in
   `runtime/`, the port oracle suites in `tests/`), with the full old -> new map in
   `tools/refactor/layout_map.tsv` and the move scripted (`tools/refactor/apply_layout.py`). The duplicates go
   in the same step: only the production copy of each function (`gen/`, `overrides/` or a hand port) stays.
   The generated build lists become checked-in build files. Files are moved, not merged: one function per file
   stays until phase 4. The reference gets the same layout afterwards (its own lane), then `reference-v1` is
   re-tagged on the relaid-out reference.
2. Remove the mechanical noise: redundant parentheses and casts, statement-expression temporaries that are a
   plain `x |= y`, and hex float literals written as decimals that convert to the identical bit pattern.
3. Name the 1,134 `func_` functions. The registry is keyed by ROM address, so renaming can't break dispatch. Each
   name gets a one-line summary of what the function does, from the evidence and docs.
4. Constants and enums for game modes, button bits, slot counts, controller patterns and the like. Each value is
   checked to be the same number, so G-obj still holds.

Everything in phase 1 must compile to the same object code. A change that doesn't is moved to a later phase.

### Phase 2: typed state over the current addresses (owner decision 1; G-ram + ROM oracles)

- Define the game state as C structs (cars, players, race, track, camera, HUD, menus, audio, controller, save) laid
  over the RDRAM mirror at their current addresses. Every byte stays where it is.
- The mirror is still big-endian, so fields are read and written through typed accessors:
  `LD(car(i)->speed)`, `ST(car(i)->speed, v)`. The macro takes the field's address inside the mirror and its type,
  and emits the same `pp_ld_*`/`pp_st_*` call. The code reads like struct code, and the generated code is unchanged
  (G-obj often still holds, and G-ram always does).
- Pointers stored in game state stay 32-bit offsets (`u32` handles, read with `PTR(T, h)`), not host pointers. That
  keeps the block relocatable and copyable for rollback, and the same on 32- and 64-bit hosts.
- Heap and stack data in RDRAM (the game's allocator, `pp_sp` frames) get types at their allocation sites.
- **Exit criterion: zero untyped accesses.** Every load and store goes through a state-map field. The progress
  report must show 0 before phase 3, because phase 3 can only convert bytes whose type it knows.

### Phase 3: host byte order (owner decision 2; G-block + G-trace)

- Switch the state block to host byte order and turn `LD`/`ST` into plain field access with a mechanical rewrite.
  `car(i)->speed` is now ordinary C.
- The ROM oracles stop applying here, because mipsi is a big-endian MIPS. G-block and G-trace take over.
- Resource loading (the extracted game data) converts at load time, field by field, using the same struct map.

### Phase 4: structure (G-trace + whole-game gates)

Now the code may change shape:
- Turn registry calls into direct C calls with real prototypes.
- Merge the one-function-per-file sources of each subsystem directory (laid out in phase 1 step 1, docs/133)
  into modules of related functions.
- Inline trivial helpers, merge duplicated per-mode copies, and turn `goto`-shaped flow into structured flow where
  that reads better.
- Leave behind the build-history names: wave1, wave2, fe10, the batch oracles (after phase 1 step 1 they live on
  only in the test suites' names, `tests/oracle_<batch>`, and in the evidence data keyed by part).

Phase 4 never ends: it is ordinary maintenance from here on.

### After phase 4

16 players (owner decision 3: grow the per-player arrays inside the block), then online, as in docs/101.
Phase 2's struct map is what makes the 16-player widening a series of reviewable edits instead of address arithmetic.

## 6. Order of work and lanes

Phase 0 is done by one lane, because everything depends on the tools. Phases 1 and 2 run in parallel lanes by
subsystem, in this order, smallest and best understood first:

1. input / controller, unlocks, crash, debug menu: small, so they prove the tooling.
2. HUD, modes, frontend menus.
3. race, physics, cars, AI, track, camera, objects.
4. render, audio, boot/OS.

Each lane merges with the full gate run, like the decomp lanes. Phase 3 is a single coordinated switch for the whole
block, done once phase 2's exit criterion is met everywhere.

## 7. Risks

- **The state map is wrong in places** (a field whose type differs between uses, an overlapping union). Phase 2
  finds these: G-ram fails, or the rewriter sees two types at one address. Real unions become C unions.
- **Byte-order bugs in phase 3** where code reinterprets memory (copying a struct as words, checksums, the save
  format). G-block finds them. The save-data and controller-pak formats stay big-endian on disk and convert at the
  boundary, so saves stay compatible.
- **Gate cost.** G-ram compares every frame of every script. Use per-frame hashes, and a full diff only on a mismatch.
- **Drift from the reference.** Fixes land in the reference first and are carried to `game/`. Phase 1's
  object-identity keeps that carry-over mechanical early on.

## 8. Decisions for the owner

1. ~~Repo layout~~ decided (owner, 2026-11-15, "fine for now"): same repo, frozen reference in `gamecore/`
   (tag `reference-v1`), updated version in a new `game/` tree (sec. 3).
2. ~~Naming policy~~ decided (owner, 2026-11-15): rushtherock names where the function or field corresponds (sec. 2.5).

## 9. Updated-version feature queued: controller-matched button prompts (owner request 2026-11-15)

The owner asked for modern button prompts with controller detection, on Windows, Mac and web, **in the updated
version only** (the reference keeps the N64 prompts), and they must **fit the Rush UI**. Not started; it begins when
the updated version exists.

- **Source art:** Kenney "Input Prompts" 1.5a (CC0, public domain; crediting Kenney is optional). The owner
  downloaded it: `~/Downloads/kenney_input-prompts_1.5.zip` (5.07 MB, 4,752 files: Xbox, PlayStation, Switch /
  Switch 2, Steam Deck / Controller, generic, keyboard and mouse; PNG 64 px and double, SVG vectors, sheets, fonts).
  Only the glyphs we use get committed, under `assets/input_prompts/`, with the licence file.
- **Fit the Rush UI.** Kenney's flat glyphs are only the shapes. Each prompt is redrawn in the game's own style:
  the menus' metallic bevel and gold/silver highlight states, the palette of the N64 A/B icons, the exact pixel size
  of the original icon at the game's native resolution, with no host-resolution overlay and no blurry scaling. The
  docs/036 lesson applies: match against ground-truth captures of the real menus, compared side by side at native
  scale, and render through the game's own pipeline.
- **Where they draw:** the game shows N64 buttons as textures (the MAIN MENU A/B icons, docs/036) and in text
  (PRESS START), and the controls screen shows an N64 controller picture. Step 1 is a survey of every such texture
  and string (texture hashes from the renderer, string-table entries).
- **How:** the renderer's texture-pack override (docs/056: keyed PNGs replace a game texture) with one pack per
  controller family, chosen at run time. Text prompts get inline glyphs in the game's font atlas. The controls-screen
  controller picture is redrawn per family in the same style.
- **Prompts follow the binding:** each N64 button maps to whatever the host has bound to it for that player, so a
  rebind changes the glyph. With 16 players, each player's prompts follow their own device.
- **Detection:** Windows uses SDL `SDL_GameControllerGetType`; Mac uses Game Controller `productCategory`; web uses
  the Gamepad API `id` (vendor and product ids). Keyboard falls back to key glyphs. Prompts switch when the player
  switches device.

## 10. Updated-version feature queued: widescreen HUD (owner request 2026-11-16)

Widescreen already works for 3D: the renderer widens the 3D view to the window's aspect and feeds the wider view
to the game's culling (`clip_x_scale`, docs/065 sec. 7), while all 2D stays a centred 4:3. In the updated version
only, the HUD is anchored to the screen edges at wide aspects: positions come from the game's own HUD layout code
(game/hud and the HUD callbacks), given the host aspect as a parameter, never by stretching rects. Full-screen 2D
menu backgrounds get a widescreen treatment too (extended or framed, to be designed in the Rush UI style, like the
input prompts in sec. 9). The reference keeps the original 4:3 HUD. Starts after phase 2 (needs the named HUD state).

## 11. Tree roles (owner decision 2026-11-16, supersedes sec. 3)

- `game/` is the original game, made readable. It replaces `gamecore/`: the refactor phases change how the code
  reads, never what it does, and every step is proven identical to the reference. It stays the original: no new
  features land in it, only readability work and fixes to genuine bugs.
- `game-online/` is the updated version (online play, 16 players, widescreen HUD sec. 10, button prompts sec. 9):
  a copy of `game/`, made after the readability work (at least phase 2) so the refactor isn't done twice. After the
  fork, fixes land in `game/` first and are merged into `game-online/`; game-online changes only what its features
  need.
- `gamecore/` is removed once the evidence tools (coverage, mutation, exclusions, shipped check, porting
  generators, side-by-side harness) work on `game/` and reproduce 1664/1664 with every gate.
- No reference tag (owner, 2026-11-16: "we don't need the tag at all"; `reference-v1` deleted). `game/` itself is
  the reference: every refactor step is proven identical to the commit before it (the refactor gate compares against
  the merge base), so equivalence to the ROM-verified code carries forward step by step.
