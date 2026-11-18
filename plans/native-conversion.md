# Native conversion: guide for Stage 2 lanes

Branch `native/base` is the integration of Stage 1. This page says what is on it, what is not, and how a Stage 2 lane
converts a function. Statements about things that exist were checked on this branch; items marked **proposal** are
not implemented and are the lane's or the owner's decision.

End state (owner decision): ordinary C with native structs, typed pointers, real locals and structured control flow,
and no emulated memory for game state. Display lists stay a byte command buffer (output to the GPU, not game state).
Order of work stays as in `plans/refactor.md`: the faithful port is frozen first; the native tree is separate.

## What Stage 1 delivered

| lane | on `native/base` | what it gives a Stage 2 lane |
|---|---|---|
| S1-loaders | yes: `game/native/loaders/`, `tools/loaders/`, `plans/native-loaders.md` | typed host-order structs for every resource format, an N64-address map, round-trip serializers, the acceptance run |
| S1-harness | yes: `tools/native/{diffcheck,dc.py,record_calls*,proof.sh,harness/,proof/}`, `PP_CALLREC` recorder in `game/runtime/pp_registry.c` | per-function differential against the recorded calls, perturbation, mutation |
| S1-audit-a..d | yes: `tools/native/address_audit_{a,b,c,d}.*`, merged by `tools/native/address_audit_merge.py` into `address_audit.tsv` / `.md` | 6,661 rows of address and memory-image dependences with a rule for each class |
| S1-core | **no**: `native/s1-core` has no commits beyond the Stage 1 start | see below |

### What is missing because S1-core did not run

None of these exist on `native/base`, so no lane may assume them:

- `game/native/types.h` and the layout table generator (`tools/native/gen_native.py`). Field names are not yet turned
  into native structs. `native/base` was cut from `main` at the commit that already held the current `rec_fields.tsv`, so
  `git merge main` was a no-op; nothing consumes the table for native structs yet. When the naming lane lands more names
  on `main`, merge `main` into the lane branch before generating.
- The generated serializer (`dc_native_import` / `dc_native_export` of `tools/native/harness/dc_iface.h`) and the
  22-session round trip over it. `diffcheck --state` therefore has no real state module except the three hand-written
  ones in `tools/native/proof/`.
- The G-ram adapter (serializer path equals direct path).
- The native allocator API and the display-list buffer interface.

A Stage 2 lane that needs one of these stops and reports; it does not write a private version, because the serializer and
the struct set must be one for the whole game (they decide the desync hash, plans/online.md).

## Conventions (**proposal** where marked; the audit rules below are binding)

- Names: struct names are the record type names of `tools/refactor/data/record_table.tsv` (`Car`, `Player`, ...); field
  names are `field_name` of `tools/refactor/names/rec_fields.tsv`, which is the single source and is merged from the
  naming lane on `main`. Never invent a field name in a native file: change the table on `main` and regenerate.
  A rushtherock name is used only where its row says `source: rushtherock ...` (naming policy of `plans/refactor.md`).
- Types: `u8 s8 u16 s16 u32 s32 f32 f64` as in `game/runtime`. No `size_t`, `long`, `uintptr_t` or host pointer in a struct
  that is part of sim state (it is hashed and serialized); a pointer there is a typed `T *` that the serializer writes as an
  offset from the state block start. **Proposal:** sim state in one block, so an offset is well defined.
- Pointers: a field or local that holds an address is `T *`, an index, or an opaque handle; never `u32`. Code addresses
  are function pointers, or an enum id with a dispatch table where the value is hashed or serialized (audit R3).
- Locals: no `PP_FRAME`, no `_fp`/`fp + off`. Frame slots become locals; `fp + off` arguments become `&local` or a local array.
- Control flow: structured (`for`, `while`, `switch`); no `goto` unless the decompiler output has no honest loop form;
  no register names (`v0`, `s1`, `a0`) as variable names.
