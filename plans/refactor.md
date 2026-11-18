# Readability refactor plan

This plan is for making `game/` readable. `game/` is the decompiled game: C that behaves exactly like the
cartridge code. The refactor changes how the code reads and never what it does. Each step is checked against
the commit before it, so the code stays identical in behaviour to the ROM-verified version all the way through.

## Where things stand

- Phase 0 (tools and gates) is done.
- Phase 1 (layout, syntax, comment paths, names, headers) is done.
- The wrong-name pass is done.
- Typed call wrappers are done (`game/` in three steps: the object-identical rewrite, the `voice_play_3d`
  signature fix, then the discarded-result sites with their evidence re-measured).
- Phase 2, first step done: named fields are read and written through `LD` / `ST` (see "Phase 2 status"). Unnamed and
  pointer-based accesses are still raw.

The progress report (`tools/refactor/progress.py`) on the production files of `game/`, November 2026:

| Measure | Count |
|---|---|
| RDRAM load and store sites | 51,567 |
| of those, not yet through a typed field accessor | 51,567 (phase 2 brings this to 0) |
| of those, at an address the state map names | 11,788 (23%) |
| at an address the scan can't resolve (heap pointers, computed addresses) | 22,874 |
| registry calls (`pp_call*`) | 6,907 |
| functions still named `func_XXXXXXXX` | 0 |

## What still makes the code hard to read

Phase 1 removed most of the mechanical noise and gave every function a name and a header. What is left:

- Game state is still raw RDRAM addresses, such as `pp_ld_s32(0x80114624u)`, or `pp_ld_f32(0x80156958u + i * 8u + 4)`.
- About 200 functions have a name that doesn't match what their code does (see "Next: the wrong-name pass").
- Calls go through the registry with a format string and a debug label, such as
  `pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(h))`.
- Magic numbers: game modes, button bits, slot counts and controller patterns are plain numbers.
- Each function is still in its own file. Files are grouped by subsystem directory, but not yet merged into
  modules.

## Rules

1. Every step keeps behaviour, and is proven by a gate. No step mixes cleanup with fixes or features. A real bug
   found during the refactor is fixed as its own change, with its own evidence.
2. Each step uses the cheapest gate that can prove it. Changes to syntax and names must compile to identical
   object code (G-obj). Changes that move or retype state must leave RDRAM identical (G-ram). Later steps use
   typed state diffs and golden traces (see "Gates").
3. Every function keeps its ROM address in its header comment (for example `ROM: 0x800B557C (120 bytes)`), so
   the evidence and the references stay traceable.
4. Function boundaries stay as they are until phase 4. The per-function ROM oracles and the golden traces
   work one function at a time, so merging, splitting or inlining functions waits until the state is fully typed.
5. Work is split by subsystem. Each piece is done on its own branch and merged after the full gate run.
6. Evidence follows the source only when a gate proves it. The mutation archives
   (`tools/port/data/mutation/*.json`) and `hand_x.tsv` store a hash of the source they were measured on.
   When a file is rewritten, its entries are re-stamped only if G-obj shows identical object code
   (`tools/refactor/carry_evidence.py`). Otherwise the entries stay stale and the function drops out of V3
   until it is measured again.

### Naming policy

Decided by the owner (2026-11-15).

- The arcade source rushtherock (`../rush-2149-reference/rushtherock`, the engine generation before 2049) is the
  first source for function, variable and struct-field names. We take facts and names from it, never its code,
  comments or other text: it has no licence, and this repo is public.
- A rushtherock name is used only where the N64 function or field does the same thing, checked against the ROM
  behaviour, because 2049 changed a lot. The ROM decides, not the arcade source. Each name taken from it is
  marked `source: rushtherock <file>` in the state map or the name table.
- Otherwise names come from what the code does: the references, the evidence cases and the game's own strings.
  The SFRush2049-decomp drafts may suggest names, but a decomp name is only a candidate until it is checked.
- Short rushtherock names (`sym`, `road`, `engine`, `controls`, `initialize`, ...) stay as the arcade code has
  them. They get context from the modules of phase 4. No subsystem prefixes are added before that.