- Function boundaries stay as they are (rule 4 of `plans/refactor.md`): the ROM oracles and the recorded cases work per function.
  Keep `ROM: 0x... (N bytes)` in each header comment, `pp_info_<name>` and `pp_thunk_<name>`.
- Calls to functions not yet converted keep going through `pp_call_*`; a direct call into a function in another file is
  not intercepted by the harness (it runs for real and is not in the call log).
- Never touch `game/runtime/` (state.h, records.h, pp_rt.h, pp_registry.c, the mirror, the accessors). It is converted
  once, at final integration, when no function reads the mirror any more.
- Never commit ROM-derived data: `*.dcc` recordings, fixtures, extracted resources are gitignored. Use
  `tools/refactor/link_game_data.sh`, and remove the links when done.

## The address-audit rules

`tools/native/address_audit.tsv` is one table: `id slice file function line class slice_category subcategory risk traced
trace_evidence relies_on native_replacement rule production`. Before converting a function, list its rows:

    awk -F'\t' '$4=="FUNCTION"' tools/native/address_audit.tsv

Each row says what the function relies on (`relies_on`) and what it becomes (`native_replacement`). Every row for a function is
resolved in the same change, or the lane reports it as not converted. `traced`: `line` the row's line ran in the 22
sessions, `func` only the function ran, `no`/`host`/`n/a` not reached or not game code. For `no` rows the lane adds its own
case (perturbation or a targeted test); the sessions cannot prove them (slice D rule 18).

Common classes and what they become (full text of every slice's rules is in `tools/native/address_audit.md`; where two
slices differ, the stricter applies):

| class | rows | rule in one line |
|---|---:|---|
| ADDR_VALUE | 2,732 | no integer holds an address: typed pointer, index or handle; function addresses become function pointers or enum + table; no ordering/difference/mask of pointers of different objects; equality only inside one array or pool; never derive identity from an address |
| PTR_ARITH | 1,068 | `literal + i*stride` and `LD(arr,i,f)` become `arr[i].f` over a declared array with its real length; end-address loops become index loops; assert bounds in debug builds |
| OUT_OF_RECORD | 300 | test the bound first; a negative offset from a base becomes a field of the enclosing record; sizes asserted (cars 6, not 8; level-object pool 130; polygon pool 200) |
| PUNNING | 739 | one named field per offset and one type per field; unions only where the record really has two meanings, active member stated; float/int bit puns through one helper at the file, display-list and hash boundary; formats convert at the boundary with explicit big-endian helpers; checksums run over serialized bytes |
| PRIOR_MEM | 943 | every value read before a write gets an explicit initialiser (zero-initialised storage, const table from the extracted data, or the loader); a stale frame word the trace shows becomes the owner's state; reading freed memory is a bug to remove |
| DMA_CACHE_SEG | 192 | cache ops, KSEG masks, `osVirtualToPhysical`, PI DMA vanish into the loader or the renderer; game code never masks 0x80000000 |
| EMU_FRAME | 591 | frames become locals; do not reproduce the frame aliasing of `race_rank_update` / `race_finish_place` above 6 cars (ordinary arrays of MAX_CARS) |
| ALLOC_ORDER | 84 | pool slot selection and list orders are behaviour: first-free scans, ascending free lists at start and LIFO after remove, newest-first used lists, pre-increment counters; test by replaying the recorded allocation sequence; nothing may depend on heap free space; overlays become typed modules with an explicit BSS reset |
| SYNC_LOCK | 12 | keep the atomicity: mutex or handoff with the same scope |

Specific findings that decide design, named by the slices: `scene_node_free` reads `models[-1].id` and `poly_record_free`
reads `prim_pool[-1]` (slice C, trace-confirmed); the real car count is 6; the RNG `g_seed` is advanced by `rand` and an
inlined copy in 22 files, so the call sequence per function stays exact; no RNG input derives from an address (slice D);
stale-word dependences in `race_route_progress`, `hud_place_counter_draw`, `pak_poll`, `crash_effect_spawn`,
`object_box_car_collide`, `OverlapTarget`, `mat3_mul_vec3` / `vec3_mul_mat3` (slice D); audio must not influence sim state
(slice B R19). The Expansion Pak flag is a build constant. Static arrays with an unverified index bound (the 34 of
`array_real_counts.tsv`, slice A) need a bound check per conversion: an allocation trace cannot see them.

## Resources

Game code receives loaded resources through `game/native/loaders` (`nl_res_load`, typed accessors `nl_res_objs`,
`nl_res_strings`, `nl_res_road`, ...; the address map `NlAddrMap` converts pointer to N64 address and back for the
renderer's display-list words). The loaders are verified byte-identical to the game's loaders in the 22 sessions
(`plans/native-loaders.md` lists what is not: heap-move relocation, Controller Pak file system, ghost save, road and song
byte runs kept as bytes). A lane never parses a resource itself.

## Verifying a function

The tool is `tools/native/diffcheck` (full text: `tools/native/README.md`).

1. Record once (needs ROM-derived fixtures, 22 sessions, about 3 minutes for a few functions, 643 MB for all; output is
   outside the repo, `DC_CASES` or `$TMPDIR/native-cases`): `tools/native/record_calls [--fn a,b] [--out DIR]`.
2. Convert the function in a scratch copy of `game/` (or in the lane tree), keeping `pp_info_<name>` and the thunk, with no
   `PP_FRAME`.
3. `tools/native/diffcheck --state STATE.c --tree TREE FUNCTION|FILE|0xADDR` replays every recorded call: arguments in,
   return value, every touched word at exit, no stray write, every callee call in order. Exit 0 iff every case passes.
4. `--perturb 24` adds varied cases computed by the unconverted port as reference (`--ref-tree` or `--ref-rev`). A
   perturbed case outside the function's domain fails and is reported with its hash; `--skip HASH` is allowed only with the
   reason written in the commit message.
5. `--mutate [--per 8|12] [--archive]` applies the mutation operators to executed native lines. The bar is V3: kill
   rate at least 80%; below that the function is not done. The harness cannot see out-of-bounds native writes (for example
   `player < 4` mutated to `<= 4` into a neighbouring global): add an assertion or a bounds test for each array index.
6. `--archive` writes the result into `tools/port/data/mutation/*.json` with `"via": "native-diffcheck"` and the source sha.

State module: `harness/dc_iface.h` is the contract (`dc_native_import(rdram, scratch)`, `dc_native_export`, optional
`dc_native_patch`). The generated serializer must implement it (missing, see above). Without `--state`, `state_identity.c`
runs the existing ports and is how the harness is proven. `tools/native/proof.sh` is the worked example with three
hand-converted functions.

Not recordable and so not verified by diffcheck: calls during which another host thread ran, calls that depend on host
state outside RDRAM (audio hardware tables, the display-list buffer), a callee that writes into the function's own frame,
functions that touch more than 65,536 words, and the 250 functions of the identity baseline with no registry entry (204
hand ports registered by `boot_adapters.c` / `hand_adapters.c`, 46 host functions). `hw_ai_thread` and `race_init` failed
in the identity baseline of the harness lane; `race_init` was not diagnosed. These need their own test (the lane adds one) or
the whole-game gate.

Whole-game gates stay required at every merge: `game/run_all.sh` (21 suites pass), the regcheck inside it, and G-ram
(`tools/refactor/gram.py`, 22 sessions) while the mirror is the reference. Once a function no longer touches the mirror its
words come from the serializer, so G-ram runs through the G-ram adapter (missing, see above).

## What not to touch

- `game/runtime/` (converted at final integration).
- `tools/refactor/names/*`, `tools/refactor/data/*` and `main`'s name tables: names are changed only by the naming lane on `main`.
- The slice audit files `address_audit_{a,b,c,d}.*`: edit the slice, rerun `address_audit_merge.py`, commit both.
- `tools/port/data/mutation/*.json` entries of functions you did not convert.
- Anything ROM-derived in git.