- The MusyX audio functions keep their names from the later GameCube MusyX (the library's real API names),
  including the ones rated medium confidence.
- Where the exact purpose of a function isn't known, the name says what the code does
  (`record_set_flag_8000`, `scene_node_fields_1a_1c_set`). A blank is better than a guess.
- Names follow the vocabulary of their neighbours (`prompt_box_*`, `mainui_*`, `profile_option_*_{get,set}`).

### Stay N64-portable

Decided by the owner (2026-11-15). The code must still be able to compile back to an N64 build later, in the
4-player configuration. (16 players and networking don't fit the console.)

- Struct layouts match the ROM's. Every phase-2 struct has `static_assert`s on its size and field offsets. They
  are kept through phase 4 for the arrays at their original (4-player) size.
- No code reinterprets memory in a byte-order-dependent way. Resources are converted when they are loaded,
  which is a no-op on a big-endian host.
- No host-width types in game state. Pointers stored in game state are 32-bit offsets, and there is no `size_t`,
  `long` or host pointer in the state block.
- OS calls keep the libultra interface (`osRecvMesg`, ...), so an N64 build can link real libultra or libdragon
  in place of our host versions.
- From phase 2 on, the G-mips gate checks this at every merge.

These gates don't prove that the code behaves the same on the console (FPU behaviour, compiler differences).
When an N64 build is made, the check is the side-by-side harness (`tools/sbs/`, with the local mupen64plus core
in `harness/m64core-dbg`, for development only). The original ROM and the rebuilt ROM run on the same input,
and their game state is compared every frame. That covers CPU and FPU behaviour and game logic. It does not
cover exact timing (the harness counts no cycles per instruction, `CountPerOp = 0`) or graphics (null video),
so anything timing-sensitive gets a final check on real hardware.

## Code trees

Decided by the owner (2026-11-16).

- `game/` is the original game, made readable. It is the only code tree of the decompilation. No new features
  land in it, only readability work and fixes to genuine bugs.
- There is no reference tag. `game/` is its own reference: every refactor step is compared with `game/` at the
  merge base, so equivalence to the ROM-verified code carries forward one step at a time.
- `game-online/` will be the updated version: online play, 16 players, the widescreen HUD and the controller
  button prompts (see "Queued features"). It is created as a copy of `game/` once the readability work is far
  enough along (at least phase 2), so the refactor isn't done twice. After the copy, fixes land in `game/` first
  and are merged into `game-online/`. `game-online/` changes only what its features need.
- Owner (2026-11-17): a copy is fine for now, but the fundamental changes between the two trees stay minimal.
  Both use the same code logic and the same state representation (real pointers, below); `game-online/` adds its
  features (16-player arrays, the online module, the HUD and prompt work) without reshaping the shared code.
- The order of work is fixed by the owner: readability first, then named state, then 16 players, then online.

## Gates

| Gate | What it proves | When | State |
|---|---|---|---|
| G-obj: identical object code | A syntax or naming change changed nothing | Phase 1 and every rename or wrapper step | Built: `tools/refactor/gobj.py` |
| G-ram: identical RDRAM at every field | The state layout and every write are unchanged | Phases 1 and 2 | Built: `tools/refactor/gram.py` |
| ROM oracles (`game/tests/oracle*`) | Each function still matches the ROM | Phases 1 and 2 (they read RDRAM at ROM addresses, so they work while the bytes stay put) | Built |
| Whole-game gates: `game/run_all.sh -j 5`, `tools/playable/playthru_gate.sh`, `tools/playable/run --modes`, `tools/gate/app_selftest.sh`, `tools/gate/no_rom.sh --strict`, `tools/gate/playable_keys.sh`, `tools/gate/pak.sh`, the render dump cases | The game still plays and renders the same | Every merge | Built |
| G-mips: compile-only MIPS build of `game/` (big-endian, o32) with the struct layout asserts | The code stays N64-portable | Phase 2 on | Header layout asserts checked with Homebrew clang `--target=mips-unknown-elf -mabi=32` (compile-only, a stub `pp_rt.h`); the whole of `game/` is not built for MIPS (no sysroot) |
| G-block: typed state diff. The per-frame RDRAM of the base is converted to host byte order field by field, using the struct map, and compared with the new state block | Same state after the byte-order switch | Phases 3 and 4 | Not built |
| G-trace: golden traces. The base records each function's calls during the gate scripts and a sample of oracle cases (arguments, memory read and written, return value), and each refactored function is replayed against them | Function-level equivalence once the ROM oracles stop applying | Phases 3 and 4 | Not built |

The mutation suites measured the quality of the tests during the decompilation. They stay with the tests, and
the refactor is held to "same behaviour as the commit before", which the gates above prove directly.

## Tools

All in `tools/refactor/`.

`tools/refactor/gate.sh` is the refactor gate a branch runs before it merges:

```sh
tools/refactor/gate.sh [--phase 1|2] [--base-rev REV] [-j N] [--quick]
```

It runs G-obj and then G-ram, both against `game/` at the merge base with `main` (or `--base-rev`). In phase 1
both are required. In phase 2 object code may change, so G-obj is reported but only G-ram is required.
`--quick` runs G-ram on the modes sessions only, for iterating, never for a merge. Extra arguments go in
`GOBJ_ARGS` and `GRAM_ARGS`. The whole gate takes about 3.5 minutes at `-j 5`. The ROM oracles and the
whole-game gates still run before every merge.

`tools/refactor/gobj.py` is G-obj. It compiles every C unit a change can reach, in the base and the head
version of `game/`, with the production flags of each build that compiles it. The flags are read from the
builds themselves (the runtime library, the app library and the headless runner), not copied. It compares every
section of the Mach-O objects except debug info, byte for byte, with relocations. Paths are mapped away, and
`__LINE__` is neutralised by default. Differences are reported per function. For renames it takes maps:
`--renames` pairs symbols, `--path-renames` pairs renamed files, and `--string-renames` allows renamed strings.
Exit codes: 0 identical, 1 different, 2 usage or build error, 3 a changed file couldn't be checked. It works on
Mach-O only (the owner's Mac).

`tools/refactor/gram.py` is G-ram. It builds the headless runner (`tools/playable/run`) from the base and the
head tree, plays the same deterministic sessions on both (the modes, playthrough and Controller Pak scripts:
22 sessions, 140,876 fields), and compares a hash of the 8 MB RDRAM mirror and the scratch region at every VI
field. On the first mismatch it replays both sessions to that field, dumps both images and prints the
differing address ranges with names from the state map. `--determinism` runs one tree against itself, and
`--selftest` proves the gate catches a one-byte change.

`rush-rewrite` is the source-to-source rewriter, built on clang's AST (`tools/refactor/src/rewrite.cpp`, built
by `tools/refactor/build.sh` against Homebrew LLVM). It has seven passes: `stmtexpr` (statement-expression
temporaries that are a plain `x |= y`), `casts` (casts that are no-ops under C's rules), `parens` (parentheses
that only restate precedence, keeping the ones that help a reader), `hexfloat` (hex float literals written as
decimals with the identical bit pattern), and `rename` (C identifiers, from a one-shot map), and `callscan` / `callwrap` (the call wrappers). A file whose parse
has any error is never rewritten, and edits that touch a macro expansion are skipped. Its test cases are in
`tools/refactor/tests/cases`.

`tools/refactor/run.py` runs `rush-rewrite` over a tree in parallel. It rewrites in place, so always point it
at a scratch copy. With `--gate ORIG`, every changed file is compiled from both trees and compared. A file whose
object code changes is redone with smaller sets of passes, and restored if no set keeps the object code
identical.

`tools/refactor/apply_names.py` applies a table of reviewed function names (columns: image, address, current
name, proposed name, source, confidence, kind, summary, evidence) to everything the rewriter's rename pass
doesn't cover: name strings, registry macros and comments in C (`c`), data and case files (`data`), scripts and
prose (`text`), and the files named after a function (`files`, by `git mv`). `rules` writes the rewriter's
rename map, and `check` checks the table against the tree. A string next to a ROM address is decided by the
address, not by its old text, so chained renames (`osSendMesg` / `osJamMesg`, ...) can't swap back.
Every command takes the table with `--table FILE`; `tools/refactor/check_function_names.py FILE` validates a table first.

`gen_call_wrappers.py` and the `callscan` / `callwrap` passes make the typed call wrappers (see "Typed call
wrappers").

`tools/refactor/carry_evidence.py` re-stamps the source hashes of the mutation archives and `hand_x.tsv` for
rewritten files, only where a G-obj result (`gobj.py --json`) clears the file. It refuses a changed file G-obj
didn't clear and leaves entries that were already stale at the base. Without `--apply` it is a dry run.

`tools/refactor/statemap.py` builds the state map `tools/refactor/state_map.tsv` (about 5,200 fields: address,
size, C type, struct path, name, name source, confidence, evidence, flags) from the access scan
(`tools/refactor/scan.py`, on libclang) and the integer macros of the code (`tools/refactor/defines.py`). It also
writes `tools/refactor/data/address_inventory.tsv`, `pointer_fields.tsv` and `conflicts.tsv` (one address read
with two widths, overlapping fields, name clashes, and the overlay range both overlays use). Names are picked
in the order of the naming policy: rushtherock, then our own defines, then the curated array names, then the
decomp's names. Most names in the map are still low-confidence decomp candidates.

`tools/refactor/progress.py` is the progress report above, per subsystem.

`tools/native/` is the per-function differential harness for the native conversion (see `tools/native/README.md`).
`tools/native/record_calls` records calls of every ported function over the 22 sessions (arguments, every word touched
at entry and exit, the calls made, the return value). `tools/native/diffcheck FUNCTION|FILE` rebuilds the image of each
recorded call, converts it to native state with a state module (`harness/dc_iface.h`: Stage 1's serializer, or a hand-written
one), runs the native function with its callees replayed from the recording, converts back and compares state, return
value and calls. `--perturb K` adds varied cases run on the unconverted port, `--mutate` measures the executed-line mutant
kill rate against the native source so a converted function keeps V3.

Smaller helpers: `tools/refactor/tree.sh` (the `GC_TREE` switch, which points tools at a scratch copy of
`game/`), `tools/refactor/link_game_data.sh` (links the gitignored, ROM-derived fixtures from the main checkout
into a worktree).

## Phase 0: tools and gates (done)

The `game/` tree, G-obj, G-ram, the gate script, the rewriter, the state map seed and the progress report all
exist (see "Tools"). `gamecore/` is gone, and `game/` is the only tree.

## Phase 1: layout, syntax and names (done)

Everything in phase 1 compiled to identical object code, with RDRAM identical at every field.

1. Layout by subsystem. Every file of `game/` is in the directory of its subsystem (`audio/`, `physics/`,
   `race/`, `render/` ...). The port runtime is in `game/runtime/` and the oracle suites in `game/tests/`. The
   production registry and its source list are checked-in files (`game/runtime/ports.mk`,
   `registry_prod.c`, `manifest.tsv`). One function per file is kept until phase 4.
2. Duplicates and dead code removed. Only the production copy of each function stayed. Ports that a hand port
   shadows, dead ports and the code of functions the game never runs were deleted, proven by G-ram and the
   whole-game gates (this step changed code, so G-obj didn't apply).
3. Syntax. The rewriter's `stmtexpr`, `casts`, `parens` and `hexfloat` passes ran on every file, hand-written
   ones included (owner decision). Eighteen files skip the `stmtexpr` pass because it changes their object code;
   they get it in phase 2, under G-ram (owner decision).
4. Comment paths. Comments that named old porting-era paths now name the files in `game/`.
5. Names. Every function has a descriptive name. No C identifier in `game/` contains `func_XXXXXXXX` any more.
6. Headers. Every function file starts with a comment that says what the function does, in plain words, and gives its
   ROM address and size.

## The wrong-name pass (done)

The header rewrite read every function's code and flagged about 200 functions whose name didn't match what
the code does (`ambient_sounds_clear` released a blit handle and four polygon records and touched no sound;
`assign_drones` recorded race results into the per-track stats). Each was checked against the code and named by
the naming policy. The table is `tools/refactor/renames_2.tsv` (202 rows: image, ROM address, old name, new name,
reason, confidence). It was applied the same way as the first naming pass: the rewriter's `rename` pass for C
identifiers, `apply_names.py` for strings, comments, data and file names (194 files renamed), then
`carry_evidence.py` with the rename maps. G-obj: 427 compile pairs identical under the maps; G-ram 22 of 22.
Every class in `tools/coverage/data/levels.tsv` is unchanged by ROM address.

Loose ends that are still open:

- 113 debug-label strings in 47 files still say `func_XXXXXXXX` (in `pp_call*`, `CV(...)` and the
  `ovl1_func_XXXXXXXX` labels in `frontend/fe10_ptpg.c`). They name 66 live functions whose real name is
  already correct in the registry.
- The battle overlay's 35 call wrappers `ext_<ROM address>` in `game/battle/src/bx_ext.h`.

## Typed call wrappers (done)

Registry calls are the noisiest code left (6,907 sites). Each one spelled the ROM address, an argument format
string, a debug label, the argument count and a wrapped argument list:

```c
pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(h));
```

The step gives each called ROM function one wrapper, defined once in `game/runtime/rom_calls.h`, so the call
site reads `RemoveBlit(h);`. Dispatch still goes through the registry by ROM address (hand port, then registry
port, then the ROM fallback of the test oracles, which intercept `pp_call_*`), and the object code is identical.
Phase 4 later turns these into direct C calls.

**Macros, not inline functions.** The first design was a `static inline` function per ROM function. G-obj showed
a difference: an inline function emits its string literals (the signature string and the label) when the
function is emitted, not at the call, so the `__cstring` pool of every file that uses it is ordered differently.
A function-like macro expands in place, and every file compiled to the same bytes.

```c
#define text_draw(a0, a1, a2) pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai(a0), pp_ai(a1), pp_ai(a2)) /* 0x800B71D4 void(u32, s32, u32) */
#define rom_osRecvMesg(a0, a1, a2) ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(a0), pp_ai(a1), pp_ai(a2))) /* 0x80007270 s32(u32, u32, u32) */
```

The comment after a macro is its signature (return type, parameters; `s32` for a parameter where every call site
passes a signed value). The macro adds no cast: `pp_a?()` converts the arguments as before. The return type is
`s32` where the call sites mostly cast the result to `s32`, else what `pp_call_<kind>` returns.

Before and after (`game/race/controller_missing_ticker.c`, `respawn.c`):

```c
-        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
+        rom_osRecvMesg(0x801461D0u, 0, 1);
-        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)pp_ld_s32(0x801146F8u)), pp_ai(8), pp_ai(_fp + 8));
+        text_draw((s32)(s16)pp_ld_s32(0x801146F8u), 8, _fp + 8);
-        w = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(_fp + 8), pp_ai((u32)-1));
+        w = text_width(_fp + 8, -1);
```

**Names.** The wrapper is named by the ROM function (`game/runtime/manifest.tsv`, then
`tools/coverage/data/levels.tsv` by ROM address). Where that name is also a host library or toolchain symbol
(`sprintf`, `strcat`, `memcpy`, `sinf`, `rand` ...), a macro, or any identifier declared in a unit that includes
the header (a struct field, a local, a function the host core defines such as `osRecvMesg`, a hand port of the
same name such as `race_frame_update`), the wrapper is `rom_<name>` in every unit: one scheme, listed at the end of
`rom_calls.h`. The port's own definitions are `pp_<name>`, so the plain name is otherwise free. The clash set is
read from clang itself (every identifier and `#define` of every unit, plus a probe that includes the standard
headers), not guessed. The Windows (mingw) headers are not on this machine, so names that only they declare are not
in the set.

**What is not wrapped** (the call stays `pp_call_*`; `tools/refactor/data/call_wrappers_kept.tsv` lists every
address with the reason). About 690 call sites are left, of about 7,000:

- vararg functions (`tools/port/data/varargs.txt`) and overlay addresses (the resident image decides what runs,
  and callers pass the full register state): about 310 sites;
- call sites that disagree with the dominant form of their address on signature (26: the registry's own
  signature differs, e.g. `sprintf` with its variadic words; `regcheck_allow.txt` lists them) or on kind. A
  `pp_call_v` of an address whose wrapper is `pp_call_i` (or the reverse) is the same dispatch with the result
  discarded, but it calls another function, so the object code differs and the mutation evidence of the file can't
  be carried over by G-obj: 163 sites in 48 files stayed after checkpoint 2b; checkpoint 3 (below) wrapped them
  (104 call edits in 44 files) except 22 edits in 5 files;
- bespoke call macros that take the callee as an argument (`H(addr, nm)`, `CALL0(addr, nm)` in
  `audio/musyx/macHandle.c`, `render/race_prepare_step.c`, `camera/setcamview.c` ...) and calls through a computed
  address (`pp_call_i(pp_ld_u32(table + i * 4), ...)`): about 175 sites;
- a name that belongs to two addresses, is not a C identifier (`main`), or has no reviewed name.

A function with an implicit register interface (the IPA maps) is wrapped like any other: the macro expands to the
identical `pp_call`, and regcheck still checks the IPA maps. A call through a file's own pass-through call macro
(`#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)`, in the front end and the boot
layer) is rewritten at the macro call, and the macros built on them (`#define COL(c) CV(0x800B42F0u, "i", "font_size_set",
1, A(c))`) at their definition: the body becomes `font_size_set(c)`.

**Debug labels.** The label string of a wrapper is the function's current name. A site whose label was stale
(`func_XXXXXXXX`, an old name: 54 label changes, `tools/refactor/data/call_label_renames.tsv`) changes it, and G-obj
is run with `--string-renames` on that table, so the `__cstring` pool is compared modulo exactly those pairs.

**Tools.**

- `tools/refactor/gen_call_wrappers.py` scans every site (the rewriter's `callscan` pass), decides the wrappers
  and writes `game/runtime/rom_calls.h`, `tools/refactor/data/call_wrappers.tsv` (the table the rewriter reads) and
  `call_wrappers_kept.tsv`. Regenerating after the rewrite gives the same three files.
- `rush-rewrite` has two new passes. `callscan` writes a row per site and the clash set. `callwrap` rewrites a site
  the table covers exactly (same kind, signature, argument count) at plain source locations or at a call of a
  pass-through call macro (`callwrap` also rewrites the bodies of macros that are one such call): the argument
  `pp_ai((u32)(i + 1))` becomes `i + 1`, a `(u32)` cast on a pointer stays, a `(s32)` cast on a discarded result
  goes, a `(s32)` cast on a used result goes when the wrapper returns `s32`, and a used result the macro would give
  as `s32` where the old code saw `u32` gets a `(u32)` in front unless the context cannot tell (a test for zero,
  `==` against a value of at most 32 bits, a store or argument of at most 32 bits). A call whose arguments hold
  another convertible call waits one round. The pass adds `#include "rom_calls.h"` after the last top-level
  include before the first call. `tools/refactor/run.py --passes callwrap --callwrap TABLE` runs it.
- `tools/port/regcheck.py` reads the macro definitions and treats every call of a wrapper in a unit that includes
  the header (comments and strings left out) as the `pp_call` site it expands to, so every check still sees it and
  its count of checked sites does not drop (3,469 sites, up from 3,458, because a macro body that calls a wrapper
  is a site; 1,541 inlined copies, 107 IPA addresses, 1,799 hand-lane sites); it also reports how many sites go through a wrapper. New check `WRAPDEF`: a wrapper definition it cannot
  parse, whose argument count disagrees with its signature, or that differs from the registered port's signature.
  `tools/port/stubs.py` reads the sites the same way.
- `tools/port/mutate.py`, `mutgate.py` and `mutgate_w2.py` found a port by the generator's comment
  ("mechanically ported"), which the header rewrite removed. They find `pp_NAME`'s definition by name
  (`tools/port/fnbody.py`) and take the source file from `game/runtime/manifest.tsv` (the JSON manifest of the oracle
  suite still names `gen/<part>/` paths); `mutate.py` takes its link inputs from the Makefile like `mutgate.py`;
  `mutarchive.py` finds wave-1 sources the same way. The coverage-3 tools under `game/tests/oracle/coverage/3/tools/`
  have the same marker lookup and are broken in other ways (they read `gen/manifest.json`); they are left alone.
- `tools/refactor/scan.py` gives accesses spelled in the arguments of one wrapper call an ordinal, so they don't
  collapse into one row (the progress report counts 51,567 accesses and 6,907 registry calls, as before).
- G-obj: a header that exists only in head (`rom_calls.h`) is no longer a difference by itself; every unit that
  includes it is compared.

**Results.** Checkpoint 1 (`game/race/`): G-obj 45 pairs identical. Checkpoint 2a (all of `game/`, 6,300 call sites
wrapped, 1,199 wrappers, 87 named `rom_<name>`): G-obj 892 compile pairs identical under the label string renames;
`carry_evidence` 726 re-stamped, 0 refused. Checkpoint 2b, the one change that is not object-identical:

**`voice_play_3d` signature.** The registry said `ifffffiiii`, ten call sites passed `iiffffiiii`. The ROM stores `a1`
to its frame (`sw a1, 60(sp)` at 0x800AED88) and never loads it back (`60(sp)` is not read anywhere in the 636
bytes; `a2` is, as a float, from `64(sp)`), so the second argument is an int nobody reads and the sites were right
(the sibling `voice_play_3d_checked`, 0x800AEFE0, has `iiffffiiii` too). No port bug. The registry signature is now
`iiffffiiii` (`audio/voice_play_3d.c`, `runtime/manifest.tsv`, `tools/coverage/data/dispatch.tsv`), the one site that
passed a float (`race/race_frame.c`, the word 0x801141B0 as an f32 bit pattern) passes the same word as an int, and
the eight allow-list lines of `regcheck_allow.txt` are gone. This changes two files' object code (G-obj shows
`voice_play_3d.c` and `race_frame.c`), so its gates are the wave-1 oracle (56 differentials pass), G-ram, and a
re-run of the mutation pass on `voice_play_3d` (8 of 8 killed, re-archived).

Four names differed between `game/runtime/manifest.tsv` and `tools/coverage/data/levels.tsv` (0x8009DC50, 0x8009DD18,
0x800ACA9C, 0x800E2A64). The manifest names are the reviewed ones (`tools/port/data/names.tsv` records each rename and
why); `levels.tsv` is generated from `functions.csv`, which still had the decomp's names. `functions.csv` has the
manifest names now.

**Checkpoint 3: the discarded-result sites.** `run.py --passes callwrap --callwrap-loose-kind` converted 126 call
edits in 49 files, at sites whose result is discarded and whose address has a wrapper of the other kind (`pp_call_v` ->
`pp_call_i` or the reverse). It is not object-identical (G-obj shows another runtime entry in every one of those
files), so the evidence of each file was measured again instead of carried:

- G-ram 22 of 22 sessions identical every field against the base (the whole-game proof that the behaviour is the
  same); `run_all.sh` 21 pass, 0 fail, 2 skip (case lines 84 and 282 only); playthrough 6 of 6, `run --modes`,
  `no_rom --strict`, pak gate; Mac app builds.
- Oracle suites: every suite that covers a changed function passes (wave 1, the five wave-2 batches, the race,
  physics, boot and front-end lanes).
- Mutation, re-measured for every changed function: wave-1 `mutgate.py` and wave-2 `mutgate_w2.py --names`;
  the race lane (`mutate_hand.py` on `race.c` 85.9 %, `race_frame.c` 87.8 %, `race_state.c` 85.6 %), physics
  (`mutate_physai.py --only wheel_force` 9 of 9), boot (`bi_huft_build` 91.5 %) and front end (`mutate_fe10.py` per
  function, 82.6 % to 100 %). The line numbers of a file move when a call collapses to one line, and the sample of a
  function (8 mutants, chosen by hash of function name and line) changes with them. A function that fell under 80 %
  on the new sample was measured again over up to 40 mutants, and the reviewed equivalents of
  `equivalent_manual.tsv` were re-keyed to the new line of the same mutant (`audio_init`: the three `pp_ld_u8` loads
  of each of two calls now sit on one line each). Where it still fell under 80 % the file was put back as it was
  and its archive entry restored: `frontend/options_menu_input.c` (67 %), `modes/playgame_state_change.c` (66 %),
  `hud/hud_speed_bg_anim.c` (79 %), `frontend/results_screen_step.c` (75 %) and `render/race_prepare_step.c` (70 %),
  22 sites that stay `pp_call_*`. The mutation sample they fell short on is the real weak spot, not the wrapper.
- Result: 44 files changed object code (G-obj: the 44 files only, 45 units, nothing else), every class unchanged by
  ROM address (`reachmap.py report` 1664 of 1664, `levels.tsv` identical), regcheck 3469 sites 1541 copies 0 errors,
  voidret 0, hwonly 824 rows with the same keys.
- Three mutation tools had been left behind by earlier changes and are fixed here: `mutgate_w2.py` looked for the
  port sources under the batch directory (they are in the subsystem directories), `mutate_boot.py` did not link
  `math/sign_extend_call.c`, and `mutate_fe10.py` neither linked `scene_node_create_for_views.c` /
  `sign_extend_call.c`, nor passed the IPA map path to the oracle, and took its targets from marker comments that
  the header lane removed (it still takes `--file --funcs --targets`; the per-function targets of the front-end
  mutation runs are in the git history of the markers, commit 41e93b86).
- Raw `pp_call_*` sites left in `game/`: 540 (203 spelled `pp_call_*`, 337 through a call macro): overlay
  addresses 183, vararg functions 119, calls through a computed address 68, forms that differ from the wrapper of
  their address 155 (92 of them through bespoke call macros that take the callee as an argument; the 22 reverted
  above), registry signature differs 13, name not usable 2.

## Phase 2: typed state over the current addresses

Gate: G-ram and the ROM oracles. G-mips starts here.

- Define the game state as C structs (cars, players, race, track, camera, HUD, menus, audio, controller, save),
  laid over the RDRAM mirror at their current addresses. Every byte stays where it is.
- The mirror is still big-endian, so fields are read and written through typed accessors such as
  `LD(car(i)->speed)` and `ST(car(i)->speed, v)`. The macro takes the field's address inside the mirror and its
  type, and emits the same `pp_ld_*` / `pp_st_*` call. The code reads like struct code and the behaviour is
  unchanged.
- Pointers stored in game state stay 32-bit offsets (`u32` handles, read with `PTR(T, h)`), not host pointers.
  That keeps the block relocatable, copyable for rollback, and the same on 32- and 64-bit hosts.
- Heap and stack data in RDRAM (the game's allocator, the `pp_sp` frames) get their types where they are
  allocated.
- The state map is the starting point. Its conflicts (`tools/refactor/data/conflicts.tsv`) are decided here:
  each address read with two widths becomes a C union or a copy helper, and the overlay range
  (0x8038A400..0x803BB380), which the front end and the battle HUD use for different data, gets a struct per
  overlay image.
- The 18 files that skipped the `stmtexpr` pass get it now.
- Value-used increments (about 1,000 sites, such as a pointer read and bumped in one expression) can become one
  runtime helper call each, such as `pp_postadd_u32(addr, n)`. This changes the runtime, so it belongs here or
  later.
- The rewriter gets a state-map pass for this phase: it rewrites `pp_ld_*` / `pp_st_*` calls whose address
  matches a state-map field into the typed accessors and leaves everything else alone.
- Exit criterion: zero untyped accesses. Every load and store goes through a state-map field, and the progress
  report shows `raw` = 0. Phase 3 can only convert bytes whose type it knows.

### Phase 2 status: named fields through `LD` / `ST`

`tools/refactor/gen_state_h.py` writes `game/runtime/state.h` and `tools/refactor/data/field_table.tsv` from the
state map joined with `address_inventory.tsv`. `tools/refactor/data/state_macros.tsv` keeps the macro names chosen
so that a regeneration after the rewrite gives the same header. The header has one struct per state object (explicit
padding, `_Static_assert` on size and every field offset, stride equal to `sizeof`). Only fields with a real name
become members. A field the C struct cannot hold stays raw and its table row says why (overlap with a better-used
member, a second width, an inner stride that is not the element size, a name that clashes with a macro or an
identifier of `game/`, an array nested in a struct).

- Scalars and scalar structs are lvalues at their ROM address: `LD(g_num_humans)`, `ST(g_circuit.seed, v)`.
- Indexed fields use the comma form: `LD(players, i, handle)`, `ST(cars, i, step_dt, v)`, `LD(table, i, row, j)`.
  An lvalue `cars[i].f` made clang widen the index to 64 bits and changed the object code, so the address is the same
  u32 arithmetic as the raw access (`base + (u32)i * sizeof(T) + offsetof(T, f)`). The owner kept this form (2026-11-17).
- The `rush-rewrite` pass `fieldrw` (`run.py --passes fieldrw --fieldtable tools/refactor/data/field_table.tsv`)
  rewrites a `pp_ld_*` / `pp_st_*` call whose address resolves to a named field of the same width and type.
  A site with a different signedness stays raw (no casts added).
- Checkpoint 2 result: 683 files rewritten plus the pilot (`unlocks`, `modes`), G-obj 743 compile pairs identical,
  18 files whose object code differed were put back as they were (`audio/audio_options_input.c`,
  `audio/musyx/{hw_frame_begin,hw_subframe_process,snd_audio_frame,voiceAllocate,voiceInit,voice_free_list_init}.c`,
  `cars/car_mass_scale_calc.c`, `frontend/{font_size_set,gfx_frame_begin,options_menu_input,text_font_set}.c`,
  `hud/hud_icons_task.c`, `input/car_controls.c`, `physics/antispin_gain_get.c`, `render/{gfx_fill_screen,video_options_screen}.c`,
  `save/ghost_save_update.c`). Evidence re-stamped, 0 refused.
- Local macros (checkpoint 3). `fieldrw` now also rewrites a call that sits in a macro: a call written in a macro
  argument is rewritten at its spelling in the file (`foo(pp_ld_u32(0x...))` where `foo` is a macro); a macro whose whole
  replacement list is the call (`#define LDF(a) pp_ld_f32(a)`, an alias such as `#define F pp_ld_f32`) is rewritten at
  every use whose address resolves to a named field; a macro of the file with no parameters whose body holds the call
  (`#define NPL() ((s32)pp_ld_s16(0x8014A108u))`) has the call rewritten in the `#define` (every use is the same
  address). Result: 2,193 sites in 249 files (2 of them macro bodies), G-obj 309 compile pairs identical, G-ram 22 of
  22, `run_all.sh` 21 pass / 0 fail / 2 skip, playthrough 6 of 6, `run --modes` PASS, `reachmap.py report` 1664 of
  1664 (unchanged), regcheck 3469 sites 0 errors, `carry_evidence` 177 re-stamped 0 refused. The 21 files whose
  object differs (the 18 above plus `frontend/fe10_cheats.c`, `audio/snd_listeners_init.c`, `runtime/shims/shims.c`)
  stay as they were. Left in macros: 1,268 forwarding-macro sites whose address is a pointer or local (`LDF(nav + 0xC)`,
  `P_ACTBANK(pfs)`), 147 macro shapes the pass does not take (macro with parameters whose body is more than the call, a
  value written outside the body).
- Left: unnamed fields, pointer and stack based addresses (heap types are the next step), type-mismatch sites, the
  macro sites above, and the 21 files above. Phase 2's exit criterion (raw = 0) is not met.

### Recorder v2 and pointer types (proposals)

`PP_TRACE=1` (default build unchanged, G-obj 0 different) now also records per source site: the `pp_ld_*` / `pp_st_*`
macros pass `__FILE__`, `__LINE__`, `__func__` and the address expression text (`#a`), so `pp_ld_u32(obj + 496)` is
recorded as site text `obj + 496` with its addresses (16 distinct per site, with counts) and the heap allocation each
fell in (allocating port + size; the heap allocators call `pp_trace_alloc` under `#ifdef PP_TRACE`).
`tools/refactor/record_access.sh` merges the 22 sessions into `data/site_trace_raw.tsv.gz`;
`tools/refactor/site_trace.py` splits each text into base + constant offset, takes base = address - offset and places
it (heap allocation, curated array, state struct, trace record, stack) into `data/site_trace.tsv.gz`;
`tools/refactor/pointer_types.py` votes per (function, variable) and writes `data/pointer_types.tsv` and
`data/record_layouts.tsv`. A type name is a container (an allocation site, an array element type, a state struct), not
a decided C struct. Not attributed: sites in functions no session reaches, bases that are not a plain variable
(`*[sp]`, nested loads), and variables whose recorded bases fall in no known region.

`tools/refactor/record_names.py` links the record types to the state map (`data/record_struct_map.tsv`,
`data/record_field_map.tsv`: 440 types, 395 linked, 2,577 of 8,701 field sites on a named field; `T+N` shifts by N,
`T+*` is resolved per site from the recorded base addresses) and writes the naming work lists
(`names/rec_worklist.tsv`, `names/rec_batch_NN.tsv`, about 60 fields each, with accessors, code excerpts, allocation
site and pointer edge) for the fields that stay unnamed.

## Phase 3: host byte order

Gate: G-block and G-trace.

- Switch the state block to host byte order, and turn `LD` / `ST` into plain field access with a mechanical
  rewrite. `car(i)->speed` becomes ordinary C.
- The ROM oracles stop applying here, because the MIPS interpreter they compare against is big-endian. G-block
  and G-trace take over.
- Resource loading (the extracted game data) converts at load time, field by field, using the same struct map.
- This is one coordinated switch for the whole block, done once phase 2's exit criterion is met everywhere.
- Pointers in game state become real C pointers (owner, 2026-11-17), so code reads `car->model_node->parent`
  with no handle wrappers. Rollback restores state in place, so pointers into the block stay valid. On the N64
  pointers are 4 bytes and the ROM layout still holds; on a 64-bit PC, structs that contain pointers grow, so the
  layout asserts apply to pointer-free structs (and to all structs on an N64 build).
- Anything that hashes or transfers state (desync hashes, mid-match joins in `game-online/`) uses routines
  generated from the struct map that write each pointer as its offset from the state block's start and turn
  offsets back into pointers on arrival, so the result is the same on every machine. `game/` and `game-online/`
  share this.

## Phase 4: structure

Gate: G-trace and the whole-game gates.

Now the code may change shape:

- Turn registry calls into direct C calls with real prototypes.
- Merge the one-function-per-file sources of each subsystem directory into modules of related functions.
- Inline trivial helpers, merge duplicated per-mode copies, and turn `goto`-shaped flow into structured flow
  where that reads better.
- Drop the build-history names that are left: wave1, wave2, fe10 and the batch names of the oracle suites
  (`game/tests/oracle_<batch>`, and the evidence data keyed by batch).
- Check names against host-side symbols (libc, SDL, the shims) before the `pp_` prefix is dropped: names like
  `strcmp`, `memmove`, `engine` and `controls` would clash.

Phase 4 doesn't end. It becomes ordinary maintenance.

## Constants and enums

Game modes, button bits, slot counts, controller patterns and the like become named constants and enums. Each
value is checked to be the same number, so G-obj still holds. This was part of phase 1 in the original plan
and hasn't been done yet. It can be done next to any of the steps above.

## After the readability work

`game-online/` is copied from `game/`. Then 16 players (the owner's decision: grow the per-player arrays inside
the state block), then online play. Phase 2's struct map is what makes the 16-player widening a series of
reviewable edits instead of address arithmetic. See `references/online-play.md` for the online side.

## Order of work

Each phase runs by subsystem, smallest and best understood first:

1. input and controller, unlocks, crash, debug menu: small, so they prove the tooling.
2. HUD, modes, front-end menus.
3. race, physics, cars, AI, track, camera, objects.
4. render, audio, boot and OS.

Phase 3 is the exception: it is one switch for the whole block.

## Risks

- The state map is wrong in places: a field whose type differs between uses, or an overlapping union. Phase 2
  finds these, because G-ram fails or the rewriter sees two types at one address. Real unions become C unions.
- Byte-order bugs in phase 3, where code reinterprets memory (copying a struct as words, checksums, the save
  format). G-block finds them. The save data and the Controller Pak format stay big-endian on disk and convert
  at the boundary, so saves stay compatible.
- Gate cost. G-ram compares every field of every session. It already compares per-field hashes and only dumps
  memory on a mismatch. If it gets too slow, `--quick` is for iterating, and the full run is for merges.
- Evidence going stale. A rewrite that G-obj can't clear drops functions out of V3 until they are measured
  again. Keep steps small enough that G-obj clears them.

## Open questions

- Hand-vs-hand duplicates. Three ROM addresses still have two hand ports, and the one that runs isn't the one
  with the mutation evidence: 0x800D7D40 / 0x800D7DC4 (`slot_release` / `slots_release` in
  `game/boot/boot_players.c` run; `game/frontend/fe10_mainui.c` has the evidence), 0x8000BE70 `osAiSetNextBuffer` and
  0x80010110 `osYieldThread` (`game/boot/boot_os.c` runs; `game/audio/audio_adapters.c` has the evidence and is
  used by the audio native harness). The one that runs needs its own mutation-checked oracle cases first, then
  the other copy can go.
- Seven dead functions still have a live `pp_call` caller, in a branch the coverage sessions never reached
  (0x8008B2B4 `rand`, 0x80091F34, 0x800A133C, 0x800A5560, 0x800B7128, 0x800D54E0, 0x800B3F28). Either those
  branches are dead too and the call and callee can go together, or the ROM reference scan missed a reference.
  This needs a check on the ROM side.
- `anim_path_reset` (0x800C085C) in `game/objects/anim_path.c` is a second copy of a function the registry runs,
  kept because the objects oracle tests it. `game/objects/objmath.c` (`rom_quat_slerp`, `rom_asin_acos`) has
  no callers left. Both are candidates for the next cleanup.
- Proposal, not decided: test case files inside `game/` that name their fixtures by old paths could be
  rewritten so `game/` is fully self-contained.

## Queued features (game-online only)

These are owner requests for the updated version. They don't land in `game/`, which keeps the original N64
prompts and the 4:3 HUD.

### Controller button prompts

Requested 2026-11-15. Modern button prompts with controller detection, on Windows, Mac and web. They must fit
the Rush UI. Starts once `game-online/` exists.

- Source art: Kenney "Input Prompts" 1.5 (CC0, public domain; crediting Kenney is optional). It covers Xbox,
  PlayStation, Switch and Switch 2, Steam Deck and Steam Controller, generic pads, keyboard and mouse, as PNG
  (64 px and double), SVG, sheets and fonts. The owner has the download (`kenney_input-prompts_1.5.zip`). Only
  the glyphs we use get committed, under `assets/input_prompts/`, with the licence file.
- Fit the Rush UI. Kenney's flat glyphs are only the shapes. Each prompt is redrawn in the game's own style: the
  menus' metallic bevel and gold and silver highlight states, the palette of the N64 A and B icons, and the
  exact pixel size of the original icon at the game's native resolution. No host-resolution overlay and no
  blurry scaling. Match against ground-truth captures of the real menus, compared side by side at native scale,
  and render through the game's own pipeline.
- Where they draw. The game shows N64 buttons as textures (the MAIN MENU A and B icons), in text (PRESS
  START), and as an N64 controller picture on the controls screen. Step 1 is a survey of every such texture and
  string (texture hashes from the renderer, string-table entries). `references/front-end-screens.md` and
  `references/input-and-controls.md` describe those screens.
- How. The renderer's texture override (keyed PNGs replace a game texture; see
  `Rush2049-Mac/Sources/RenderHLE/RHLETextureCache.swift`), with one pack per controller family, chosen at run
  time. Text prompts get inline glyphs in the game's font atlas. The controls-screen controller picture is
  redrawn per family in the same style.
- Prompts follow the binding. Each N64 button maps to whatever the host has bound to it for that player, so a
  rebind changes the glyph. With 16 players, each player's prompts follow their own device.
- Detection. Windows uses SDL `SDL_GameControllerGetType`, Mac uses Game Controller `productCategory`, and web
  uses the Gamepad API `id` (vendor and product ids). Keyboard falls back to key glyphs. Prompts switch when the
  player switches device.

### Widescreen HUD

Requested 2026-11-16. Starts after phase 2, because it needs the named HUD state.

Widescreen already works for 3D: the renderer widens the 3D view to the window's aspect and feeds the wider
view to the game's culling (`clip_x_scale`, in `game/render/rdl_driver.c` and the Mac and Windows renderers),
while all 2D stays a centred 4:3. In `game-online/`, the HUD is anchored to the screen edges at wide aspects.
Positions come from the game's own HUD layout code (`game/hud/` and the HUD callbacks, described in
`references/hud-and-minimap.md`), given the host aspect as a parameter, never by stretching rectangles.
Full-screen 2D menu backgrounds get a widescreen treatment too (extended or framed), designed in the Rush UI
style like the button prompts.
