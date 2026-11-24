# Native conversion: guide for Stage 2 lanes

Branch `native/core` is `native/base` (the integration of Stage 1) plus the native state: the generated structs, the serializer,
the address map, the native heap and the loader wiring. This page says what is on it, how a Stage 2 lane converts a function, and
what is still open. Statements about things that exist were checked on this branch; items marked **proposal** are not
implemented and are the lane's or the owner's decision.

End state (owner decision): ordinary C with native structs, typed pointers, real locals and structured control flow, and no
emulated memory for game state. Display lists stay a byte command buffer (output to the GPU, not game state). Order of work stays
as in `plans/refactor.md`: the faithful port is frozen first; the native tree is separate. `game/` behaviour is unchanged on this
branch: everything new is under `game/native/` and `tools/native/`, plus the G-ram adapter in `tools/playable/run` / `run.c` and
`tools/refactor/gram.py` (tools, not game objects).

## What is on the branch

| lane | on the branch | what it gives a Stage 2 lane |
|---|---|---|
| S1-loaders | `game/native/loaders/`, `tools/loaders/`, `plans/native-loaders.md` | typed host-order structs for every resource format, an N64-address map, round-trip serializers |
| S1-harness | `tools/native/{diffcheck,dc.py,record_calls*,proof.sh,harness/,proof/}`, `PP_CALLREC` recorder in `game/runtime/pp_registry.c` | per-function differential against the recorded calls, perturbation, mutation |
| S1-audit-a..d | `tools/native/address_audit_*`, merged into `address_audit.tsv` / `.md` | 6,661 rows of address and memory-image dependences with a rule for each class |
| S1-core | `tools/native/gen_native.py`, `game/native/{types.h,native_layout.c,nat.h,native_ser.c,nat_heap.*,nat_res.*}`, `tools/native/{native_layout.tsv,native_raw.tsv,native_model.md,heap_types.spec}` | the native structs and globals, the layout table, the serializer, the allocator, the loaders on the allocator |

## The native state (S1-core)

### Generation

`python3 tools/native/gen_native.py` reads `tools/refactor/state_map.tsv` (+ `data/address_inventory.tsv`, `arrays.tsv`,
`array_real_counts.tsv`), `names/rec_fields.tsv` (the names of the naming lane, rushtherock names included, `source: rushtherock`),
`data/record_struct_map.tsv`, `record_layouts.tsv`, `pointer_fields.tsv`, `access_trace.tsv.gz` and the hand-written
`tools/native/heap_types.spec`, and writes `game/native/types.h`, `game/native/native_layout.c`, `tools/native/native_layout.tsv`,
`tools/native/native_raw.tsv` and `tools/native/native_model.md` (counts, what is left out, renamed, views). `--check` verifies
that the committed files are current. When the naming lane lands more names on `main`, merge `main` into the lane branch and
regenerate; never invent a name in a native file.

### What a block looks like

- A **root** is one global state block, an ordinary C global with the name of its state-map block: `u32 unk_8010FDA0;`,
  `f32 tick_len;`, `or_enable_t or_enable[4];`, `Car cars[6];`. A scalar array whose N64 stride differs from its width
  (`u16` at stride 0x1B0) is still a plain array; the N64 stride is in the table.
- A **struct** is named after its record type (`Car`, `CarData`, `StuntTrick`, ..., `heap_80097798_12864` for a heap record type
  named by allocation site and size) or `<block>_t`. Members are in N64 offset order with natural alignment and no padding
  members: bytes no code reads or writes are not state and have no member. `sizeof` differs from the N64 stride; the table has both
  (`tools/native/native_layout.tsv`: `n64_off`, `native_off`, `width`, `count`, `es` = N64 element stride, endianness, kind).
- A member is a scalar (`s8 u8 s16 u16 s32 u32 s64 u64 f32 f64`), an array (`count` elements, element k at N64 offset
  `off + k * es`), a **pointer** or an untyped `bytes` run. A pointer member is a typed `T *` where the access tables name the
  pointee (73 pointer members, 28 typed; `heap_types.spec` adds the ones the tables miss), else `void *`.
- Overlapping accesses of the same bytes (the same word read as `u32` and as `f32`, as two `s16`): the best-used field is the
  member; a field of the same offset, width and shape becomes an alternative in an anonymous union with it (value-exact, same
  width). **Only the first member of a union is filled and written back by the serializer: native code that writes an
  alternative loses the write.** A different width is a *view* that stays out of the struct (listed in `native_model.md`; a
  converted function reads it with an explicit shift of the member that covers the bytes, the PUNNING rule); bytes covered only by
  a view become a `bytes` member `raw_XXX` of the struct so that no accessed byte is dropped.
- **One home per byte.** The state map holds several overlapping interpretations of the same heap buffers (arrays of different
  strides and records over the same words). The generator keeps, for every N64 byte, the best home (named and record-merged blocks
  first, then by access count) and cuts or drops the others (`native_model.md`: "overlap resolution"). The property is checked
  by the tests (`ser_test`: sum of member sizes equals the size of the merged mapped ranges).
- **Untyped runs.** The access trace lists every address a port touched in the 22 sessions. What no member covers is kept as
  untyped byte runs: one `u8 nat_raw_store[]` and a table `tools/native/native_raw.tsv` (N64 address, length, offset). They are
  state that needs a type: give it a record in the naming lane, regenerate, and the run leaves the list.
- Array counts are the curated ones (`arrays.tsv`, `array_real_counts.tsv`: **cars are 6**, rule R6 of the audit), else the count
  the trace found, else the room up to the next block (at most 64 KB). These are lower or upper bounds of unverified quality
  (the 34 arrays of `array_real_counts.tsv`, slice A): every conversion adds the bound check of the audit rule.
- Names that clash with a macro or a global symbol of `game/` or the C library get `_n` (`vec3_inv_len_n`), two blocks of one name
  get the address (`cars_8014A250`; the curated or best-used one keeps the plain name). Converted files include `native/types.h`
  **instead of** `state.h` / `records.h` (the names are the same macros there).

Measured on this branch (`tools/native/native_model.md`): 14,990 blocks (13,515 scalars or arrays of scalars, 1,475 structs or
arrays of structs) and 108,207 untyped byte runs; 2,394 struct types (45 heap record types, the heap structures `Heap` and `Block`
of the spec); 6,892 members. Of the 3,229,474 bytes any port touched in the 22 sessions, **1,863,857 (57.7%) are in typed members and
1,365,617 (42.3%) in untyped runs**. Of the typed bytes **98,710 are in blocks with at least one real (non `unk_`) name**;
1,858,281 are in blocks whose every member is an `unk_` name made from the access trace (a width and sign are known, a meaning
is not): 2,629 of 18,115 members and plain blocks have a real name. Left out of the model: 617 blocks that code only passes by
address (no size is known), 6,090 heap blocks the static analysis found accesses in without any layout (968,960 bytes: the
untyped runs hold the touched part), 294 record rows of `T+*` types (interior base varies), 110 rows with a name the path grammar
does not parse.

### The serializer (`game/native/nat.h`, `native_ser.c`)

The tables are generated; the engine is table driven and knows no field by name.

| call | meaning |
|---|---|
| `nat_import(rdram)` | image to native: every member of every block; takes a private copy of the image |
| `nat_export(rdram)` | native to image: writes every mapped byte, nothing else (the contract of `harness/dc_iface.h`) |
| `nat_compose(src, dst)` | copy `src`, poison (xor 0xFF) every mapped byte, export: the image the game would have if the mapped bytes came from the native state alone |
| `nat_each_mapped`, `nat_member_bytes` | the mapped N64 ranges, for the one-home test |
| `nat_map_host(n64)` / `nat_map_n64(p)` | the address map: N64 address to native pointer (a pointer to a block, a heap object or a loader object at a member boundary; else a **token**) and back |
| `nat_obj_at(sid, n64)` | the heap object of struct `sid` (`NAT_SID_<name>` of `types.h`) at that address, read from the image copy; typed pointer members make their target objects; the object claims the bytes its members map (blocks inside lose them) |
| `nat_obj_new(sid, n64)`, `nat_obj_free(p)`, `nat_obj_n64(p)` | an object that did not exist before (the allocator); forget one; its N64 address |
| `nat_peek_u32(n64)`, `nat_poke_u32(n64, v)` | a word as the game would read or write it |
| `nat_patch_words(phys, val, n)` | the effect of image words that changed behind the state's back (the harness's callee replay), applied to the members |
| `nat_cell(n64)`, `nat_ptr(n64)`, `nat_scratch_import/export` | the emulated stack is not state: a pointer into a caller's frame gets a cell; `nat_ptr` gives the native pointer for any N64 address |
| `nat_foreign_add/remove/clear` | register native objects owned by someone else (the loaders) at their N64 addresses |

A **token** is a pointer to a cell that stores the N64 value: a pointer field whose value is no member boundary of any registered
object round-trips exactly, and native code never dereferences it (it is what the audit calls an address value). Measured over the
22 sessions (the G-ram run below), about 122 pointer members are imported per field: 69.9% resolve to a block or object member, 23.0% are
null, 7.1% become tokens.

### The native heap and the loaders (`nat_heap.h`, `nat_res.h`)

`struct Heap` and `struct Block` (`tools/native/heap_types.spec`, from `game/memory/heap_*.c`) are native objects with typed
`next`, `prev`, `first`, `last` pointers. The functions answer in N64 addresses and the **same address the game's allocator
gives**, so blocks the state model fixes by address and the recorded return values of diffcheck stay valid:

    Heap *nat_heap_init(heap, end, count, a)  nat_heap_alloc(h, size)  nat_heap_alloc_top(h, size)  nat_heap_alloc_at(addr, size)
    nat_heap_free(addr, tag)  nat_heap_block_size(addr)  nat_heap_find(addr)  nat_heap_block_find(h, addr, tag)  nat_heap_default()

Not mirrored (listed, not hidden): `heap_compact` and `heap_block_relocate` (they move payload bytes: object relocation in the
address map is not built), `heap_handle_alloc` and the handle tables, `heap_system_init`, `heap_poison` (freed bytes are not
state: the poison fill is not reproduced) and the heap lock. A payload that has a record type is made with `nat_obj_new`.

`nat_res_load(heap, id, file, size, flags, mirror, &err)` takes the resource block from the native heap, loads the file with the
native loaders at that base, and registers every native array and byte run of the resource as a foreign object at its N64 address;
`nat_res_release` undoes all three. Display lists stay byte buffers of the loaders; the renderer resolves their address words
through the same map (`nat_map_host`).

## Conventions (**proposal** where marked; the audit rules below are binding)

- Names: struct names are the record type names of `tools/refactor/data/record_table.tsv` (`Car`, `Player`, ...); field names are
  `field_name` of `tools/refactor/names/rec_fields.tsv` (state-map names for the blocks without one), the single source merged from
  the naming lane on `main`. A name the generator needed and no table has is added to `tools/native/heap_types.spec` (`global`,
  `ptrfield`, `struct` lines) as a **proposal** for the naming lane; there are two: `race_clock` (f32 at 0x801543CC) and the `next`
  link of `heap_800992AC_960`.
- Types: `u8 s8 u16 s16 u32 s32 f32 f64` as in `game/runtime`. No `size_t`, `long`, `uintptr_t` or host pointer in a struct that is
  part of sim state (it is hashed and serialized); a pointer there is a typed `T *` that the serializer writes through the address
  map. **Proposal:** sim state in one block so a hash runs over serialized bytes.
- Pointers: a field or local that holds an address is `T *`, an index, or an opaque handle; never `u32`. Code addresses are function
  pointers, or an enum id with a dispatch table where the value is hashed or serialized (audit R3).
- Locals: no `PP_FRAME`, no `_fp`/`fp + off`. Frame slots become locals; `fp + off` arguments become `&local` or a local array.
- Control flow: structured (`for`, `while`, `switch`); no `goto` unless the decompiler output has no honest loop form; no register
  names (`v0`, `s1`, `a0`) as variable names.
- Function boundaries stay as they are (rule 4 of `plans/refactor.md`): the ROM oracles and the recorded cases work per function.
  Keep `ROM: 0x... (N bytes)` in each header comment, `pp_info_<name>` and `pp_thunk_<name>`.
- Calls to functions not yet converted keep going through `pp_call_*`; a direct call into a function in another file is not
  intercepted by the harness (it runs for real and is not in the call log).
- Never touch `game/runtime/` (state.h, records.h, pp_rt.h, pp_registry.c, the mirror, the accessors). It is converted once, at final
  integration, when no function reads the mirror any more.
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
`nl_res_strings`, `nl_res_road`, ...) and, inside the native heap, through `nat_res_load` above; the address map converts a pointer
to its N64 address and back for the renderer's display-list words. The loaders are verified byte-identical to the game's loaders in
the 22 sessions (`plans/native-loaders.md` lists what is not: heap-move relocation, Controller Pak file system, ghost save, road and
song byte runs kept as bytes). A lane never parses a resource itself.

## Verifying a function

The tool is `tools/native/diffcheck` (full text: `tools/native/README.md`). The state module is the generated serializer:

    S="--state game/native/native_layout.c --state game/native/native_ser.c --state tools/native/harness/state_native.c"

1. Record once (needs ROM-derived fixtures, 22 sessions, about 3 minutes for a few functions, 643 MB for all; output is outside the
   repo, `DC_CASES` or `$TMPDIR/native-cases`): `tools/native/record_calls [--fn a,b] [--out DIR]`.
2. Convert the function in a scratch copy of `game/` (or in the lane tree), keeping `pp_info_<name>` and the thunk, with no `PP_FRAME`.
3. `tools/native/diffcheck $S --tree TREE FUNCTION|FILE|0xADDR` replays every recorded call: arguments in, return value, every touched
   word at exit, no stray write, every callee call in order. Exit 0 iff every case passes. (`DC_NOFORK=<case hash>` runs one case in
   the process, for a debugger.)
4. `--perturb 24` adds varied cases computed by the unconverted port as reference (`--ref-tree` or `--ref-rev`). A perturbed case
   outside the function's domain fails and is reported with its hash; `--skip HASH` is allowed only with the reason written in the
   commit message.
5. `--mutate [--per 8|12] [--archive]` applies the mutation operators to executed native lines. The bar is V3: kill rate at least
   80%; below that the function is not done. The harness cannot see out-of-bounds native writes (for example `player < 4` mutated to
   `<= 4` into a neighbouring global): add an assertion or a bounds test for each array index.
6. `--archive` writes the result into `tools/port/data/mutation/*.json` with `"via": "native-diffcheck"` and the source sha.

What the generated state module does for a function: the thunk turns each argument into a native pointer (`nat_ptr(addr)` for a word
the caller owns, `nat_obj_at(NAT_SID_<type>, addr)` for a heap record, `&cars[i]` from the global), the function runs on the native
globals, and the export writes the changes back to the image the harness compares. A callee run through the registry is replayed with
`nat_patch_words`.

Not recordable and so not verified by diffcheck: calls during which another host thread ran, calls that depend on host state outside
RDRAM (audio hardware tables, the display-list buffer), a callee that writes into the function's own frame, functions that touch more
than 65,536 words, and the 250 functions of the identity baseline with no registry entry (204 hand ports registered by
`boot_adapters.c` / `hand_adapters.c`, 46 host functions). `hw_ai_thread` and `race_init` failed in the identity baseline of the
harness lane; `race_init` was not diagnosed. These need their own test (the lane adds one) or the whole-game gate.

Whole-game gates stay required at every merge: `game/run_all.sh` (21 suites pass), the regcheck inside it, and G-ram
(`tools/refactor/gram.py`, 22 sessions). Once a function no longer touches the mirror its words come from the serializer, so G-ram
runs through the adapter:

    GC_BUILD_DIR=/tmp/<yours> tools/refactor/gram.py --native-head       # head runs hash nat_compose(import(image)); base runs hash the image

`--native-head` builds the head runner with `game/native` (the runner `tools/playable/run` links it when the tree has it), and each
session line carries the counters of `run.c --native-image`. PASS says the serializer image equalled the direct image of the base
tree on every field of every session. The standalone tests of the native state (no game, no recordings, ASan + UBSan) are
`tools/native/core_tests.sh`.

## Converting one function: a worked example

`player_state_set(player, value)` (ROM 0x800C9158): `player == -1` sets the enable flag of all four players, `player < 4` of one.

1. List its audit rows (above): the table `or_enable` at 0x80149B64 is a literal address with an index: PTR_ARITH, rule "`arr[i].f` over
   a declared array with its real length". `grep -P "^root\tor_enable\t" tools/native/native_layout.tsv` shows the block: four elements of
   one `s8` member `enabled`, N64 stride 1. `game/native/types.h` has `or_enable_t or_enable[4];`.
2. Write the native function in a scratch copy (`tools/native/proof/player_state_set.c`; it keeps the header comment with the ROM line,
   `pp_info_player_state_set` and the thunk, and includes `native/types.h` instead of `state.h`):

        void player_state_set(s32 player, s32 value)
        {
            s32 i;
            if (player == -1) { for (i = 0; i < 4; i++) or_enable[i].enabled = (s8)value; }
            else if (player < 4) or_enable[player].enabled = (s8)value;
        }

   The bound `player < 4` is the original's: a negative index below -1 would write below the table in the original. Native code cannot
   (and must not), so those perturbed cases fail and are reported: the audit row asks for the bound to be tested first
   (`player >= 0 && player < 4`) and the lane then adds that case to its own test.
3. `tools/native/proof.sh /tmp/<yours>` does steps 1 to 6 for three functions (`player_state_set`, `race_clock_preset`, `tree_walk`) in a
   scratch copy of `game/`: records them, replays the unconverted ports through the harness (identity), the native versions on
   the recorded cases, with 24 perturbations per case, with mutation, and a deliberately broken `tree_walk` that must fail.
4. G-ram with the adapter at the merge.

Results of that run on this branch (`tools/native/proof.sh`, cases from the 22 sessions):

| function | recorded cases | perturbed variants kept | native result | mutants killed |
|---|---:|---:|---|---|
| `player_state_set` | 5 (108 duplicates skipped) | 116 of 118 | recorded 5/5; with perturbation 3 of 98 fail (player below -1: outside the domain) | 2 of 3 = 67%: `player < 4` to `<= 4` survives (the write goes to the next global, invisible to the harness) |
| `race_clock_preset` | 10 (25) | 237 of 240 | all 240 pass | 7 of 8 = 88% |
| `tree_walk` | 40 (252) | 2 of 957 (the callee calls of a variant must equal the recording) | all 42 pass | 2 of 2 = 100% |

`player_state_set` is below the V3 bar of 80% for the reason step 5 names: it needs the bounds test above before it is done. The broken
`tree_walk` (second child first) fails 38 of 42 cases.

## Measured on the branch

Whole game (this tree, November 2026; builds in `/tmp/fsCore`):

- **G-ram with the adapter** (`tools/refactor/gram.py --native-head`, the 22 sessions, base = `main` at the merge base, head = this tree with every
  field's RDRAM hash taken from `nat_compose(import(image))`): `PASS G-ram: 22 of 22 sessions identical every field (140876 fields compared) in 385s wall`. Per session line the counters of `run.c --native-image` (`mismatches=0
  bad_bytes=0` in all 22). Over all sessions 140876 fields were composed; 17186872 pointer members were imported: 69.9% resolved to a block or object member,
  23.0% were null, 7.1% became tokens.
- `game/run_all.sh`: 21 pass, 0 fail, 2 skip (`ai`: no test.sh; `track`: legacy dumps not present) in 463 s; the regcheck inside it: 1172 registry
  entries, 240 hand entries, 0 errors.
- G-obj (`tools/refactor/gobj.py`, base = `main` at the merge base): 1,366 production units compiled in both trees, all identical; the 12 reported
  differences are C files that exist only in the head (`game/native/loaders/*.c` of Stage 1, `native/nat_heap.c`, `nat_res.c`, `native_layout.c`,
  `native_ser.c`), none compiled by a production build.

The serializer and the allocator on their own (`tools/native/core_tests.sh`, ASan + UBSan, about a minute; ROM-derived data only for `res_test`):

- `ser_test`: random 8 MB images round-trip byte for byte (0 bad bytes, 3,341,801 bytes mapped in 5,626 ranges, the member sizes add up to the
  mapped bytes: one home per byte); a second round trip of the result is identical. Three deliberate faults in a copy of the serializer (a flipped
  bit in every exported `u32`, the last element of every member array not written, a pointer exported 4 bytes off) are each caught (350,763 / 1,758
  / 34 bad bytes).
- `heap_test`: the native heap against the game's own `heap_init`, `heap_alloc`, `heap_alloc_top`, `heap_alloc_at`, `heap_free`, `heap_block_size`
  (`game/memory/heap_*.c` linked as the reference): random sequences of those calls on two chained heaps, every returned address and size equal and
  every block header of the chain equal after the native state is exported over the image; 600 operations x 6 seeds in the core tests, 3,000
  operations x 9 seeds on the final code (and x 23 seeds on an earlier build of the serializer), 0 differences.
- `res_test`: all 183 resources loaded with `nat_res_load` into a 6 MB native heap one at a time (1,510 address-map entries compared with the
  loaders' own map in both directions, block size equal to the file size rounded to 32, the heap one free block again after each release), then 91
  held at once and released in a shuffled order: heap whole again.
- `tree_test`: an object graph of `heap_800992AC_960` nodes made from an image by `nat_obj_at`, walked by the converted `tree_walk`, exported
  unchanged.

## What is open

- 1,365,617 touched bytes (42.3%) are in untyped runs and 1,858,281 typed bytes sit in blocks without a real name: the naming lane
  and the record typing are the work that turns them into structs. A Stage 2 lane that needs one of these blocks asks for the type on
  `main` (the table), regenerates, and converts after; it does not type a block privately.
- Heap objects are made by `nat_obj_at` from typed pointers and by the allocator; a heap block of a type without a record struct is
  not an object. The 6,090 heap blocks with scattered accesses and no layout (above) are the same gap.
- `heap_compact`, `heap_block_relocate`, `heap_handle_alloc`, `heap_system_init` and poison are not mirrored (above). The audit rule for
  ALLOC_ORDER holds for them.
- Union alternatives are not written back; views are not representable as members (99 alternatives, 3,019 views, listed in
  `tools/native/native_model.md`).
- Array counts that are not curated are evidence or room based, not verified (above).
- The heap lock, thread hand-off and audio hardware tables are not part of the native state.
- The serializer does not yet carry the display-list buffer or the renderer's tables: they stay outside the model.

## What not to touch

- `game/runtime/` (converted at final integration).
- `tools/refactor/names/*`, `tools/refactor/data/*` and `main`'s name tables: names are changed only by the naming lane on `main`.
- The slice audit files `address_audit_{a,b,c,d}.*`: edit the slice, rerun `address_audit_merge.py`, commit both.
- `tools/port/data/mutation/*.json` entries of functions you did not convert.
- The generated files `game/native/types.h`, `native_layout.c` and `tools/native/native_*.tsv`, `native_model.md`: edit the inputs,
  rerun `gen_native.py`.
- Anything ROM-derived in git.

## Coexistence: end-state code on the branch, one switch (decided; branch `native/unblock`)

**Decision.** The native branch holds end-state code. A converted function is written once, in its final form (native structs, typed
pointers, real locals), and is verified on its own against `main`'s version of the same function: `tools/native/diffcheck`
(recorded calls, perturbation) and mutation (V3), through the harness thunk that imports the native state from the recorded image
and exports it back. The whole game switches to native state **once, at final integration**, when no function reads the RDRAM
mirror any more. There is no bridge between converted and unconverted functions (no import/export at every `pp_call` boundary) and no
intermediate build that mixes them.

Consequences, all measured on `native/model2` (`game/run_all.sh`, 21 suites, with the fixtures linked in):

- A tree that contains converted functions cannot run a suite that links or plays the production ports on the mirror: the converted
  file reads the native globals, which only the diffcheck thunks fill. 9 of the 23 suites failed for that reason alone (link errors
  on `unk_*` globals, the playable smoke, the live-frame oracle). `game/native_branch.sh` is the one place that knows: `native_mixed`
  is true when a `game/*.c` outside `game/native/` includes `native/types.h`; a suite or stage that cannot run says
  `SKIP native branch: deferred to switch (<what>)` and exits 0. Deferred whole suites: `tests/oracle`, `tests/oracle_loop`,
  `tests/oracle_musyx`, `tests/oracle_ui`, `tests/oracle_vehicle`, `tests/oracle_world` (the ROM-vs-port oracles link the production
  library). Deferred stages inside suites that otherwise run: `boot` (playable smoke), `race` (hand-port oracle, first-frame keys),
  `render` (live-frame oracle build, `mutate_live`). Every other stage keeps running and keeps passing.
  `GC_NATIVE_FORCE_RUN=1` runs the deferred ones anyway.
- The deferral ends at the switch: `native_branch.sh` is deleted with the mirror and the oracle suites are rebuilt against the native
  state then.
- What guards correctness meanwhile: per function diffcheck + mutation against `main`; the serializer and G-ram on the tree without
  converted functions (`tools/refactor/gram.py --native-head`, `tools/native/core_tests.sh`); `run_all.sh` on the stages that do
  not link converted functions. The final integration runs G-ram with the native state end to end.

**The escape rule follows from it.** A function passing an address (a literal N64 address, or a pointer variable) to a callee is
an escape only if the callee cannot take a native pointer. A call from a converted function to a callee in the same or an earlier wave
is fine: that callee is converted in the same branch and its signature changes there (the schedule's DAG has no SCC of more than one
unit, so every callee of a unit is in an earlier wave or is the unit itself). Verification by diffcheck does not need the callee's new
signature: the thunk converts the typed pointer back through the address map (`nat_map_n64`, including frame cells) where the recorded
call has an address. What still blocks a caller: a callee that is itself not convertible (its verdict propagates, fixed point in
`schedule.py`), a host / runtime / ROM-only callee without a native-pointer interface, a call through a computed target whose observed
targets are not all convertible.

## Unblock tables (branch `native/unblock`)

Generated and hand-kept inputs of `tools/native/schedule.py` (`tools/native/unblock.sh` regenerates everything in order):

| file | what | made by |
|---|---|---|
| `callee_interfaces.tsv` | every address-taking callee that is not a schedule unit (27 host / runtime names, 57 ROM-only addresses): disposition, native-pointer interface, why | `callee_interfaces.py` (data in the script) |
| `design_decisions.tsv` | the 16 DMA / cache / overlay units: drop the op, direct call, platform layer, or needs a type | by hand |
| `opaque_classes.tsv`, `opaque_hand.tsv`, `opaque_globals.tsv` | every opaque address expression classified (mechanical rule or hand rewrite with file:line) | `opaque_rules.py` |
| `pointer_types_extra.tsv`, `pointer_untyped.tsv`, `game/native/ptr_placeholders.h` | pointer variables typed from trace and shape; the rest with the reason | `pointer_typing.py` |

### Address-taking callees

Dispositions (`callee_interfaces.tsv`; `native`, `platform`, `scalar` clear the escape of every caller, `dispatch` clears it when every
observed target of the caller is convertible, `keep` and `convert` do not):

- **ROM-only callees (57)** are not unknown ROM code: they are libultra / libc host shims (`game/runtime/shims/shims.c`), boot host
  functions (`boot_adapters.c`) and hand ports registered through `*_adapters.c` that have no `pp_info_*` entry. 19 are `platform`:
  the standard libultra prototypes with typed pointers. `osCreateMesgQueue`, `osSendMesg`, `osRecvMesg` (123 + 120 + 16 callers, the
  largest single block: `0x80007270` alone) already exist with `OSMesgQueue *` in `game/core/os_shim.c`; the queue objects are platform
  state declared as `OSMesgQueue`, outside the sim-state model. The cache ops (`osInvalDCache`, `osInvalICache`, `osWritebackDCache`)
  are inline no-ops in `game/native/nat_platform.h`; `osVirtualToPhysical` and `osPiStartDma` vanish into the loaders; thread, motor,
  controller and Controller Pak calls are implemented in `game/native/nat_platform.c` (prototypes and the OSThread / OSPfs /
  OSContStatus / OSPfsState / OSIoMesg objects in `nat_platform.h`; see "Result of U1-platform" below). 6 are `native`: `sprintf` / `bzero` are libc, `res_request`, `inflate_decompress`,
  `lzss_decompress`, `inflate_ram` are what the native loaders replace. 32 are `convert`: game functions of hand ports and the battle
  overlay that are not schedule units (they run through `*_adapters.c`); callers stay blocked until they are converted or added as units.
- **Host / runtime callees (27)**: `pp_copy` (17 callers), `pp_copy_block` are `memcpy` / struct assignment on typed pointers;
  `pp_list_*`, `pp_pool_init` typed list / pool records; `pp_mem_free`, `pp_heap_resolve_arg*`, `pp_heap_or_default` the native heap
  (`nat_heap_*`); `pp_mmio_note` vanishes (hardware); `guOrthoF` / `guPerspectiveF` keep libultra's `float mf[4][4]`;
  `pp_call_i / _v / _f` are dispatch, not an address-taking callee: the callee is the escape and the targets are judged (observed
  targets of the unit in the 22 sessions; **targets not seen in a session are not known**). `keep`: `pp_interp` (ROM machine code in
  the interpreter: no ROM code exists in the end state, so a caller needing it is not convertible) and `pp_Hidden`.
- Also found while classifying: 1,323 scan rows with an empty callee were not calls: `LD(x)` / `ST(x, v)` are `_Generic` selections the
  scan cannot name, so it reported the state access as an address passed to an unnamed call. They are accesses (checked by the
  `access` rule now) and were 182 of the "escape" first reasons. And a pp_ function defined in the caller's own file is the
  unit's own helper, not a host function.

### Result of U1-platform (platform layer and host callees)

`game/native/nat_platform.{h,c}` and `game/native/nat_host.{h,c}` implement every `platform` / `native` / `scalar` row of
`callee_interfaces.tsv`; `python3 tools/native/callee_interfaces.py --check`: 2 compiler, 40 function, 1 libc, 1 libz, 3 vanishes rows,
0 problems (every function exists in its header and `platform_test.c` refers to it). `tools/native/core_tests.sh` builds `platform_test`
with ASan + UBSan; measured: 695,520 checks, 0 failed:

- threads: hand-off order identical over 2 runs; 4,000 blocking ping-pong hand-offs strictly alternating
- message queues against `game/core/os_shim.c`: 180,000 operations (send, jam, receive, blocking and not, capacities 1..7) agree; 100 retraces agree
- Controller Pak: 6,000 random allocate / write / read / delete operations agree with an independent model; osContInit for 4 slot configurations; rumble 8 calls in order
- osAiSetFrequency: 12,051 frequencies x 3 clocks, 0 differ
- lists and pools against `game/memory/pool_*.c`: 72 list initialisations, 54,000 pool operations in 36 runs agree
- gu / math: 800,000 sinf / cosf results and 653,334 guOrthoF / guPerspectiveF words, 0 differ
- nat_mem_free: 550 frees, block chain equal to pp_heap_free's; copies / generator 202,000 steps; decompressors 200 DEFLATE and 200 LZSS round trips
- `codec_check` (the game's compressed resources) needs the ROM image and is skipped without it

The `keep` rows are restated as "no ROM code in the end state": `pp_interp` and `pp_Hidden` are static helpers of the callers' own files
(not the interpreter), so they convert with those files. Callers reaching them (callgraph.py): pp_enginetorque (3 sites -> interp);
pp_AnimateDot (2), pp_AnimateTraffic (5), pp_blit_hide_callback (1) -> Hidden. Handed to U3 and U4.

### Pointer types

`tools/refactor/data/pointer_types.tsv` names the function as the C function (`pp_<name>` for a generated port) and gives a trace-found
record as `rec14`; the schedule looked up `<name>` and `rec14`, and the struct is `rec14_t`: 171 of the 449 pointer-blocked units were
lookup errors, not missing types (fixed: 449 to 278 with every other rule held). `pointer_typing.py` then types what is left, from the weighted votes of the sessions
(which modelled container the observed values land in), from the access shape of an interior-base pointer (`T+*`: 28 types: a
`Vec3` or a matrix inside a `Car`, a `View`, a `ghost`: typed by the offsets and widths accessed through that very variable, as
`Vec3`, `Mat4` or `ptrshape_N`) and from the table's record type where the model has no struct (placeholder names). Placeholder and shape
structs are in `game/native/ptr_placeholders.h`: **the layout of a shape is the N64 layout of the sub-record; that the native storage
it points into has the same members in the same order is not checked.** Global pointer words typed from the trace still have a `u32`
member in `types.h`: they need a `ptrfield` line in `heap_types.spec` (a model change that needs G-ram again) when their lane converts.
The numbers and the untyped list with reasons are in the commit messages and `pointer_untyped.tsv`.

### Opaque address expressions

The 263 units / 1,794 rows are, in the main, spellings the scan cannot reduce, not unknowable addresses (`opaque_rules.py`):
mechanical rewrites (resolver rules that `schedule.py` applies: the row becomes the pointer check of its base) are `var_index`
(pointer variable + offset + index * stride), `global_ptr` (`LD(root.member)` + ...: a pointer loaded from a global word, whose address
is compiled from `state.h`), `record_ptr` (`LD(root, i, field)`), `field_ptr` (`pp_ld_u32(var + off)`), `cursor` (`*p++`),
`byte_index`, `literal_table`. Everything else is a hand rewrite listed with file:line in `opaque_hand.tsv`: two pointer bases
(`s2 + dst`, heap-link arithmetic), arithmetic or masks in the address (the `va_list` alignment of the host `vsprintf`), register
names of the decompiler (`v0 + 9`).

### Hardware / DMA (16 units)

Decided per unit in `design_decisions.tsv`: 5 `dcache` units drop the cache op (the audit's native replacement is "drop"); 3 `overlay`
units call their overlay function directly (overlays do not exist natively; the callee is a unit); 2 `task-submit` units
(`audio_task_submit`, `hw_task_submit`) stay in the platform layer (the RSP audio task becomes a struct posted to the host mixer; slice B
R19) and leave the schedule; 6 `cart-address` / `region-mask` units have a decided native equivalent (sample id + bank offset, a
`SampleSource` kind) that needs a type the model does not have: they stay blocked on `design`.

### Result of the unblock work (re-run schedule, `tools/native/schedule.md`)

| wave | functions | convertible |
|---:|---:|---:|
| 0 | 505 | 277 |
| 1 | 164 | 69 |
| 2 | 154 | 53 |
| 3 | 90 | 17 |
| 4 | 45 | 9 |
| 5 | 25 | 2 |
| 6 to 8 | 23 | 0 |
| 9 | 3 | 1 |
| total | 1,009 | 428 |

(`native/model2`: 1,011 and 115; 2 units left the schedule for the platform layer.) 581 are blocked: escape 431 units (280 only that:
a callee that is itself blocked, 83 + 21 through `pp_call_i` / `pp_call_v` whose observed targets are not all convertible, 13 through a
`convert` ROM-only callee), pointer 263 (129 only that), opaque 51 (9 only that), design 6, access 5. 428 of 1,009 is **not most of the
functions**. What the 428 rest on, so it is not read as more than it is: the interior-base shape types (143 variables) have an
unchecked match with native storage; 25 global pointer words are typed from the trace but their `types.h` member is still `u32`;
dispatch targets are the ones the 22 sessions saw; the platform prototypes in `nat_platform.h` are declared, not all implemented.

Pointer typing, 493 variables / global words without a type before: 217 typed (29 native struct, 45 placeholder struct name,
143 interior shape), 276 untyped: 139 in functions no session reaches and no typed caller, 54 whose observed values are not in a modelled
block, 39 global pointer words with no trace evidence, 20 interior variables that are only passed on, 16 with mixed evidence, 8 others
(`pointer_untyped.tsv`). Opaque: 1,653 of 1,794 rows mechanical, 141 rows in 51 units are hand rewrites (`opaque_hand.tsv`).
Diffcheck of the 174 converted functions on this tree, freshly recorded cases (`converted.tsv`): 121 PASS, 51 never called, 2 FAIL
(`lang_init`, `lang_update`: after the callee `lang_text_parse` replay the exit words of the language-text buffer differ from the
recording in bytes that no member covers; `native/model2` listed both as PASS: not diagnosed here). `text_draw` passes 106 of 106 (was
44): `nat_map_n64` did not map a pointer to a frame cell back to its stack address, and the string it draws lives in the caller's frame.

## Model 2 and the conversion schedule (branch `native/model2`)

Measured on this branch; generated files: `tools/native/{native_model.md,schedule.tsv,schedule.md,converted.tsv}`.

**Merge.** The 12 `native/c2-*` branches that have commits are merged (`c2-memory-math`, `c2-render`, `c2-track` have none). Conflicts were
generated files (regenerated), `heap_types.spec` (lines unioned), `gen_native.py` (the `root`/`array` spec lines two lanes wrote, one
`count` override), `nat_idx.h` (two helpers kept), mutation JSON (merged per function). Four cross-lane name clashes broke the build and
were fixed in the lanes' files: `time_digits` is 4 rows (hud guessed 6; the trace touches 4 and the next word is another table), the
catch-up byte 0x80150F14 is `unk_80150F14` (not `unlock_tires[..]`), `players[2..3]` hold the slot bytes, `PlayerRec.raw_0` is a union byte.
`tools/native/converted.tsv` lists the 174 converted functions with their diffcheck status (recorded cases of the unconverted ports,
the merged tree): 122 PASS, 1 FAIL (`text_draw`, 62 of 106 cases), 51 NOCASES (no session calls them; 39 are musyx).
**A tree with converted functions cannot run in the playable runner or in G-ram**: the converted functions read the native globals,
which nothing fills from the mirror outside the harness thunks (`heap_block_resize` dereferences a null heap at the first call). Until
the state is native end to end, converted files are verified by diffcheck only.

**Model gaps closed** (`gen_native.py`):
- Every byte any port touched has a typed home: before, 1,365,617 touched bytes (42.3%) sat in untyped runs at `native/core`
  (1,362,029 after the merge); now 0 (3,229,474 of 3,229,474 in scalar members). State-map rows and literal addresses of the static scan
  (`tools/native/data/access_scan.tsv.gz`) that no member covered: 4,311 bytes before, 0 now. 4,329 bytes of static heap-block rows that no
  session touched have no access shape: they are `bytes` members.
- Placeholder blocks (`unk_<addr>`, members `unk_<off>`, widths and signs from the trace) replace `native_raw.tsv`; the raw store is empty.
- Array counts: 2,852 arrays grew to the highest element any session touched (on free bytes only); curated counts (cars 6) stay.
  Not verified against loaders: the new counts are trace evidence.
- Differently sized overlapping scalars are union views: the storage member is one scalar of width 1/2/4/8 (the serializer fills and writes
  back that member), the narrower members sit inside it in reversed byte order (host little-endian, N64 big-endian), so every nested access
  is value-exact; 19,454 union alternatives now (99 before). Views that remain (1,972) are arrays over scalars, clusters wider than 8 bytes
  and members dropped by the one-home-per-byte rule; their bytes have a typed home (`raw_` members), access by the PUNNING rule.
- **Not done**: heap blocks by allocation site. The 6,090 `heap_blk_*` rows are address-keyed placeholder blocks of the one session
  layout; a type per allocation site needs an allocation log (site, size, address, session) that no table has.
- Checks: `core_tests.sh` ser_test 4 random images 0 bad bytes, 8,096 ranges, one home per byte; G-ram `--native-head` on the tree
  without converted functions: see the commit message of the last model2 commit.

**Schedule** (`tools/native/schedule.py`: libclang call edges + 22-session registry calls + scan + address audit + pointer types). See
`tools/native/schedule.md` for the numbers. A unit is convertible only if every literal access has a member, every pointer variable has a
record type with a native struct, no access is opaque, no address escapes to a callee that stays address-taking, and no audit row is of a
class that needs a design decision.

**Needs a decision (not mechanical)** (items 1 to 5 are decided or classified in "Coexistence" and "Unblock tables" above)
1. How converted and unconverted functions coexist before the end: today only the harness thunk syncs state. A bridge at every
   `pp_call` boundary (import/export of the touched members), or convert whole call subtrees in one wave and keep the rest on the mirror.
2. Functions that keep taking addresses: host/runtime callees (`pp_copy`, `pp_list_head_clear`, `pp_call_i`, `pp_read_buf`, `pp_interp`,
   `guOrthoF`/`guPerspectiveF` and 17 others) and ROM-only callees with no C source (22 functions; 0x80007270 alone blocks 75 units).
3. Hardware / DMA paths (audit class DMA_CACHE_SEG, 16 units: `hw_*`, `audio_task_submit`, `audio_init`, `music_start`,
   `car_scene_slots_init`, `venue_placements_spawn`, `car_model_tables_init`): they vanish into the loader and the audio host layer or stay at the
   host boundary; the audio-must-not-touch-sim rule (slice B R19) decides.
4. Pointer record types: 449 units have a pointer variable with no record type; the 28 `T+*` types (interior base varies) have no struct. The
   naming lane types them on `main`; the model cannot invent them.
5. Opaque address expressions (263 units): non-linear indexing and masks; each needs a hand reading of the expression.
6. Heap objects: allocation-site types (above), `heap_compact` / `heap_block_relocate` (move payload bytes), handle tables.
7. Function-pointer targets are known only from the 22 sessions (1,499 edges not seen statically); an unseen target would be a missing edge.
8. `game/runtime` stays untouched until the last wave; display lists stay a byte command buffer.

## Round 1, U2-types-model (branch `native/r1-U2-types-model`)

Measured on this branch (diffcheck on freshly recorded cases of the unconverted ports of the merge base with the native recorder; perturbation 24 against
the unconverted reference; mutation by `diffcheck --mutate`). Numbers are in `tools/native/converted.tsv`, `schedule.md`, `shape_check.tsv`.

- **Language text (part 5).** The two diffcheck failures were not a converter bug: the callee replay of the language resource load changes words of the
  resource buffer that no member covered (the state map had only the words some session read), and the harness export only writes mapped bytes, so those
  words came back as zero. The model now has `lang_text` (spec `LangText`, the 40-byte context lang_text_parse fills) and `lang_data` (12,896 bytes at
  0x8019D500, the language data as a byte run: the biggest language the sessions load ends at 0x801A0758). `lang_text_parse` is native (byte run + pointer
  members; the relocation adds the data's N64 base, which is what the resource file format has). `lang_init`, `lang_update`, `lang_text_parse`: PASS on
  all recorded cases and on 24 perturbed ones (40 / 7 / 50 cases), mutation 1/1, 1/1, 8/8; `converted.tsv`: 127 PASS, 51 NOCASES, 0 FAIL.
  `lang_init` still calls `lang_text_parse` through the registry wrapper (a direct call would not be in the call log the harness compares), so the callee
  replay stays in the harness; it does not hide missing members any more.
- **Members for the access-blocked units (part 4).** Spec rows: `xform_pool` (`Xform`, 48 bytes, 131 records: `xform_peak` reaches 130 in the sessions),
  `xform_count`, `xform_peak`, `default_view` (`ViewRecord`, 24 bytes at 0x8011EA18) and `viewport_ptr` (a typed pointer word at 0x801406B8),
  `song_table` (`SongRow`, 16 rows at 0x8011F070). Converted: `xform_alloc` (59 cases, mutation 4/5; the survivor is the equal-case of a high-water compare), `scene_reset`
  (23 cases, no mutable site), `music_start` (140 cases, mutation 2/4: the sessions never have a playing song with the same number, and the perturbation
  cannot make one because the callee arguments change). Not converted: `circuit_session_rebuild` (about 40 raw tables, one recorded case) and
  `car_models_quads_create` (its callees `car_model_build` / `car_scene_slots_init` are not converted).
- **Typed global pointer words (part 2).** The generator reads `ptrglobal NAME TARGET` (a root of kind ptr) next to `ptrfield`. 21 of the 26 trace-typed
  words got a `ptrfield` / `ptrglobal` line with the pointee the trace found; `route_pts` (no native struct: spec `RoutePtsBlock`, 4,896 bytes) and the word at
  0x801526F0 (it sat in the state map's array `chase_cam[6]`, whose real size is 4: now `chase_cam_target`) too; the three `lang_text` table pointers are
  decided as pointers into the byte run `lang_data`. Of the 39 words with no trace evidence: `tail`, `recs` (`PiRequest`), `heap_8010FC80_6144.next_node`,
  `heap_800CA3B4_89056.next` (a `Block`) are decided from the code; 35 words and 4 of the 8 `no usable type` variables are not (each needs a struct whose
  layout is read off its users: `CamKey`, `ObjRec`, `PathPoint`, `ProgramEntry`, ...). `pointer_decided.tsv` holds the decisions the generator of the pointer table
  cannot derive. `core_tests.sh`: ser_test 4 random images, 0 bad bytes, 8,049 ranges, one home per byte.
- **Interior shapes (part 3).** `tools/native/shape_check.py` checks the 143 shape variables against the native storage struct of their container
  (a base offset inside the container at which every shape member has a native member of the same width, trace-observed bases where the sessions
  saw constant offsets) and writes `shape_check.tsv` (every shape and its verdict) and `game/native/shape_check.c` (a `_Static_assert` per shape member and
  per storage member; compiles). Verdicts: see the counts in the commit; MISSING and NOSTORE rows are shapes that do not (yet) fit their container.
- **More typed global pointer words (part 2b).** The generator takes a pointer to a scalar (`ptrfield TYPE OFF u16`, `ptrglobal NAME u8`: C type `u16 *`, no object made for it) and a `ptrfield` on a struct of the placeholder pass
  (applied there). 13 more words have a decided pointee read off the code (`pointer_decided.tsv`): `code_symbols.chars` (u8), `freelist` (EffectNode), the vertex table at 0x801409E8 (s16), `checkword`'s pointer (u8), `gfx_frame.block` (u8),
  the display list cursors `gfx2p`, `gfxp`, 0x80161430 (spec `GfxCmd`), 0x80161434 (`VtxRec`), `g_polys` (`CollPoly`, 24 bytes), `level.object_tree` (`ObjTreeNode`, 28 bytes), the road header at 0x801526DC (`RoadHeader`),
  `movcoll_bodies` (the 832-byte block, whose first word is a `MovColRecord`). Not decided: the audio words (0x800382D4, 0x800382E8, 0x80042688, 0x80043EB0: the voice / sequence / registry model is the one of `native/r1-B1`,
  which changes the same records, so they are typed after that merge), and 0x801460E8, 0x80150E7C, 0x80153F18, 0x80155230 and the twelve `name.field` words (no reader names a layout).
- **Audio units, state of the six.** `hw_codebook_fetch`, `hw_sample_cache_resolve`, `hw_voice_build_sfd`, `hwInitSamplePlayback`, `audio_init` are not converted on this branch: the voice record array and the cache node buffers are the model of
  `native/r1-B1` (AudioState / VoiceState rows, one record per address) and the platform objects `audio_init` creates (queue, two threads) are U1; the DMA buffers the codebook / sample cache hand to the PI request list
  have no native object to give `nat_map_n64`. `music_start` is converted (above).
- **Measured after part 2b.** `core_tests.sh`: ser_test 4 random images 0 bad bytes (8,030 ranges, one home per byte), tree_test, heap_test, res_test (183 resources), sample_test ok. G-ram with the native serializer (`gram.py --native-head`, the
  reference game code on the regenerated model, because the mixed tree itself cannot run the game: deferred to the switch): 22 of 22 sessions identical on every field (140,876 fields). An attempt with the mixed `game/` as head crashes in
  `nat_heap_block_find` on native/loop too (before this branch's changes), which is the deferred-to-switch case.
- **SampleSource / SampleBank (part 1).** Spec structs `SampleSource` {kind, offset, length} and `SampleBank` {rom_base, size, bytes}; loader support
  `game/native/loaders/nl_samplebank.[ch]` (the word codec from / to the N64 word, bank reads over the loader's samples extent); `tools/native/sample_test.c`
  in `core_tests.sh` (80 million words round-trip, 2,000 reads of the real bank equal the file). The six design-blocked units stay blocked on what
  their own state needs (reasons in `design_decisions.tsv`): the type is no longer what blocks them.


## Round 1, U3-handports (branch `native/r1-U3-handports`)

Task: the 32 ROM-only / hand-port callees that `callee_interfaces.tsv` marked `convert`, and the 16 schedule units blocked only by them.
Measured on the branch, every function by `tools/native/diffcheck` on all recorded calls of the 22 sessions, `--perturb 24`, and
`--mutate --per 12` (V3 bar: 80% of the executed-line mutants killed; archived in `tools/port/data/mutation/`).

| function | file | recorded cases | perturbed (variants, failing) | mutants killed |
|---|---|---|---|---|
| `engine` 0x800E2F00 | physics/pa_input_smooth.c | 82 | 3,100 valid, 0 | 11 of 12 = 92% |
| `autoshift` 0x800E31D4 | physics/pa_pre_sub.c | 59 | 710, 0 | 12 of 12 = 100% |
| `car_orientation_renormalize` 0x800CF290 | physics/pa_flag_reset.c | 0 (no session calls it); 5 targeted | 120, 0 | 5 of 5 = 100% |
| `crash_wreck_timer` 0x800D138C | crash/crash_wreck.c | 10 | 221, 18 out of domain (bound assertion on the slot) | 6 of 7 = 86% (`dc-vary` forced variants for the two float / byte boundaries) |
| `res_slot_release` 0x80096130 | race/res_slot_release.c | 22 | 180, 8 out of domain | 2 of 2 = 100% |
| `trk_edge_near` 0x800AD4C8 | race/trk_edge_near.c | 107 | 20,758 valid, 0 (2 of 18,467 cases are NaN-payload variants the unmutated code also fails) | 11 of 12 = 92% |
| `race_car_tracked` 0x800CF604 | race/race_car_tracked.c | 23 | none: built-in table, no reference | 5 of 6 = 83% |
| `race_car_snapshot` 0x800D4D84 | race/race_car_snapshot.c | 121 | none: built-in table, no reference | 3 of 3 = 100% |
| `race_car_reset` 0x800E543C | race/race_car_reset.c | 12 recorded + 15 targeted (`targeted/u3_cases.py`) | 189, 0 | 11 of 12 = 92% |
| unit `drivetrain` | physics/drivetrain.c | 117 | 291, 0 | 12 of 12 = 100% |
| unit `track_data_release` | track/track_data_release.c | 1 | 24, 0 | no executed operator site (straight-line code) |

Each converted function has a native-pointer signature (typed `Car *`, `game_car[]`, `cars[]`, `slots[]` members, locals, structured
control flow), its registry entry (`pp_info_<name>`, thunk) in its own file, and the disposition `native` in `callee_interfaces.py` /
`.tsv`. Calls to other ROM functions stay `pp_call` with `nat_map_n64(...)` addresses until the switch (the recorded call sequence is
what diffcheck compares), as in every converted unit.

Findings:

- `race_init` (identity-baseline failure, not diagnosed before): the port writes through the `gc_r*` / `gc_w*` accessors of
  `game/core/core.c`, which the `PP_CALLREC` recorder did not see, so the recorded touched set missed the stored words (the failing words
  were `cars[].+0x7DC`, `game_car[].+0xF8` ...). `gc_ptr` now reports to the recorder under `PP_CALLREC` (compiled out otherwise);
  re-recorded, the identity baseline of `race_init` is 10 of 10. Three of the ports above (`race_car_tracked`, `race_car_snapshot`,
  `race_car_reset`) could not be recorded before that fix (zero touched words).
- `race_car_tracked` is called with slot 6 in three recorded calls (one past `game_car[6]`); the original reads the words beyond the
  table and returns 0. The native function returns 0 for a slot outside the table.
- `track_collision.c` held a second, emulated-memory copy of `trk_edge_near`; it is `trk_edge_near_mem` now and its caller
  `trk_poly_test` moves to the native one when it converts.
- Harness additions (`tools/native/README.md`): `dc-vary:` header lines (forced variants for boundaries a pair of words has to hit),
  hand-written targeted cases for functions no session calls (`tools/native/targeted/u3_cases.py`), header lines read from the file that
  holds `pp_info_<name>`, ports of the built-in table of `hand_adapters.c` replay against their converted file. `nat_args.h`: argument
  marshalling of a thunk for operands that are words of the caller's emulated frame.

Not converted, with the reason (the owner's rule: truly impossible in this assignment, exact reason):

- Units that pass a frame-local buffer to a ROM callee that fills it (`road` / `phys_phase_a` out-point at sp+0xA8, `title_pos_calc` with
  `mat3_mul_vec3`, `hud_place_counter_draw` text string, `text_sprintf` / `text_printf` 256-byte buffer, `viewport_setup`): the harness
  documents "a callee that writes into the function's own frame" as not covered, and a native local has no N64 address for the
  recorded call arguments.
- Model gaps, which are types-model work (U2) and not this task's files: `arr_80156D38_t` has no owner byte (+6; `res_release_by_id`),
  `layers_t` / the battle `hud` array have fewer members or elements than the code touches (`rf_car_surface_layers`, `battle_player_reset`
  with players 1..3), `road_graph.branches` and `routes.points` are untyped `u32` (`race_road_next`, `race_branch_remap`, `ai_drive`),
  the Controller Pak note objects have no heap type (`pak_dirty_mark`, `pak_note_flush*`, `pak_ghost_*`, `pak_note_check_repair`).

## Result of U4-dispatch (branch `native/r1-U4-dispatch`, computed calls)

- **The dispatch reasons were scan artefacts.** All 1,651 `ref` rows named `pp_call_i/_v/_f` in `access_scan.tsv.gz` repeat an `arg` row of the same line and
  address whose hint is the real callee (`rom:0xADDR`), which the escape check already judges with that callee's own verdict. The 83 + 21
  "passed to pp_call_*" reasons came from those duplicates; `schedule.py` now skips them. `callgraph.py` read the address of a `rom_<name>`
  wrapper (and of a file-local macro around one) as unknown, and took a literal inside a computed address (`pp_ld_u32(0x80117518u + i * 4u)`)
  for the target; both are fixed (1,199 wrapper macros of `runtime/rom_calls.h`, only an argument that is the literal itself counts).
- **`tools/native/dispatch_sites.tsv`** (`dispatch_sites.py`, input `dispatch_units.txt`, `dispatch_targets.tsv`): 904 registry call sites in the 96 files, 894 literal
  (target = the address) and 10 computed. The computed ones have their full static target set from the writers of the table words:
  `g_cb_frame` {snd_audio_frame}; `hw.alloc_fn` (word 6 of the `snd_set_hooks` table 0x8011EAAC, const data) {resource_alloc_init};
  the shape table 0x80117518 (6 tests, indexed by `ObjectModel.kind`); `ObjectModel.callback` (122 records, 9 targets); `st_pak.error_callback`
  {pak_error_box}; pak note object `+8` {ghost_entries_drop}. Cross-check against `callgraph_dynamic.tsv`: 0 observed targets missing (7 observed
  edges are calls made inside the bodies of ROM-only callees, which the recorder books against the registry caller).
- **`game/native/nat_dispatch.h`**: a function-pointer type per signature, X-macro target tables, u8 ids with a rom address table for the words that are serialized
  (`nat_dispatch_rom` / `nat_dispatch_id`); `tools/native/dispatch_model_rows.tsv` are the model rows for the integrator (nothing in the generator or serializer changed:
  `ser_test` and the 22-session round trip were not rerun for that reason).
- **`schedule.py`** takes the target set of a computed site from `dispatch_sites.tsv` and lists, in `schedule.md`, each computed site with its targets and the blocked ones by name.
  Reasons of the form `passed to pp_call_*`: 0 (was 104). Convertible units 428 -> 458 plus 12 converted here.
- **Typing** (`pointer_types_hand.tsv`, merged by `pointer_typing.py` into `pointer_types_extra.tsv`): 29 rows, 18 variables of the 96 files and 11 global pointer words, from code flow
  (`MessageNode`, `Heap`, `Block`, `HandleTable`, `List`, `LookupEntry`, ...). The three pointer fields (`heap_800CA3B4_89056.next`, `game_car.pl_input`, `players.handle`) need
  a `ptrfield` line, which is a model change and was not made.
- **Converted and checked** (`converted.tsv`, lane `r1-U4`): 12 units. PASS with perturbation: controller_input_state_clear (120 cases, mutation 1/1), view_scene_nodes_create (38 of 39 cases,
  mutation 8/8, one perturbed case skipped: hash b682c0226033f15c, an entry word whose low halfword the model does not map), heap_alloc_top (68 cases), hwIRQEnterCritical, hwIRQLeaveCritical,
  hw_lock_init, sync_acquire_menu (no mutable executed line). NOCASES (no session calls them, nothing to replay): mainui_ncols_update, audio_options_boxes_create_once, dma_thread_main,
  input_and_ctrl_configs_reset, hw_ai_init (its computed `alloc_fn` call is now the direct call of resource_alloc_init).

## Round 1, U5-pointers-audio-core (branch `native/r1-U5-pointers-audio-core`)

Assignment: pointer typing and conversion for audio (musyx, snd, s3d, hw), inflate, memory, math, input, boot, libc, runtime (117 files).
This branch contains `native/r1-B1` (merged, so that `VoiceState`, `SequenceNode`, `SequenceContext` and the MIDI tables exist).

**Converted and verified: 47 of the 117 units**, on typed pointers and native records (`converted.tsv`, lane `r1-U5`). After the last model change
all 47 pass diffcheck over the recorded, perturbed and synthetic cases: 20,067 cases, 398 further cases left out by hash with the reason
(`tools/native/targeted/u5_skips.tsv`: a perturbed word that leaves the function's domain, or bytes of a freed payload that no state member covers).

| group | units | cases that exist | mutation (kill rate, `--per 12`) |
|---|---|---|---|
| math (`mat3_copy`, `mat3_mul_vec3`, `vec3_mul_mat3`, `vec3_mul_mat3_signed`, `mtx_rot_to_fixed`) | 5 | 81 .. 86 recorded each, 24 perturbations | 100% |
| libc (`memmove`, `strstr`) | 2 | 1 and 48 recorded + perturbed | strstr 86%; memmove is one libc call (no mutable site) |
| heap (`heap_block_find`, `heap_alloc_at`, `heap_free`, `heap_block_alloc`, `heap_init`) | 5 | recorded + synthetic seeds; the last two have no recorded call | 83% .. 100% |
| synth_mcmd_* (23 commands) | 23 | no session calls any: synthetic seeds only | 83% .. 100%; 5 units are straight stores or one callee call (no mutable site) |
| sequence note lists (`seq_note_alloc`, `seq_note_free`, `seq_keyoff_note_free`, `seq_note_to_keyoff`, `seq_notes_release`) | 5 | recorded + synthetic | 100%; `seq_notes_release` has loops only |
| input blocks and vectors (`synth_input_eval`, `synth_input_select`, `snd_layer_state_init`, `salNormalizeVector`, `salApplyMatrix`, `data_layer_compare`, `inpFXCopyCtrl`) | 7 | recorded and/or synthetic | 90% .. 100% |

Whole-game gates on the model change (a tree without converted functions, as the coexistence rule says; the base is the merge base with `main`):
`tools/native/core_tests.sh` passes (ser_test 4 random images, `bad_bytes=0`, one home per byte; tree_test; heap_test 6 seeds x 600 operations; res_test 183
resources); `gram.py --native-head` on the 22 sessions, final model (head = the merge-base game tree with this branch's `game/native`): 22 of 22 sessions identical on every
field, 140,876 fields compared (serializer path equal to the direct path), 693 s wall.

**How the units are verified.**

- A converted function takes real pointers (`f32 *`, `VoiceState *`, `MacroCommand *`, `ControlInput *`, `Heap *`, `Block *`). Where the pointee is storage the model
  holds as separate members, raw runs or frame cells, the thunk copies it into a local contiguous array or struct and back
  (`game/native/nat_view.h`: `nat_f32_in/out`, `nat_bytes_in/out`, ...; harness glue that disappears at the switch, the functions keep their typed signature).
  Bytes that no state member covers are lost on export; that is why the control inputs of `VoiceState` got members for sources 1..3 (81 members), and why
  three recorded `heap_free` cases are left out (the poison fill of a freed payload writes such bytes).
- 72 of the 115 units the harness can run (`guLookAtF` and `vsprintf` are host shims) have no recorded call in the 22 sessions (every `synth_mcmd_*`, the deflate code, ...). `tools/native/targeted/synth.py` + `u5_cases.py` write
  synthetic seed calls (arguments, entry words, the callee calls the function will make, each computed from the function's structure, nothing taken from the ROM);
  `diffcheck --perturb` runs the unconverted port (the reference) on them, so the expected exit words are the reference's. `DC_PERTURB_SELF=1`
  (`harness/dc_main.c`) also runs the seed itself on the reference. Steps: `u5_cases.py DIR`, `diffcheck --cases DIR --perturb K F`, append `DIR/perturbed/<ADDR>.dcc`
  to the perturbed cases of the function.
- `DC_ALLFAIL=1` makes `dc.py` print every failing hash (`SKIPLIST=`), which is what `--skip` needs.
- The diffcheck object cache keys on the source file, not on `types.h`: after a model change the build directory has to be emptied, or a stale object runs
  against the new layout (seen once: 33 false failures of `synth_input_eval`).

**Model changes** (`heap_types.spec`, regenerated; `ser_test` and the serializer round trip re-run): record `MacroCommand` (two words; the opcode views are the bit lanes written
out in each `synth_mcmd_*`), `VoiceState` members `saved0C`, `trap1C`, `trap20`, `originalVolume34`, `panDelta3C`, `sample5C`, `time90`, the control-input
sources 1..3 and the two-slot sweep arrays `sweepNumber48`, `sweepAddition7C`, `sweepCountB0` (replacing `pitch_step_reload_48_` + `status49`, `pitch_step_delta`, `pitch_step_count`, which no converted code used), the table `synth_pitch_ratio` (13 u16 at 0x8002D460, game data read at run time). `game/native/nat_audio_types.h`: the views `ControlInput` and `SndLayerState`.
`tools/native/u5_tables.py` moves the pointer variables of converted units from `pointer_untyped.tsv` to `pointer_types_extra.tsv`.

**Not done: 70 of the 117 units**, with the reason for each group.

- inflate, 17 units (`_tr_flush_block`, `_tr_init`, `_tr_stored_block`, `_tr_tally`, `bi_windup`, `build_tree`, `compress_block`, `deflate_slow`, `fill_window`, `flush_pending`, `gen_bitlen`,
  `gen_codes`, `init_block`, `longest_match`, `pqdownheap`, `scan_tree`, `send_tree`): the state is a 5,800-byte `internal_state` whose members point to heap buffers (window, prev, head,
  pending_buf, l_buf, d_buf), a `z_stream`, and static code tables that are ROM data; none of these is in the model, and the model cannot hold an array of `ct_data` records inside a record
  (spec members are scalars or scalar arrays). Not started.
- musyx command and sequence engine, 16 units: `synth_mcmd_stop` (direct C call of `pp_synth_mcmd_end`, a unit of another task: the harness cannot intercept it and the unconverted callee reads the mirror),
  `synth_mcmd_portamento` and `synth_mcmd_setup_lfo` (the callee takes the address of a frame local),
  `synth_volume_curve` (the curve payload is raw bytes behind an address that `dataGetCurve` returns), `seq_modwheel_stream_handle`, `seq_pitchbend_stream_handle`, `seq_tempo_track_handle`,
  `seq_pattern_list_handle`, `seq_track_events_handle`, `seq_program_change`, `seq_program_map_build`, `seqStartPlay`, `seqCrossFade` (byte streams, program tables and the 40-byte track array of
  `SequenceContext` are not modelled), `synthStartSound`, `synth_voices_update`, `voiceAllocate`.
- hw, 6 units: `hw_ai_set_frequency` (the word 0x8003828C is in no state block), `hw_frame_begin`, `hw_sample_cache_take_line`, `hw_subframe_build`, `hw_task_submit_frame` (pointer words 0x800382D4,
  0x80038354 into the audio buffers need `ptrfield` rows and typed buffers), `hw_stream_loop_pad` (design decision "drop the cache write-back" against a recorded callee call).
- s3d, 5 units (`s3d_emitter_calc`, `s3d_emitter_shutdown`, `s3d_fx_params_set`, `s3d_running_emitter_add`, `s3d_starting_emitter_add`): emitter object records and the `next` / `object` words of the
  group and node arrays are u32 in the model (`ptrfield` rows and `EmitObject` / `Emitter` records missing).
- audio, 13 units (`car_paint_palette_build`, `car_sfx_play_at`, `car_sound_update`, `profile_track_option_set`, `snd_cmd_music_fade_post`, `snd_handle_lookup`, `snd_play`, `snd_start_cmd`,
  `snd_voice_rank_apply`, `sound_emitter_schedule`, `sound_emitters_spatialize`, `text_font_tables_refresh`, `venue_placements_spawn`): the sound node table (68-byte nodes reached through `snd_sources.table`, a
  `u32` word), the `Sound` / `Cmd` records and the car / venue tables are heap records with members the traces never touched; each needs `ptrfield` rows and array roots.
- boot 2 (`callback_init`, `struct_callback_init`), input 2 (`controls_map_apply`, `prompt_box_update`), math 1 (`track_coin_mark_collected`): callees that are not convertible (`UpdateBlit`,
  `profile_ctrl_config_set`, `profile_coins_commit`) and untyped records (`ghost+*`, object resources).
- memory, 6 units (`list_remove`, `lookup_with_output`, `pool_linked_list_init`, `res_chunks_init`, `res_chunks_rebase`, `res_slot_fixup`): generic over the record they link or fill (an intrusive
  `next` / `prev` pair at offsets 0 and 4 of unrelated records; chunk tables whose entries are N64 addresses of loaded data); the end state needs per-record typed versions or the loaders.
- runtime, 2 units (`guLookAtF`, `vsprintf`): host shims with no registry entry; diffcheck reports `NOSRC` for them.

`pointer_untyped.tsv` still has 68 rows of the units above; `schedule.py` still shows 'pointer', 'escape' and 'opaque' reasons for them (schedule.md).

## Round 1 integration (branch `native/loop`)

The 15 round 1 branches are merged in the order B1 .. B9, U1 .. U6 (one merge commit each, one build and one `core_tests.sh` after each).
Generated files (`types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md`) were never merged by hand: they are regenerated by
`gen_native.py` from the merged `heap_types.spec` and the merged generator (`extend`, `KIND[N:ES]`, `fixed`, `field`, `ptrfield ... u16`, `ptrglobal ... u8`
all coexist). The mutation archives are merged entry by entry (an entry changed by one side is taken from that side; no entry was changed by two).

**What the merge changed in the model (decisions, each one a line or two of spec):**

- The 100 + 8 skid records of B5 split `unk_801551EC`; the scene node count that B4 and U2 read from it is the global `scene_node_count`.
- One record for each set of bytes that two lanes typed differently: `ResSlot` (B5, B7, B9: `mode` at +4, `f0` at +0), `CarPartSlot` (B3, B4, B7: the per-car 64-byte
  record, with `unk_18`), `PromptBox` (B4; B7's slot-1 extension dropped), `RankIds` (B3; B7's name indexes), `ImpactPoint` (B5; B8's copy dropped), `GfxCmd`
  (U2; U6's `Gfx` and B5's typedef dropped), `Xform` (U2; the `player_xform` slots point at its pool, B6 and U4 use them), the clip rectangle globals (U6 names).
- The per-pad controller tables are whole (`game/input/pad_homes.h`): `p1_cur_words`, `pad_sticks`, `pad_axes`, `pad_cur`. Pads 2 and 3 of `pad_cur`
  share their words with slot -1 of the car model slot table (`car_model_slot_init(-1)` writes the slot's `active / marker / value / data` over them): the slot table keeps
  the bytes and `pad_buttons_cur` reads them from there.
- `CarSpec.tire_positions` is four elements 12 bytes apart (B5 had twelve consecutive floats, which overlapped `unk_90`, `enginvmi` and `unk_A4`: 72 bytes with two
  homes, found by `ser_test`'s "one home per byte" line). `CarSpec.unk_AC / unk_B0` and `CarTuning.unk_14` are members now (U3's `autoshift`).
- `VoiceState`: U5's seven members were mapped onto the names B1, B2 and B3 had already given (`sample5C` = `pitch5C`, `time90` = `stored90`; `command00` / `current04`
  are N64 address words of the macro streams, as U5's 23 `synth_mcmd_*` functions hold them; `sweepNumber48` is two bytes).
- U2's trace-decided pointees (`ptrfield` / `ptrglobal` rows of "part 2") are dropped where a lane's converted code holds the word as an N64 address: `hw.voice_slots`,
  `hw.voice_block`, `data_lookup.macro_result / curve_result`, `snd_buffers.listener / voice_manager`, `text.bank / glyphs`, `seq_t +8`, `vid_list_t +520`, `road_graph_t +4`
  (B5's `RoadBranchTable` stays; B3's `gate_node_cross_find` maps the word through `nat_map_n64`).
- `ptr_placeholders.h` and `shape_check.c` are generated: `unblock.sh` and `shape_check.py` were re-run after the merge; the hand row of `pointer_types_hand.tsv` that made
  `PakNoteHandle` a placeholder now names the spec struct.

**Code that had to follow** (in the batches' own files): the code of one lane that read a member another lane's record had absorbed (`arr_80037FA8[7]` is
`snd_hook_1`, `arr_8012E6C8[4..5]` is `ui_palette_img`, `arr_801145D4[5]` is `unk_80114624`, `arr_80151690` is `rank_ids`, `coins.unk_0` was the name table); B6's road views
are `RoadPointV` / `RoadBranchV` against the spec's `RoadPoint` / `RoadBranch`; B9's byte-buffer header is `nat_nb.h` next to B7's `nat_buf.h` (two headers of the same name).
Pointer-to-integer casts that compile silently after a member became a typed pointer (`(s32)car->torquecurve`) are the dangerous kind: a `-Wpointer-to-int-cast`,
`-Wint-to-pointer-cast`, `-Wint-conversion`, `-Wincompatible-pointer-types` pass over the 587 files that include `native/types.h` is now clean (one stale cast was found that way).

**Gates on the merged tree (measured):**

- `tools/native/core_tests.sh`: `ser_test` (4 random images, 0 bad bytes, one home per byte), `tree_test`, `heap_test`, `res_test` (183 resources), `platform_test`
  (695,520 checks), `sample_test`. The references of `heap_test` and `platform_test` are the merge base's files for every game file that became native on this branch
  (`core_tests.sh` extracts them with `git show`; the `#include "X.c"` references of `platform_ref.c` too).
- diffcheck over the recorded calls of the 22 sessions (recorded on a reference tree: the merge base with main plus the `PP_CALLREC` files of this branch) for all 678
  functions in the files that differ from `native/core` (`converted.tsv`, regenerated by `converted_status.py`, which now knows the `native/r1-*` lanes): 496 PASS, 181
  NOCASES (no session calls them: verified by the lanes' targeted cases, whose recordings are ROM-derived and were not kept), 1 NOSRC (`vec3_length`, a host function with
  no registry entry: compared with the unconverted port by `targeted/b9_shim_diff.sh`). The first full run failed in 26 functions (stale members after the
  merge, see above; compile and link failures; two thunk bugs: `trk_grid_descend` took the grid root from a word the call does not read, `engine` cast a typed pointer). Three recorded `heap_free`
  cases are left out by hash (`55290f860d5eb2bd`, `060197ae6854b003`, `65530796f1bce1a5`): `heap_poison` writes freed-payload bytes that no member covers (U5's reason).
  Per-function extras the lanes used: `tanf` with `tools/native/targeted/b9_modff_replay.c`; `profile_car_get`, `profile_car_part_get`, `profile_colour_get`,
  `profile_view_get` with `game/native/loaders/nl_save.c`; every run links `game/native/nat_heap.c` and the production library of the same tree.
- Perturbed cases (`--perturb 8`, reference: the merge base's functions) for the 34 recorded functions whose code the integration changed: 24 pass every case (for example
  `engine` 218, `autoshift` 295, `set_text_rgba` 279, `car_light_tex_select` 399, `res_slot_find` 414); 10 fail only on cases outside the function's domain: a table index outside
  the native table (bound guard: `voiceFree` 16 of 699, `voiceKillSound` 1, `carsetup` 2, `car_model_slot_init` 3, `res_slot_release` 1, `res_slot_type_init` 10, `res_slot_loaded_get` 6,
  `ui_dl_end` 161 of 429, `view_record_pos_to_player_node` 16 of 80) and bytes of a word the callee overwrote that no member holds (`view_frame_quads_free`, 10 of 47, bytes of
  `input_buffer`). `trk_grid_descend` was not perturbed (each variant gathers 8,192 grid nodes through the thunk and runs into the 20 s case limit; B6 measured the same).
- Mutation evidence follows the source: 58 archived entries (`via native-diffcheck`) had a `src_sha` that no longer matched after the merges and the integration edits. 53 were
  re-measured (`diffcheck --mutate --archive`, recorded cases plus 8 perturbed variants per case; the 15 below 80% again with 24 variants and 12 mutants) and archived as measured;
  5 functions have no recorded call (`prompt_box_mark_done`, `prompt_box_mode_clear`, `options_defaults_init`, `voiceKill`, `car_pedal_input`) and cannot be re-measured here: their
  entries stay stale. Kill rates now: 100% for 24 functions, 80 to 99% for 11 (`autoshift` 10/12, `car_light_tex_select` 9/10, `path_nearest_point` 8/10, `carsetup` 7/8,
  `engine` 7/8, `name_table_find_or_add`, `results_order_build`, `skid_marks_fade`, `voiceIsLastStarted`, `voiceResetLastStarted`, `voiceSetLastStarted`), no killable mutant for 7. Below 80% (11) (the lanes had higher rates with hand-made boundary cases and 24 to 100 perturbed variants per case; those recordings are
  ROM-derived and were not kept, so the V3 evidence of these has to be rebuilt with targeted cases): `attract_slots_setup` 3/4, `car_slot_nodes_init` 1/4, `car_visuals_hide` 2/4,
  `options_menu_input` 4/9, `path_nearest_point_set` 6/11, `path_pos_advance` 7/10, `race_slot_configs_assign` 8/12, `seqHandle` 0/1, `synth_mcmd_vibrato` 3/4, `lang_res_swap` 2/3,
  `synth_mcmd_random_note` 0/8 (4 equivalent).
- G-ram, `--native-head` (serializer round trip on all 22 sessions; the head tree is the merge base's `game/` with this branch's `game/native/`, because the mixed
  `game/` cannot run the game): 22 of 22 sessions identical in every field, 140,876 fields.
- `game/run_all.sh` (`GC_BUILD_DIR=/tmp/fsLoop1`): 14 pass, 0 fail, 9 skip. The skips are the six oracle suites, `race` (only its non-linking stages ran), `ai` (no suite) and
  `track` (legacy dumps absent). `crash`, `physics` and `race` linked converted functions (U3's `crash_wreck_timer`, `engine`, `autoshift`, `race_car_tracked`, ...) and failed
  at link time; the stages that link them now say `SKIP native branch: deferred to switch (...)`, the stages that do not (`scan_literals`, `rftest`) run.
- `make -C game/runtime regcheck`: 0 errors. The programs that link the production library (`regcheck`, `prodcheck`, `stubscan`, `shimcheck`) link `native_layout.c`,
  `native_ser.c`, `nat_heap.c` and `loaders/nl_save.c` when the tree has them; `physics/helpers.c`'s host-struct `mat3_mul_vec3` is `host_mat3_mul_vec3` (U5's native
  function has the name and a different argument order); `regcheck.py` ignores a wrapper name after the file's own `#undef` of it (a converted function takes its macro's name).
- `schedule.py` re-run through `unblock.sh`: 1,201 registry units, 586 native, 49 memory-free, 2 platform layer, 564 to convert, of which 204 convertible now and 360 blocked
  (escape 250, pointer 152, opaque 53, design 5, access 2; a unit counts once per reason); the waves are in `schedule.md`.

**Left as the lanes reported it** (nothing of it was impossible for the integrator to leave: it is work of later rounds): the unconverted units of B5 (5), B6 (14), B4's
below-bar evidence (12 functions with a V3 kill rate under 80%), U3 (23 callees and 14 units), U4 (84 units), U5 (70 units), U6 (109 units); `dispatch_model_rows.tsv`
(U4) is not added to the spec.

## Round 2, B3 (branch `native/r2-B3`, render: scene nodes, polygon records, video options)

28 functions in `game/render`. 24 of them were native in round 1 (lane B4, `converted.tsv` kind `no emulated state`); they now include `native/types.h`
(the schedule's marker) and were re-verified. `gfx_fill_screen`, `heap_free_locked_tail`, `view_screen_point_unproject` and `video_options_draw` were converted
here (display list through `gfxp` / `GfxCmd`, the native `heap_free`, `View` / `arr_8017A510_t`, `OptionsRow` / `selector_mat` / `button_names` added to `heap_types.spec`;
the model is regenerated). Shared files touched: `tools/native/heap_types.spec` and the generated `native_layout.*`, `types.h`, `native_model.md` (additive).

Measured (recorded on a reference tree of `main` plus the `PP_CALLREC` files, 22 sessions; `diffcheck` with the generated state module, `--perturb 24` for the 25 functions
the sessions call, `--mutate --per 12 --archive`): all 28 pass every case that is inside the function's domain (recorded, perturbed, targeted seeds from `tools/native/targeted/r2_B3/`).
1,658 perturbed cases (1,657 distinct hashes) are left out, in four classes, all outside the domain: a scene-node or polygon index outside the pool (`native array index out of range`, 1,643
cases in 13 functions: the original wrote the neighbouring global), a polygon count with bit 31 set that the original's 32-bit address arithmetic wraps back to a valid record
(`poly_record_free`, 5), words of a node-root word that the model does not hold (`scene_node_release_one`, 2: the low half of `scene.root`'s word), and display-list or vertex blocks
at addresses no member covers (`dl_vtx_records_mark`, 7, where the reference writes unmapped bytes; one more is a pointer outside the stack).
The three functions no session calls (`gfx_fill_screen`, `heap_free_locked_tail`, `scene_find_by_name`) are checked on reference-run seeds (288, 21, 40) and mutated on them.
Targeted seeds were added for 11 functions whose boundary tests the sessions never reach (`scene_node_find_prev` 100%, `scene_node_visible` 100%, `scene_node_link` 100%,
`mat3_rows_rotate_y` 100%, `tex_dl_scroll` 83%, `prim_alloc` 83%, `scene_node_free` 80%, ...).

Mutation (12 mutants per function, tool result): at or above 80% for 20 functions (100% for 14); no killable mutant for `scene_node_hide`, `scene_node_show`, `scene_node_release_one`,
`heap_free_locked_tail` (0 executed sites). Below 80%: `view_screen_point_unproject` 3/9: the six survivors are the arithmetic of the two point components, which only reach the callee
`vec3_mul_mat3` through words of the function's own frame, and the harness does not compare frame words (nor do the recorded calls list them as read by the callee);
`video_options_draw` 9/12 and `scene_node_create` 3/4 (1 counted equivalent): the survivors are `<` to `<=` on a clamp or a high-water mark where the equal case assigns the same value
(lines 66, 69, 83 of `video_options_draw`, 35 of `scene_node_create`: equivalent by inspection, not by object code, which is all the tool counts); `scene_chain_visible` 1/2: the survivor
(`child >= 0`) differs only through the function's own recursion, which the original made through the registry and the native code makes directly, so no recorded or seeded call can
reach it.
## Round 2, batch B4 (branch `native/r2-B4`)

19 of the 21 functions of the entry B4 are converted (the order of the entry): `ai_moving_body_slow_factor`, `tire_force_calc`, `update_rear_camera`,
`view_fog_update`, `attract_state_run`, `car_reckon_snapshot`, `game_reckon_all`, `init_road`, `movcoll_disable_tag`, `phys_contact_apply`, `positions`,
`road_graph_link_build`, `hud_place_counter_draw`, `player_coin_count`, `initialize`, `movcoll_rotate`, `race_teardown`, `PhysicsObjectList_Update`,
`venue_ids_init_and_spawn`. Not converted: `controller_missing_ticker` and `race_car_object_hit_test` (reasons below).

**Evidence** (diffcheck over the recorded calls of the 22 sessions, targeted seeds the reference port recorded, and perturbed cases of the reference;
mutation 8 to 12 mutants per function, `tools/port/data/mutation/*.json`, `"via": "native-diffcheck"`). Cases = recorded + targeted + perturbed that pass:

| function | cases | mutants killed | note |
|---|---:|---|---|
| `ai_moving_body_slow_factor` | 663 | 9/12 = 75% | below the bar by the tool's count: the three survivors (`<` to `<=` at 125, 225 and `val < *out`) store the same value |
| `tire_force_calc` | 221 | 10/12 = 83% | 100 targeted seeds (limits of `suscomp`, `otsuscomp`, `tirev[1]`, the normal clamps) |
| `update_rear_camera` | 674 | 7/8 = 88% | never called through the registry (the camera files use a private copy): 62 targeted seeds |
| `view_fog_update` | 743 | 11/12 = 92% | all 157 recorded calls have the selector at 0: 84 targeted seeds; the region lists are null in the retail data |
| `attract_state_run` | 1621 | 6/6 | 129 targeted + recorded |
| `car_reckon_snapshot` | 1777 | 5/5 | |
| `game_reckon_all` | 209 | 12/12 | 19 targeted seeds (loop bound, in_game, exclusion) |
| `init_road` | 322 | 10/12 = 83% | |
| `movcoll_disable_tag` | 45 | 5/6 = 83% | |
| `phys_contact_apply` | 356 | 12/12 | |
| `positions` | 376 | 8/8 | |
| `road_graph_link_build` | 113 | 5/5 | |
| `hud_place_counter_draw` | 75 | 11/12 = 92% | |
| `player_coin_count` | 323 | 10/10 | 62 targeted seeds (the sessions only call mode 0) |
| `initialize` | 82 | 1/1 | one executed mutable site |
| `movcoll_rotate` | 18 | 7/8 = 88% | one recorded call in the sessions |
| `race_teardown` | 197 | 3/3 | never called: 48 targeted seeds |
| `PhysicsObjectList_Update` | 69 | 3/3 | |
| `venue_ids_init_and_spawn` | 20 | 7/8 = 88% | |

Perturbed cases outside a function's domain (an index past a native table, NaN payloads, a count word whose upper half the game never reads) are left out
by hash with the reason: `tools/native/targeted/r2_b4_skips.tsv` (function, hash, reason). Targeted seeds: `tools/native/targeted/r2_b4_*.py`
(`r2_b4_seed.py` runs `seed_cases.py` and adds the words a seed declares that only a callee reads).

**What the lane changed in shared places** (all additive): `game/native/nat_stage.h` (`NAT_CALL`, `NAT_FRAME_ADDR`, `nat_local_f32`, `nat_local_f32v`,
`nat_stage_f32v`, `nat_stage_bytes`, `NAT_STAGE_F32V`, `nat_stage_hook`); `game/native/nat_track_b6.h` (`RoadBranchV.section`, gathered);
`tools/native/harness/dc_main.c` (see below); `tools/native/heap_types.spec` (CarTuning.unk_18/unk_1C, Car.tire_uv_0..35, TireScaleRow, GearScaleRow,
ViewClipTab, ViewFogTab, FogRegionList, FogRegionTab, `global attract_blit ptr` typed Blit, Car.lastBODYRWR/initpos/inituv/roadboost_1..3,
CarSpec.tire_pos_x/tire_pos_y, CollVert, PlaceLayout, the globals cone_mines / car_mines, `count arr_8011AF90 248`, `count texframes 386`) with `types.h`,
`native_layout.*`, `native_model.md` and `shape_check.*` regenerated. `texframes` now covers the whole venue-id table (it absorbed the roots
`unk_801428FA`, `unk_8014296A`, `unk_8014296C`, `unk_8014296E`, `car_models` ...): `game/render/car_model_texture_get.c` and `game/save/car_slot_nodes_init.c`
(not B4 functions) follow with `texframes[157 / 213 / 214 / 215].tex_id_0`; their diffcheck passes again (17 and 18 recorded cases) and their mutation
entries were re-measured (2/2 and 1/4: the second was below the bar before).

**Callee operands that are locals.** A converted function that hands a local to a converted callee issues the registry call for the harness (`NAT_CALL`) and takes
the results from the original's frame words. The harness could not check the values the function computes into such a local (a native function has no
frame, and the check of the words the callee read skips the function's own frame). `NAT_STAGE_F32V` / `nat_stage_bytes` write the local into the frame words
before the replayed call and tell the harness (`nat_stage_hook`, a weak pointer in `nat_stage.h`; `dc_main.c` marks the words), which then compares them
with the recorded words the callee read: mutants of the arithmetic that feeds a callee are killed (`game_reckon_all` 5/8 to 12/12, `phys_contact_apply` 5/8 to 12/12).
Words a callee leaves as they were are not in its recorded effect: the staged value (the original's frame content at that point) is what the function then reads
back (`movcoll_rotate`).

**Findings.** `road_node_section_find` (physics, round 1, never called in the sessions) indexes the checkpoint's `second_point` without the path: the original
reads `second_point[node]`; `road_graph_link_build`'s file-local copy does (members up to 9: `Checkpoint.second_point/raw_2E`, `index`, `checkpoint_cells_tail`),
the converted standalone function does not. `perturb` of a function whose first arguments are floats (`tire_force_calc`) makes no variants below
`--perturb 6 * (number of numeric arguments)`: its variants come from the seeds.

**Not converted.**
- `controller_missing_ticker`: builds its line with two `sprintf` calls whose format strings (0x80120308, 0x8012030C) and the language string pointers are ROM
  data with no native object, and hands the address of two local buffers to `text_width`, which is not converted (schedule: `opaque`, wave 1) and has no
  native-pointer interface; all 269 recorded calls take the early return (every pad connected), so its drawing branch has no recorded evidence either.
- `race_car_object_hit_test`: the level objects it walks (flags +4, type +16, player +92, positions +68 / +84) have no native record type: the model
  attributes their memory (0x8014D750 ...) to `cars[6..8]`, the placement keys block to `heap_80097798_17056`, and the pool nodes to two scalar roots; it also
  makes two computed calls (6 shape tests, 9 hit handlers) whose targets are not native units yet. It needs a spec for the object records first.
## Round 2, batch B5 (branch `native/r2-B5`)

17 of the 19 functions of the entry are native; `anim_path_reset` and `audio_options_setup` are not (reasons below). Order of the entry:
`stat_race_end`, `stat_race_update`, `coll_quad_find`, `gate_road_cross_find`, `road_tables_init`, `trk_poly_test`, `trk_seg_local`,
`update_game_data`, `update_resurrecting_car`, `anim_path_reset` (not converted), `car_anim_slot_update`, `car_shadow_quad_update`,
`fPathInterp`, `sync_maxpath_to_checkpoint`, `car_explosion_particles_update`, `explosion_ring_update`, `frame_task_submit`,
`frame_event_dispatch`, `audio_options_setup` (not converted).

**How it was verified (all measured on this branch).** The calls were recorded on a reference tree (the merge base with main plus the `PP_CALLREC`
files of `native/core` and `game/core/core.c` of this branch; the recorder of a tree with converted files cannot play the game), 22 sessions, the 19
functions. 13 of them have recorded calls; `stat_race_end`, `trk_seg_local`, `update_game_data`, `sync_maxpath_to_checkpoint`, `frame_task_submit` and `frame_event_dispatch` have none (no session
calls `stat_race_end`, `trk_seg_local` and `sync_maxpath_to_checkpoint`; the recorder drops a call during which another host thread ran, which is the
case of the three that stop or hand over to a thread): they have targeted cases whose entry is stated by
the author and whose result is recorded by the unconverted port (`tools/native/targeted/r2_B5_*.py`, `seed_cases.py`). Then `diffcheck` with 24
perturbed variants per case (reference: the unconverted port), and `--mutate --per 12 --archive`.

| function | recorded / targeted cases | perturbed variants | left out (hash, reason: `tools/native/evidence/r2-B5-skipped-cases.tsv`) | mutants killed |
|---|---:|---:|---|---|
| `stat_race_end` | 0 / 17 seeds (14 used) | n/a | 3 seeds: a header absorbed into its previous block, its freed words are not state | 1 of 1 |
| `stat_race_update` | 39 | 24 per case | none | 11 of 11 |
| `coll_quad_find` | 89 | 24 per case | none | 8 of 8 |
| `gate_road_cross_find` | 31 | 24 per case | 124: gate index outside 0..9 | 10 of 12 |
| `road_tables_init` | 7 | 24 per case | none | 11 of 11 (1 equivalent) |
| `trk_poly_test` | 111 | 444 (4 per case: 24 per case, 1,191 valid variants, exceeds the harness time limit: each case gathers the road through the thunk) | 222: a pointer argument replaced by 0xFFFFFFFE / 0xFFFFFFFF, the native thunk faults in `nat_cell` | 9 of 9 over the 111 recorded cases (3 equivalent) |
| `trk_seg_local` | 0 / 30 | n/a | none | 3 of 3 |
| `update_game_data` | 0 / 138 | 2,656 | 7: an index outside its table | 9 of 11 = 82% (1 equivalent) |
| `update_resurrecting_car` | 31 | 400 | 9: an index outside its table | 4 of 11 = 36% (1 equivalent) |
| `car_anim_slot_update` | 24 | 333 | none | 6 of 7 = 86% |
| `car_shadow_quad_update` | 118 | 1,409 | 2: an index outside its table | 6 of 12 = 50% |
| `fPathInterp` | 90 | 24 per case | none | 8 of 10 = 80% (1 equivalent) |
| `sync_maxpath_to_checkpoint` | 0 / 11 | n/a | none | no mutable line |
| `car_explosion_particles_update` | 66 | 1,088 | 12: an index outside its table | 11 of 12 = 92% |
| `explosion_ring_update` | 44 | 797 | 1: an index outside its table | 10 of 12 = 83% |
| `frame_task_submit` | 0 / 36 | 836 | none | 8 of 8 |
| `frame_event_dispatch` | 0 / 159 seeds (53 distinct) | 997 | none | 7 of 7 (3 equivalent) |

Every recorded, targeted and kept perturbed case passes (`trk_poly_test`: 111 recorded and 222 of 444 variants) (`/tmp`-built final run over recorded + perturbed + targeted: for example `update_game_data`
2,785 cases, `car_explosion_particles_update` 1,059, `explosion_ring_update` 780, `frame_event_dispatch` 898, `frame_task_submit` 868).

**Below the V3 bar (80%): `car_shadow_quad_update` (6 of 12), `update_resurrecting_car` (4 of 11).** Cause, measured by
applying a mutant by hand: a native function has no emulated frame, and `dc_main.c` leaves the words of the function's own frame out of the
comparison (`0x80000000 + p < entry_sp`). What these two functions compute into locals and hand to a callee that still takes N64 addresses (the
four shadow corners for `poly_record_set`, the difference vector for `vec3_length`, the interpolation outputs) is therefore not observable: a
mutant of that arithmetic passes every case (checked: flipping the sign of the lowered corner height in `car_shadow_quad_update` still gives
PASS on all 118 recorded cases). The same limit applies to the other frame-passing functions of this batch (`fPathInterp`, `update_resurrecting_car`;
`update_game_data` is not affected: its callee arguments are member addresses). It ends with the callees' own conversion (typed local arguments);
the entry in `wave2-loop.json` / `wave1.json` records the measured rate.

**Shared files touched (additive).**
- `tools/native/heap_types.spec` (and so the regenerated `game/native/types.h`, `native_layout.c`, `tools/native/native_layout.tsv`, `native_model.md`,
  `shape_check.c`, `tools/native/shape_check.tsv`): `CarEffectRec` members `mat`, `position`, `alpha`, `phase`, `delay`; `CarParticlePool` members `pos`,
  `alpha`, `phase`, `life`, `timer` and the `CarParticle` records (`car_particles_0..5`, four per car, 84 bytes apart); `CarSlot.flags`; `ptrfield
  CarData 896 PlayerRec` (the pose pointer `pl_input`); `extend cars`: `quat_start`, `quat_end`, `init_pos`; `extend resurrect_nodes`: `pos` of three floats;
  `CarSpec.tire_pos_x`, `tire_pos_y` (the x, y of the four tire positions; `tire_positions` is the z); `BodyCurve` with the root `body_curves`
  (three records of nine floats at 0x801114F4) and `ptrfield body_force_curve_t 0 BodyCurve`. Regenerate with `python3 tools/native/gen_native.py`
  and `python3 tools/native/shape_check.py` after merging with another lane's spec lines.
- `game/native/nat_track_b5.h`: `RoadSegV`, `VertV`, `nt_get_segs`, `nt_get_verts`, `nt_frame_base`, `nt_reload_f32` (earlier commits) and
  `car_particles_of`, `car_particle_handle`, `car_tirepos`.
- `tools/native/evidence/r2-B5-skipped-cases.tsv`, `tools/native/targeted/r2_B5_*.py`, `tools/port/data/mutation/*.json` (the entries of the batch's functions).

**What the native functions do not yet do (and why).** The callees that take N64 addresses are still called through the registry with the addresses of
native members (`nat_map_n64`): `mat3_copy`, `mat3_rotate_x/y/z`, `vec3_mul_mat3`, `interpolate`, `make_uvs_from_quat`, `poly_record_set/free`,
`scene_node_free`, `effect_node_free`, `osStopThread`, `osStartThread`, `osSendMesg`, `osRecvMesg`, `game_reckon_all`, `heap_alloc_at`, `inflate_decompress`,
`bzero`, `visual_part_show_set`, `text_cmd_queue_replay`, `ui_dl_end`. Where the original passed a local (the shadow corners, the resurrection waypoint
vectors, the received message pointer) the function holds a real local and writes it to the cells of the original's frame for the call
(`nt_frame_base`); this goes with each callee's own signature. `stat_race_end` (the lock and the heap free are the ROM's own copy of the
heap routines) and `frame_event_dispatch` (the message record is the scheduler's) read one word of an object the model has no member for by address
(`nat_peek_u32`); `frame_task_submit` writes the display-list commands through the write pointer by address (the list is the renderer's byte buffer, not
state) and keeps the OSTask words as `u32` constants (hardware interface). `sync_maxpath_to_checkpoint` keeps the overlay load as calls (the overlay rows of
`design_decisions.tsv`: no load in the end state, a state reset) and reads the ROM address of image A with `nat_peek_u32(0x8002B020)` (the loader's
`NlData.overlay_rom[0]`; the word is boot data the model has no member for).

**Not converted.**
- `anim_path_reset` (ROM 0x800C085C, 9 recorded calls): its camera record (0x8014E4E0, 112 bytes each, fields +20 matrix, +56 position, +108 control pointer)
  lies inside the generated `cars` block (`cars[8]` of 9, the real car count is 6), so its bytes are members named after car fields and a camera record has
  no native struct; the control record, the scene and the key array (`CamCtl`, `CamScene`, `CamKey`: heap records the function reads and writes through
  the pointer at +108 / +0 / +28) have no struct in the model either (they are untyped heap payload, so a thunk cannot read them from the image).
  Converting it needs a `Camera` root that takes bytes from `cars` (fixing `cars` at 6 elements, a change to a block every car function uses) plus
  three heap record types and a key-array view: spec and regeneration work across blocks other lanes' converted functions use; it was not done.
- `audio_options_setup` (ROM 0x800D71D0, 1 recorded call): the options rows (12 records of 64 bytes at 0x801102B4) are covered by three overlapping
  generated blocks (`arr_801102B4` for rows 0..7 only, `audio_options_rows`, `audio_options` starting at 0x801104BA), and for rows 8..11 only the low
  halfword of the scene-node handle at +4 is a member (`audio_options.rows_8_node`, ...): the function writes the whole word, so the high halfword of
  the exit word cannot be produced and compared. The matrices and positions it writes belong to `audio_options` members of the converted
  `audio_options_boxes_create_once`. Converting it needs those rows re-homed as one record type, which changes the block that converted function uses.

**Not done / to do at integration.** `tools/native/converted.tsv` and `schedule.md` are not regenerated here (`converted_status.py` needs a full diffcheck
run over every converted function, and `unblock.sh` re-runs the schedule over the merged tree); `tools/native/unblock.sh` after merging this branch
with the other round-2 batches regenerates the pointer tables (the two new `ptrfield` lines).
## Round 2, U1-platform-handports (platform layer and ROM-only hand ports)

Branch `native/r2-U1-platform-handports` from `native/loop-r2plan` (parent `native/loop-r1`). Recorded on a reference tree (the merge base `c6757b7a` with this branch's
`PP_CALLREC` files `pp_registry.c`, `pp_rt.h`, `core.c`, `Makefile`): 46 of the 57 functions of the assignment have recorded calls in the 22 sessions (65.0 MB, not kept).

- Converted with diffcheck, perturbation 24 and mutation V3:
  - `title_pos_calc` (0x800A6244, `game/boot/title_pos_calc.c`, native signature `title_pos_calc(s32, const f32 *, const f32 *, f32 *, s16 *)`): 443 cases PASS (42
    recorded, 30 targeted seeds `targeted/u1_title_pos_calc.py` run by the reference, the rest perturbed; 178 perturbed variants whose screen index leaves 0..3 are out of the
    native table and are skipped by hash). Mutation 14 of 17 killed (82%); the 3 survivors are `<` to `<=` at a value whose result is the same either way (x or y exactly
    -32768.0, 32767.0 or depth exactly 2.5).
  - `race_road_next` (0x800B9F60, `game/race/race_road_next.c`, `race_road_next(s32, s32, s32 *, s32 *)`): 537 cases PASS (25 recorded, 24 perturbed variants each); mutation 8 of 9
    (89%). `RoadBranch` gained the members `next`, `next_pos`, `prev`, `prev_pos` (heap_types.spec) and `arr_8017A510.invy` is an f32.
  - `callee_interfaces.tsv`: 21 rows at disposition `convert` (were 23); `schedule.tsv`: both functions are `native`.
- Harness: `dc-inline: ADDR,...` in a converted file's header (`dc.py`, `harness/dc_main.c --inline`) names callees the native code calls directly (a converted function of another
  file, here `mat3_mul_vec3`). The replay leaves their recorded calls out of the expected call log; the reference of `--perturb` links and runs them for real, so the variant
  follows the changed inputs.
- Platform layer: `platform_test` 695,536 checks, 0 failed (was 695,520). New: the audio task hand-off (`AudioTask {const AudioBlock *commands; u32 blocks}`,
  `nat_audio_task_submit`, sink and log; the interface `audio_task_submit` and `hw_task_submit` take, 9 checks), and osStopThread of the running thread, osDestroyThread of a
  runnable and of a parked thread (7 checks). osCreateThread / osStartThread / osStopThread (hand-off order), osMotorInit / __osMotorAccess, osContInit and the Controller Pak
  file system (osPfsInitPak, osPfsFileState, osPfsFreeBlocks, osPfsDeleteFile, osPfsReadWriteFile, osPfsAllocateFile, osPfsRepairId on a host image) have no stub body; the
  tests cover them (threads: scripted order twice, 2 x 2000 strictly alternating hand-offs; rumble: 8 calls in order at the sink; pak: round trips and random operations against
  an independent model). `core_tests.sh`: ser_test 4 random images 0 bad bytes, tree_test, heap_test 6 seeds, res_test 183 resources, codec_check 134 / 48, sample_test all ok.
- G-ram `--native-head` (serializer round trip; head = merge base `game/` with this branch's `game/native/`): 22 of 22 sessions identical, 140,876 fields.
- Not done in this task (work, not impossibility): the 21 callees still at `convert` (0x800B4360, crash_effect_spawn 0x8008EA10, pak_note_flush_locked 0x800A2378, 0x800BE9E8,
  viewport_setup 0x80001B44, trk_scenery_cull 0x8009EBC0, pak_dirty_mark 0x800A1DD4, pak_note_flush 0x800A1F18, pak_note_check_repair 0x800C7818, pak_ghost_entry_add 0x800C7EC8,
  pak_ghost_save 0x800CC040, road 0x800CF06C, race_branch_remap 0x800D3430, rf_car_surface_layers 0x800DFBA0, ai_drive 0x800E4B58, highscore_name_entry_draw 0x80104704, battle
  overlay 0x8038A408, 0x8038C910, 0x8038CA24, 0x8038D3A4, 0x8039156C) and the 34 units owned here. Recordings of all 57 exist for the next attempt (record with the reference
  tree recipe above; a native function that calls a native function of another file needs `dc-inline`).

## Round 2, U2-types-model (branch `native/r2-U2-types-model`)

Measured on this branch: diffcheck on freshly recorded cases (the merge base's unconverted ports plus the `PP_CALLREC` files of this branch, 22 sessions, 36 of the
67 owned functions have a recorded call), perturbation (24 variants per case unless noted, computed by the unconverted reference), mutation by `diffcheck --mutate
--per 12 --archive`. `schedule.py` re-run: 554 to convert (564 before), 226 convertible (204), 328 blocked (360); native 596 (586).

**Converted (10 of the 67 owned units), all PASS:**

| function | cases | mutation | notes |
|---|---:|---|---|
| `list_remove` | 1,264 | 6/7 = 86% | 7 perturbed cases left out: the list header sits in the exception-vector page (0x80000000), no member there |
| `pool_linked_list_init` | 157 | 11/11 | 14 perturbed cases left out: node size under a pointer, or node memory running over bytes no member holds |
| `pool_header_init` | 39 | 4/4 | thunk shadow of the header with `nb_sync` (the callee reads the stored words through the address) |
| `heap_compact` | 360 | 11/12 = 92% | 37 cases left out: freed-payload poison bytes written by the `heap_free` callee (28 recorded/perturbed, same reason as `heap_free`'s three), perturbed heaps whose block sizes no longer match the chain, one pointer 0x7FFFFFFF. 120 synthetic heaps in `targeted/u2_cases.py` (callee calls predicted by a model of the algorithm, minimal `heap_free` effect) took the kill rate from 7/9 to 11/12 |
| `res_chunks_init` | 25 | 4/4 | |
| `res_chunks_rebase` | 136 | 5/5 | 60 seeds in `u2_cases.py`; 167 of 303 cases left out (unaligned or aliasing table / header / entry addresses, which are address errors on the N64, and words outside the model) |
| `lookup_with_output` | 21 | 3/3 | |
| `poly_pool_reset` | 41 | 1/1 | pool = `skid_pool`, nodes `effect_objs`, cleared bytes `skid_marks` |
| `guLookAtF` | 80 | 12/12 | no recorded call: 80 seeds, variants from the reference |
| `menu_input_sound_play_two_way` | 35 | no executed site | no recorded call: 10 seeds |

New thunk-side helpers (`game/native/nat_nb.h`): `nb_sync` (a registered buffer is written to the state when its address is handed to a callee),
`nb_view` / `nb_views_end` (typed copies of the records at addresses found in words a function reads; a view that overlaps another is out of domain).
`game/native/nat_reschunks.h`: `ResHdr`, `ResEnt`, `ResTab` (the resource chunk table words are the file format's own N64 addresses).
`tools/native/targeted/u2_cases.py`: seeds for the above. The model is unchanged (`types.h`, `native_layout.*` identical to `native/loop`): `core_tests.sh` passes
(ser_test 4 random images, 0 bad bytes, 8,049 ranges, one home per byte; tree_test, heap_test, res_test, platform_test 695,520 checks, sample_test),
`make -C game/runtime regcheck`: 0 errors.

**What converting the pool and list callees unblocked (schedule.py):** 17 of the owned units are convertible now with no blocking reason left (`snd_listener_add`,
`snd_listeners_free`, `snd_listeners_init`, `snd_node_alloc`, `snd_node_free`, `voice_entity_alloc`, `event_alloc`, `event_free`, `ghost_entries_drop`,
`pak_notes_close_all`, `voice_request_{doppler,pan,start,stop,surround_pan,volume}_set`, `level_object_pools_init`, `effect_entity_pool_init`,
`snd_cmd_music_fade_handle`, `sound_frame_update`, `sound_cmd_thread`).

**Not done, with the reason found when starting each (none of it is impossible):**

- Model rows that those 17 units need before they can be written as end-state code: the list headers at 0x80146138 (voice request free list), 0x80149808 and 0x80149860
  (event lists) are loose bytes of the state map (flag bytes, count, and a head/tail word root at +8 each, `unk_80146138`, `voice_req_free_list`, `event_free_list`
  ...): a `ListHdr` spec struct with three roots replaced them and regenerated cleanly (`ser_test` passed), but it was reverted because no converted function used it
  yet and the head/tail pointee differs per list. The event pool nodes (`heap_800992AC_384`, 384 bytes) are one object with the members of several nodes mixed (+8 `handle`,
  +0xC `busy`, +0xD `active`, then +0x18 .. +0x38): a per-node struct array (`handle 8 s32[16:24]` style) has to replace it first. The voice request nodes
  (`heap_800A4CB8_1536`, link pointers typed) are ready. `effect_entity_pool_init`: the node memory 0x8013C378 (100 x 88 bytes) overlaps `camera_list_8013C300`
  (4,128 bytes, used by the converted `camera_list_clear`); one of the two has to give the bytes up. `level_object_pools_init` needs the 130 x 112 node array at 0x8014D280
  and `pool` count / size / mem members (`extend` rows for `pool_13F1E0` and the pool at 0x80143FC8).
- Inflate (`deflate_*`, `_tr_*`, `build_tree`, `gen_*`, `scan_tree`, `send_tree`, `pqdownheap`, `init_block`, `bi_windup`, `flush_pending`, `fill_window`, `longest_match`,
  `compress_block`: 22 units, none called by the 22 sessions): the `internal_state` offsets are known (0 `strm` .. 5796 `bi_valid`, trees at 120 / 2412 / 2656, `heap` at 2880,
  `depth` at 5180, 5,800 bytes) but the generator cannot nest a struct array (`ct_data_s dyn_ltree[573]`): `spec_member` takes scalar arrays only. That generator change, the
  spec struct and one seed generator per function are the work.
- SampleSource units (`hw_codebook_fetch`, `hw_voice_build_sfd`, `hw_sample_cache_resolve`, `hwInitSamplePlayback`, `audio_init`, `synth_mcmd_start_sample`,
  `car_models_quads_create`, `circuit_session_rebuild`): not started; `schedule.py` still lists the design and opaque reasons of `design_decisions.tsv`.
- `vsprintf`, `modf`, `__ecvt_internal`, `__round_helper` (host shims, no recorded call, 800 lines of address code), `controls_map_apply`, `track_coin_mark_collected`,
  `res_slot_fixup`, `res_load`, `prompt_box_update`, `pak_poll`: not started (`default_car.object`, `players.handle`, `model_tabs.ptr` have no typed target).
- Parts 2 and 3 of the goal (the 15 `*` pointer words of `pointer_untyped.tsv` and the 4 + 2 + 24 rows, the 113 shapes of `shape_check.tsv`: still 24 EXACT, 27 GENERIC,
  17 INTERIOR, 21 MISSING, 24 NOSTORE) and the `gram.py --native-head` re-run: not started. The `lang_*` functions were not touched (PASS entries unchanged).
## Round 2, U4-pointers-frontend-save (branch `native/r2-U4-pointers-frontend-save`)

Assignment: pointer typing and conversion of 87 units of the front end, save / Controller Pak, hud and modes (`tools/native/rounds/round2.json`). **Converted and verified: 16 of 87**
(the 4 text helpers and `text_width` through the earlier attempt of this branch, 11 in this one); **71 are not converted** (below). Every measured number comes from
`diffcheck` on cases recorded on the merge base with `main` plus the `PP_CALLREC` files of this branch (22 sessions), `--perturb 24`, targeted cases whose results the
reference computed (`seed_cases.py`), and `--mutate --per 12`.

| unit | cases (recorded + perturbed + targeted) | mutation (V3) |
|---|---:|---|
| `text_byte_len`, `text_char_count`, `text_strcpy`, `text_width` (earlier attempt; `text_width` on `NlFontMetrics`, kerning rows as a byte window in `nat_font.h`), `text_strcat` (targeted only: no session calls it) | 1,481 / 25 / 908 / 1,026 cases | archived by the earlier attempt |
| `text_center_x`, `text_right_align_x` (typed string pointer, measured by the `text_width` callee) | 293 / 223 | 1 of 1 each (one mutable site) |
| `text_ellipsize_to_width` (windows for dst / src, 24-byte local array at its frame address) | 378 (150 targeted seeds: the sessions only reach the early exit) | 11 of 12 = 92% |
| `text_draw_fitted` (128-byte local array) | 119 | no mutable site (straight calls) |
| `audio_options_layout_measure` (48-byte local array, the strings from `lang_text`) | 2 | 10 of 12 = 83% |
| `results_menu_boxes_set` (the inlined `text_font_set` is the member code) | 59 (9 perturbed cases skipped, see below) | 11 of 11 (1 equivalent) |
| `hud_player_name_anim` (`Blit *`, `hud_name_pos`) | 82 (36 targeted seeds) | 11 of 11 |
| `hud_rumble_insert_prompt` (`Blit *`, `hud_name_pos`, `rumble_box`) | 84 (48 targeted seeds) | 12 of 12 |
| `pause_confirm_draw` (`Blit *`) | 14 | 8 of 9 = 89% |
| `AnimateShifter` (`cars[i]`, `hud_shifter_pos`, local gear letter) | 32 (24 targeted seeds; the recorded cases are all idle) | 11 of 12 = 92% |
| `checkword` (`u8 *` windows, the three static locals are the members `unk_80156940` / `unk_80156948` / `unk_80156950`) | 615 (388 targeted seeds at the letter and digit boundaries) | 12 of 12 |

Perturbed or recorded cases left out by hash (`tools/native/targeted/u4r2_skips.tsv`, 11 hashes): 9 of `results_menu_boxes_set` and 1 of `hud_rumble_insert_prompt` (the callee
overwrites bytes of `input_buffer`, `sound_handles` and `last_notch` words that no state member covers: the known category of round 1), 1 of `hud_player_name_anim` (a perturbed byte
makes the pak port 67: the original reads 67 * 772 bytes past the pak table, native code faults on `NAT_AT`).

**New mechanisms** (all thunk-side or tool-side; the converted functions read as end-state code):

- `nat_frame_local(buf, size, frame_size, off)` (`native/nat_buf.h`): a local array that the original kept in its emulated frame (`PP_FRAME`) and passes to a callee that still takes an
  N64 address gets the address the original's frame slot had (`pp_sp` of the harness), so the arguments of the replayed callee calls are the recorded ones; `nat_patch_words`
  (`native_ser.c`) now also applies a callee's recorded writes to a foreign byte run and to such a frame local (before: dropped), so the function sees what the callee wrote
  (`audio_options_layout_measure` upper-cases the string `text_strcpy` left in its local; `text_ellipsize_to_width` cuts the string the callees copied).
- `native/nat_str.h`: `nat_be32 / nat_be16 / nat_str_entry` read the language string tables (`lang_text.strs / .strings / .header` point into `lang_data`, entries are N64 addresses
  that `nat_map_host` turns into pointers).
- The harness takes U5's `dc-direct` change (`dc.py`, `harness/dc_main.c`, identical to commit `89e535f3` of `native/r2-U5-pointers-physics-render`); none of this task's units uses it
  (their callees are replayed through the registry).

**Model** (`heap_types.spec`, regenerated): `hud_name_pos` (x, y words at 0x80115F88, entry n * 4 + i), `hud_shifter_pos` (x word, y halfword at +6, 0x80115BC8), `rumble_box` (four
box handles at 0x80154350). Gates after it: `core_tests.sh` (ser_test 4 random images, `bad_bytes=0`, one home per byte; tree_test; heap_test 6 seeds; res_test 183 resources;
platform_test; sample_test) passes; G-ram `--native-head` on the 22 sessions (head = the merge base's `game/` with this branch's `game/native`, base = the merge base): 22 of 22 sessions identical
in every field, 140,876 fields compared (6 sessions in one run, 16 in a second: the first run was cut off after 6).

**Not converted: 71 units, with what was found** (the schedule, `tools/native/schedule.md`, has the reason per unit; none of this was impossible, it was not reached):

- Text spine, 17 units: `text_glyphs_emit` needs members the model does not have (the draw-flags word 0x80149B88, the f32 0x80114748, the page table at 0x80149820, the font record words
  0x801497F0 / 0x80149800: `a2n` finds `no member` for each); behind it `text_draw_string`, `text_cmd_queue_replay`, `text_draw_wrapped`, `prompt_box_title_draw` / `_two_options_draw` /
  `_three_options_draw`, `title_text_draw`, `game_results_exit`, `results_player_panel_anim`, `results_standings_stunt_draw`, `postrace_screen_draw`.
- Hand ports that are no schedule unit (`callee_interfaces.tsv`, disposition `convert`): `title_pos_calc` (0x800B4360) blocks `audio_options_slide_draw`, `video_options_names_layout`,
  `results_standings_stunt_draw`; 0x80104704 blocks `postrace_screen_draw`; `audio_options_draw` follows `audio_options_slide_draw`.
- Profile / Controller Pak spine, about 35 units (`profile_*`, `pak_*`, `ghost_*`, `code_bits_*`, `code_string_encode`, `circuit_*`, `unl_recompute`, `playgame_state_change`, ...): `players[i].handle_48`
  has no decided pointee (the chain of `native/profile_types.h`: slot, loaded note, resource handle, `NlProfile`, against the pak note payload that `pak_note_load` fills), the
  `handle` / `h` / `arg0` variables are interior pointers into note payloads (`ghost+*`), `0x80116FE4` (the code-bit cursor) is a pointer word with no target. This needs one
  design decision for the profile payload before any of the units can be typed, then the units in the order `pak_note_*`, `profile_*_commit`, `profile_load`, `ghost_*`.
- `FilterBadChars`: now convertible (callee `checkword` is native) but its 22-entry table of string pointers at 0x801149B4 has no member and its strings are ROM text; the end-state
  home of that data (a loaded resource table) is undecided. `results_standings_text`: convertible by the schedule, not started (rodata float table 0x8002E870, name table 0x801147C8,
  `sprintf` callee).
- Blit callbacks and tables with unmodelled rodata: `attract_text_draw`, `AnimateTrackMap` (`rec13.info`), `AnimateSpeed` (`g_lang_strs + 0x328 / 0x32C` by the metric flag),
  `GetHighScoreName`, `pause_menu_draw`, `pause_panel_setup`, `profile_slots_init`, `init_state_begin`, `stunt_detect_flip` / `stunt_detect_spin`, `blast_effect_spawn`,
  `snd_listener_voice_pools_init`, `name_entry_init`, `prompt_box_text_draw`, `prompt_box_toggle_enable`, `results_*`: not started.
## Round 2, U5-pointers-physics-render (branch `native/r2-U5-pointers-physics-render`)

Assignment: pointer typing and conversion of the physics, camera, render, cars and ai units (53 units). **Converted and verified: 18 of the 53**
(`converted.tsv`, lane `r2-U5-pointers-physics-render`), plus the re-verification of two round 1 units whose callees this branch made direct.

| function | cases (recorded + perturbed + targeted) | mutation (kill rate, `--per 12`) |
|---|---:|---|
| `ForceApart`, `car_push_apply` | 569, 788 | 11/12, 12/12 |
| `scene_node_reparent`, `scene_node_release`, `scene_node_create_for_views` | 387, 40, 432 | 5/5, no mutable site, no mutable site |
| `scene_node_pose_set`, `scene_node_orient_place`, `car_matrix_frame_scale` | 1287, 42, 1355 | 2/2, no mutable site, 4/5 (80%) |
| `movcoll_body_set`, `movcoll_translate` | 1408, 32 | no mutable site (`memcpy` and `mat3_copy` only), 11/12 |
| `car_object_collide` | 911 | 8/12 (67%): the four survivors are `<` to `<=` / `>` to `>=` on a clamp whose equal case assigns the same value (equivalent mutants, argued line by line; not a missing case) |
| `voice_play_3d_checked` | 48 | 2/2 |
| `cam_view_follow`, `circle_camera_around_car`, `fix_camera_in_space`, `cam_path_follow` | 1506, 348, 559, 296 | 11/12, 11/12, 12/12, 10/12 |
| `DeathCam`, `UpdateCarObj` | 1628, 163 | 8/11 (73%, 1 more equivalent by object code), 10/12 (83%): `update_rear_camera` is inlined in each so its code is mutated. The three `DeathCam` survivors are equivalent: `magvel <= 100` to `<` only skips computing the at-rest offset that is unused at exactly 100, and `magvel < 100` to `<=` gives the blend `1 - 100 * 0.01f`, which is 0 in float |
| `LookInDir` (round 1, B8), `vector_copy_scale` (B9): now call `vector_copy_scale`, `vec3_length`, `vec3_inv_len` directly (`dc-direct`) | 695, 921 | 11/12, 3/3 |

**How they are verified.** Recorded cases of the 22 sessions of the reference tree (the merge base plus the `PP_CALLREC` files), perturbation 24 (`--perturb 24`, reference: the
unconverted port), and, for the units no session calls (`scene_node_orient_place`, `movcoll_translate`, `car_object_collide`, `voice_play_3d_checked`, `cam_path_follow`,
`fix_camera_in_space`, `UpdateCarObj`, `DeathCam`), targeted seed cases whose expected result is the reference's (`tools/native/targeted/u5r2/*.py`, run by
`seed_cases.py --dc-tree game`). Cases left out by hash are in `tools/native/targeted/u5r2/skips.tsv` with the reason for each group: a perturbed index outside the native
table (the original reads or writes the neighbouring global; native faults), a perturbed input whose result is a NaN (the NaN sign differs, or the original copies a frame
vector it never wrote). The same 7 `LookInDir` cases fail with the round 1 `LookInDir`. **A direct call into a converted callee** is declared with `dc-direct:` in the header of the
file (every address of the chain): the harness links the callee's file, skips its recorded call, and the reference runs it for real when it makes perturbed cases.

**Model changes** (`heap_types.spec`, regenerated; `ser_test` 4 random images, `bad_bytes=0`, one home per byte): `MovcollRec` (32 bytes: four box limits, mass) and `MovcollBody`
(64 bytes: shape, 3x3 matrix, position, velocity) with `movcoll_bodies` typed to it (the table behind the word is `movcoll_body_slots` such records: the first is the object the pointer
types, the others are made at their addresses by `nat_obj_at`, `game/physics/movcoll_native.h`); `finished[6]` (was 1, the code indexes six cars), `fixed_camera_pos.z`,
`arr_8012E670[4]`. Two blocks the generator had (`unk_80110682`, `unk_8012E640`) became part of these (no code refers to the old names).

**Gates after the model change** (head = the merge base's `game/` with this branch's `game/native`, as the coexistence rule says): `ser_test` 4 random images, 0 bad bytes, one home per byte; `gram.py --native-head`: 22 of 22 sessions identical in every field, 140,876 fields, 993 s wall.

**Decisions.** The object handle of a scene node (`models[i].obj`) stays an address word: its owner differs (the transform pool, an effect object, a car part) and so does the native layout
around the 3x3 matrix + position it points at, so it cannot be one `Xform *`. The converted functions reach a component through the address map (`scene_native.h`
`scene_node_obj_f32`), the same way `scene_node_world_pos` does. Road and route data (`g_verts`, `routes[].points`) are loader-owned arrays: `movcoll_translate` and `cam_path_follow` gather them
in the thunk or with `nt_get_points_stride` (as B6 does) and a vertex word the function writes is checked only where the model has a state member under it (the targeted cases put the vertex table
in `lang_data`).

**Not done: 35 of the 53 units.** The reason of each group is exact; the units named "not started" have no blocker other than the work itself (this branch stopped before them):

- blocked on an unconverted callee that takes the address of a local (the harness cannot give a native local an N64 address, so the call cannot stay a registry call): `init_camera_on_track` (`pos_pull_toward_target_if_blocked`, U6),
  `profile_obstacle_stats_accumulate` (`profile_stats_commit`, U4), `venue_object_node_activate` / `venue_object_spawn_node` / `model_node_tree_create` (effect-node and sound-node records, U6 / U3), `car_wheel_fx_spawn`, `skid_segment_update`, `car_skids_update` (`obj_pool_alloc`, U6),
  `car_orient_on_path` and `car_place_on_path` (`trk_surface_probe`, U6), `voices_update` (`voice_request`), `video_options_exit` (the 12-element `arr_8011A994` record array overlaps `unk_8011A9A0` in the model; needs the model to be re-cut),
  `car_visuals_update`, `car_scene_slots_init`, `car_anim_slot_init`, `tex_anim_init` (hand-opaque expressions over the car and texture-animation tables that have no records yet).
- blocked on typing `CarData.pl_input` (the player input record, `Q.h` -> handle -> `HN.f2c`, read by `steady_move_cam`): `steady_move_cam`, `init_steady_move_cam`, `init_view`, `setcamview`.
- camera records (`Camera`, `CamCtl`, `CamScene`, `CamKey`: the generator has one type, `heap_80097798_1194272`, for both the 36-byte scene and the 68-byte keys behind it, with different members at the same offsets): `camera_scene_dir_get`, `camera_scene_trigger_update`, `anim_object_start`, then `surface_push_apply` (calls `camera_scene_dir_get`).
- `model_record_f10_get` (the table at 0x801161F4 and its 88-byte records are not in the model), `gate_path_lengths_compute` (goto-structured, 180 lines, checkpoint header and route points; no blocker, not started), `race_hud_and_hint_update` (opaque expression), `View3Cam` (387 lines, 15 globals by literal address; no blocker, not started), `render_display_list` (1,100 lines; not started), the spark objects `car_spark_update`, `car_spark_update_tire0..3`, `car_spark_bottom_update` (the object record is not in the model: `CarData_344` exists only as a macro).
## Round 2, U6-pointers-objects-race-track (branch `native/r2-U6-pointers-objects-race-track`)

Assignment: objects, race, track, battle and boot units (42). **Converted and verified: 24 of 42** (`converted.tsv`, lane `r2-U6-pointers-objects-race-track`). Every one passes
diffcheck over the recorded or targeted cases plus 24 perturbations per case: 13,780 cases in the final run, 454 cases left out by hash with the reason of each group in
`tools/native/targeted/r2u6_skips.tsv` (an index or enum outside the native table the function now bounds: `nat_idx` trap or `NAT_AT` fault; one gate coordinate set to NaN; bytes of a word
that no member holds). `schedule.py`: native units 586 to 610, to convert 564 to 540, convertible now 205.

| group | units | cases, mutation (`--per 12`) |
|---|---|---|
| sound commands (`SndCmdSlot` payload members `arg04`, `arg08`, `byte0C`, `byte0D`) | `snd_master_volume_queue` 156 cases, mutation 2/3 (the survivor is `blend > 1.0f` to `>=`: both give 1.0, equivalent); `sync_entry_register` 148 cases, no mutable site | callers `music_start_selected` 1,194 cases 7/8 (the survivor, `song < 12` to `<=`, is shadowed by the `song == 12` test before it), `sfx_flag_set_effects_volume` 109, `speed_mode0_wrapper` 5 (no mutable site); the private copies of `snd_master_volume_queue` are gone, the callers call the registry function |
| blit callbacks | `callback_init` 106, `struct_callback_init` 239 | no mutable site |
| targets (`Target`, `TargetData` records, spec) | `target_hit_stationary_start` 518 (1/1), `target_hit_turn_start` 2,979 (7/7), `target_visual_start` 659 (1/1), `target_pickup_collect` 1,072 (3/3), `target_knockdown_start` 1,319 (1/4) | `target_knockdown_start` is below the bar for a harness reason: the three survivors are the `car->dir * 0.125f` products held in a local that only the `LookInDir` callee reads, and the harness neither compares a frame word nor sees what a callee read from the function's own frame |
| track (typed road, route and box views in `nat_track_u6.h` / `nat_track_b6.h`) | `path_walk_next` 230 (2/2), `path_walk_prev` 252 (4/4), `path_pos_retreat` 404 (7/9), `road_box_scene_find` 195 (6/7, 1 equivalent), `track_bounds_compute` 1,091 (10/10), `gate_route_cross_find` 565 (10/12), `track_coin_collected` 248 (8/8), `gate_cross_indices_update` 430 (12/12; `cp_slot` is the 20-slot view of a checkpoint over `node`, `first_point_24_`, `raw_26`, `second_point`, `raw_2E`, `index` and `checkpoint_cells_tail`) | `path_pos_retreat`: the two survivors are `segment < 0` to `<=` and `*out_distance < 0` to `<=`; the first needs the words `map_net` and the loop checkpoint's node, which the unconverted port does not read on the path the seed takes (the harness image holds only words the reference touched), the second is equivalent (it stores 0 over 0). `gate_route_cross_find`: `>=`/`<=` of the radius test (float boundary) |
| objects, race, other | `obj_pool_alloc` 1,028 (2/2), `target_overlap_low` 610 (12/12), `finish_state_alt` 33 (4/5), `pos_pull_toward_target_if_blocked` 190 (10/10) | |

**Seeds** (NOCASES units; the reference records the result, `seed_cases.py`): `tools/native/targeted/r2u6_track_cases.py` (the four track walks, `road_box_scene_find`, `target_overlap_low`),
`r2u6_cases.py`, `r2u6_sound_cases.py`, `r2u6_misc_cases.py`, `r2u6_gate_cases.py`, `r2u6_bounds_cases.py`, `r2u6_target_cases.py`. Where a function writes through an output pointer, the seed puts the
output in a mapped block (`arr_8010FFD4`): a caller frame word is not compared by the harness, so an output left in a frame cannot kill a mutant.
`diffcheck`'s reference for `speed_mode0_wrapper` and `sfx_flag_set_effects_volume` is the unconverted port with its private copy of `snd_master_volume_queue` replaced by a call to the registry function
(the same code: the callers call it as a callee now).

**Harness and model changes** (`ser_test` and the serializer round trip re-run on the 22 sessions, below):
- `tools/native/harness/dc_main.c`, `state_native.c`, `dc_iface.h`, `game/native/native_ser.c` (`nat_foreign_host`), `nat_buf.h` (`nat_local_addr` hands out a distinct pseudo address per live local): a word that a replayed callee
  wrote into the original's frame is applied to the local the converted function passed (`dc_native_poke_local`), so a function can hand a local array to a callee that fills it
  (`pos_pull_toward_target_if_blocked` passes `vec` to `vec3_normalize`; `target_knockdown_start` and `target_visual_start` pass the direction and the matrix local to `LookInDir`).
- `heap_types.spec`: `SndCmdSlot` members `arg04`, `arg08`, `byte0C`, `byte0D`; records `TargetData` (76 bytes) and `Target` (112 bytes: `flags`, `node`, `type`, `uv[9]`, `soundPos[3]`, `state`, `slot`, `data`).
  `unblock.sh` and `shape_check.py` re-run (placeholders for the target shape are gone).

**Gates measured:** `core_tests.sh` passes after the model change (`ser_test` 4 random images, `bad_bytes=0`, one home per byte, 3,430,589 mapped bytes; tree, heap, res and platform tests 695,520 checks);
G-ram `--native-head` (head = the merge base's `game/` with this branch's `game/native`): 22 of 22 sessions identical in every field, 140,876 fields, 902 s.

**Left (18 units), not converted in this run:** `debris_object_update` (`Obj`, `Model`, `Phys` records and a frame vector for `rotateuv` are not in the spec), `circuit_code_apply` (callee `race_record_begin` not convertible; the bit
reader callees fill frame cells), `race_distance_stats_commit` and `race_stats_commit` (`profile_stats_commit`, a writer of the profile through a handle, needs a writable profile view with the N64 address
of the block), `pak_note_block_checksum_update` (same writable profile view; the block is `NlProfile.session` at +1780), `car_exhaust_flames_update` (`hud_options+*` record), `object_box_car_collide` (the record
behind `heap_800B2DF8_832.record` has no type; callee `car_object_collide` takes the car by address), `coin_object_update` (no blocking reason in `schedule.tsv`, not attempted), `player_conditional_check` and
`car_sounds_stop` (the layer records at 0x80140420, 0x80140640, 0x801406C0 are partial members of three tables: the model needs one `SndLayer` record of 20 bytes per layer for a typed pointer), `audio_options_input`
(callee `menu_input_sound_updown`), `race_car_reset_check` (opaque expression at line 121 and `Vehicle2056` accesses), `RaceStateMachine_Update` (pointer variable `v`, `pause_panel_setup`), `trk_road_tube`,
`world_raycast`, `trk_surface_probe` (the segment table `g_segs` of 132-byte records is a loader-owned word with no typed view; the matrix and position arguments are caller memory the callees `trk_rot01` /
`trk_rot12` rewrite), `scene_node_model_draw` (1,454 lines) and `scene_walk` (1,841 lines; both read the scene node and display-list records).


## Round 2 integration (branch `native/loop`)

The 15 round 2 branches are merged in the order B1 .. B9, U1 .. U6 (one merge commit each, a syntax-only compile of the 700 to 880 files that include
`native/types.h` after each merge). Generated files (`types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md`, `shape_check.*`, `ptr_placeholders.h`, the
callee, opaque and pointer tables, schedule) were regenerated from the merged spec and generator, never merged by hand; the mutation archives are merged by
function (no function was changed by two sides); `converted.tsv` and the plan sections of the lanes are the union of the rows.

**What the merge changed in the model (each one a few lines of spec):**

- `CarSpec.tire_pos_x / tire_pos_y` (B4; B2's `tire_x / tire_y` dropped, `anim_state_update` follows); `CarSlot` +12 is one union of `idx` (B2), `angle` (B2) and `flags` (B5);
  `Car.init_pos[3]` (B5) replaces B4's `initpos_0..2` (`init_road` follows).
- The VIDEO options screen is one record, `VideoNode` (B6) with the turn angle at +8 (B3's `OptionsRow` / `options_rows` and `video_options.selector_*` dropped: the cursor is
  `video_nodes[8]`); the two button names are a 24-byte run (a 16-byte second record would run over the palette array at 0x801226C0).
- One id table: B4's `texframes[386]` owns 0x801427C0 .. 0x80142AC4. B6's `PuffFrames` (the dust puff frames, texframes[196..213]), B2's `unk_80142970` (the trail objects,
  texframes[218 + k]) and `unk_80142998` (texframes[236]) were the same halfwords; `car_effect_entities_update`, `car_trail_slot_init`, `car_draw_cb` follow.
- One moving-collision body record: U5's `MovcollBody` (B4's `MovBody` and `nat_movcoll.h` dropped; `ai_moving_body_slow_factor` uses `physics/movcoll_native.h`).
- `SndCmdSlot`: U3 / B2 payload members and U6's `arg04 / arg08 / byte0C / byte0D` coexist (same-width members are alternatives of one union; `value` is the u32 at +4).
- HUD anchor tables: U4's `hud_name_pos` and `hud_shifter_pos` start at the n = 1 group (0x80115FA8, 0x80115BE8, 16 entries each; the n = 0 group lay over B6's
  `wrong_way_anchor` and `tach_anchor`); the three U4 files index `n * 4 + i - 4`.
- U3's `track_vertex_table` pointer (`road_data_load`, `track_bounds_compute` follow); `rumble_box[5]` and `unk_8015439C.unk_2C` replace the members of `unk_80154188`
  that `race_hud_release` and `options_defaults_init` used; `arr_8017A510.invy` is a float (U1): the two files that held the word (`view_projection_set`,
  `view_screen_point_unproject`) follow; B4's file-local walk check in `road_graph_link_build` is renamed (B6 exports `road_node_walk_check`).
- A silent kind of break found by diffcheck, not by the compiler: a member that changed from u32 to f32 still compiled (`nat_f32_bits(x)` takes a float). The -W pass of round 1
  (`-Wpointer-to-int-cast -Wint-to-pointer-cast -Wint-conversion -Wincompatible-pointer-types`, plus `-Wfloat-conversion`) over the 883 files is clean now except for 12
  const-qualifier warnings of U3's sequence files and the unused-value ones of `options_menu_setup`.

**Harness merged:** `dc.py` / `dc_main.c` carry both mechanisms (U1's `dc-inline: ADDR` and U5's `dc-direct: ADDR=file.c`), B4's staged frame words (`stage_is_marked`, compared even when
`DC_FRAME_IN` is off) and B6's opt-in `DC_FRAME_IN=1`. `native_ser.c`: a member whose native home is the first byte of the record (its N64 offset is not 0) has the record's host
address; the pointer to the record is the one that maps back, a pointer to that member stays a token (ser_test seed 3 failed on `0x803B6DD8` against `fe_ovl_track_rows`: the
bug U3 reported). `regcheck_allow.txt`: two INLSIG lines (`track_coin_collected`, `trk_poly_segment_test`: native signatures), three stale ones deleted. `converted_status.py` knows the
`native/r2-*` lanes. The drivers of this run are in `tools/native/integrate/`.

**Diffcheck of every converted function (measured; 900 functions in the files that differ from `native/core`, `converted.tsv` regenerated):** recorded on a reference tree (`main` plus the
`PP_CALLREC` files, 22 sessions, 639 functions have a call), the targeted seeds of the lanes re-run on that tree (the specs with TEMPLATE, the `r2u6_*` entries, `b2_cases`, `u3_cases`,
`frontend1_cases`, `r2_b4_seed`, `r2_u3_audio`, and the exact-seed generators `b1_cases`, `u2_cases`, `u5_cases`, `b8_cases`, `synth*`), `--recorded-only`, one clean build directory:
**801 PASS (66,903 cases), 98 NOCASES, 1 NOSRC** (`vec3_length`, a host function: `b9_shim_diff` 253,000 comparisons, 0 failed). The first run on the merged tree failed in 14 functions: the model
changes above (`view_projection_set`, `venue_ids_init_and_spawn`, `car_slot_nodes_init`, `movcoll_body_set`, `car_object_collide`, `scene_node_color2_set` seeds at node 695), link
resolutions (heap, `tanf` needs `b9_modff_replay.c`), and hashes outside the domain (`tools/native/evidence/r2-integration-skips.tsv`: heap_free / heap_compact poison bytes, three
stat_race_end seeds, one hw_ai_thread recording, one synthetic case, five node-695 seeds, 1,621 AnimateDot seeds in the two classes of `r2-B6-skips.tsv`). The lanes' own skip lists
are passed along (`mkskips.py`: 101 functions). Perturbation (`--perturb 24`) was not re-run for the 900 functions (it costs hours); it was run for the 64 whose evidence changed
(below), and every lane's own result stands for the files this integration did not touch.

**The 98 NOCASES** (no session calls them and no seed of the repository was runnable on the reference): 14 host shims (`guMtx*`, `guOrtho`, `guPerspective`, `memchr / memcpy / memset / strlen`,
`modff`, `osGetThreadId`, `osScAddClient`, `osSetEventMesg`, `update_viewport`: compared by `platform_test`, 695,536 checks, 0 failed), 37 musyx units (hw / data / seq / s3d; generators for some of them exist in `tools/native/targeted` but were not run, or recorded no case, in this run) and
47 others: the thread mains (`audio_thread_main`, `dma_thread_main`, `rumble_thread_main`), `display_list_traverse` and small units in frontend, save, memory, track, render, physics, objects and camera (the rows of
`converted.tsv` that say NOCASES). Their lane evidence
(targeted cases whose recordings are ROM-derived and not kept) is unchanged.

**Mutation (V3), re-measured with `--perturb 24 --mutate --per 12 --archive` for the 64 functions whose archived entry no longer matched the source** (the 22 functions this integration edited and
the 42 of B1, B2, B3, B4, B6, U3, U4, U6 whose lane did not finish or re-run it): entries are in `tools/port/data/mutation`. Below the 80% bar by the tool's count: `anim_state_update` 7/12,
`car_draw_cb` 5/12, `view_projection_set` 4/7 (as before), `view_screen_point_unproject` 3/9 (B3), `car_slot_nodes_init` 1/4, `ai_moving_body_slow_factor` 9/12, `snd_master_volume_queue` 2/3,
`race_hud_release` 7/10, `voice_play_3d` 4/7, `audio_options_anim` 9/12, `race_countdown_numbers_draw` 9/12, `synth_mcmd_last_note` 2/4 (two equivalent, counted in `equivalent_manual.tsv`).
0/0 (no killable mutant): `hwStart`, `snd_group_remove_fx`, `sndSeqStop`, `synth_fx_ctrls_copy`, the nine `inpGet*` and the nine `synth_mcmd_*_select`, `movcoll_body_set`, `sync_entry_register`.
263 functions of round 1 keep the archived entry they had (stale by sha only for the reasons their lane recorded: no mutation site, or never re-run).

**Gates (measured):**

- `tools/native/core_tests.sh`: ser_test 4 random images, 0 bad bytes, 6,532 ranges, one home per byte; tree_test, heap_test, res_test, platform_test 695,536 checks 0 failed, codec_check
  (deflate 134/134, lzss 48/48), sample_test: pass.
- `gram.py --native-head` on the 22 sessions (head = the merge base's `game/` with this tree's `game/native/`, base = the merge base): 22 of 22 sessions identical in every field, 140,876 fields, 573 s wall (the run before the last model change: 515 s, the same fields).
- `game/run_all.sh` (`GC_BUILD_DIR=/tmp/fsLoop2/ra`, `-j 2`): 14 pass, 0 fail, 9 skip (the six oracle suites and the `race` stage defer to the switch; `ai` has no suite; `track` needs the legacy dumps).
- `make -C game/runtime regcheck`: 0 errors (3,398 call sites, 1,114 inlined copies, 35 allow-listed lines).

## Round 3, batch B1 (branch `native/r3-B1`, audio: sound listeners and nodes, audio options screen)

Six functions, all converted: `snd_listener_add`, `snd_listeners_free`, `snd_listeners_init`, `snd_node_alloc` (wave 0), `audio_options_setup`, `audio_options_input` (wave 1).
They include `native/types.h`, keep `pp_info_<name>` and the thunk, use no `PP_FRAME`. Recorded on a reference tree (`main` at the merge base plus the four `PP_CALLREC`
files), 22 sessions; `diffcheck` with the generated state module.

Conversion decisions:
- The listener nodes (`heap_800C84FC_320`) and the sound nodes (`heap_800992AC_5440`) are made with `nat_obj_at` from the list-head address words (the model keeps those as `u32`);
  `snd_listener_add` returns the node and the thunk maps it back (-1 for NULL), `snd_node_alloc` returns the node (0 for NULL). The node lists of `snd_node_alloc` are the direct
  doubly linked case only (helpers as in `voice_play_3d`); `snd_listener_add` / `snd_listeners_free` call `list_remove` / `list_insert_before` through the registry with the
  address-map addresses. An empty free list (both originals stored through address 0) takes no node.
- The four vectors of `snd_listener_add` are float triples read by the thunk (`nt_rdf`): the caller's fourth vector is the identity matrix row at 0x80114198, which the model keeps as three
  separate blocks, so a pointer to it is not three contiguous floats.
- `audio_options_setup` / `audio_options_input`: records 0 to 7 are `arr_801102B4[]`, record 8 the selector (`audio_options`, as in `audio_options_anim`); records 9 to 11 are the
  `unk_801104B8` matrices and the `audio_options` positions. The scene node word of records 8, 9, 11 is two halves in the model (high half in `unk_801104B8`, low `s16` in
  `audio_options`): `row_node` / `row_node_set` assemble it with explicit shifts. The `input` locals the original read and never used (`pad_axes` floats, a pad record address) are
  not reproduced. A node id of -1 from `scene_node_create` takes no tag (the original stored through `models[-1]`, the word before the table: audit rule, bound first).
- Model change (additive, `heap_types.spec`): `heap_800C84FC_320.prev` at +4 (typed pointer). The doubly linked listener lists write it through `list_insert_before` / `list_remove`
  and no trace word covered it, so a link written by the registry callee was lost in the first diffcheck of `snd_listener_add` (7 of 7 recorded cases failed). Generated files
  (`types.h`, `native_layout.*`, `native_model.md`) regenerated.

Measured (`diffcheck`, cases = recorded + seeds of `tools/native/targeted/r3_B1_*.py` run through the reference; the sessions call `snd_listener_add` 12 times, `snd_listeners_free` 10,
`snd_listeners_init` 6 (all with debug flag bit 8 set: the body never runs), `audio_options_setup` and `audio_options_input` once each, `snd_node_alloc` never):

| function | cases (distinct) | perturbed variants kept | result | mutants killed (`--per 12`) |
|---|---:|---:|---|---|
| `snd_listener_add` | 7 + perturbation: 113 | 106 (`--perturb 24`) | PASS | 2 of 2 (2 executed sites) |
| `snd_listeners_free` | 5 + perturbation: 30 | 34 (`--perturb 24`) | PASS | 1 of 1 |
| `snd_listeners_init` | 538 (1 recorded + 1,348 seeds of the loop, the game mode 2 test and the volume call) | 695 (`--perturb 3`) | PASS (1,222 cases with them) | 3 of 3 (the recorded cases alone reach 0 sites) |
| `snd_node_alloc` | 216 seeds (no session call) | 490 (`--perturb 3`) | PASS, 80 variants skipped | 5 of 5 |
| `audio_options_setup` | 913 (1 recorded + 912 seeds: debug branch, rows with and without a node, halves of the node words, sound start) | 2,012 (`--perturb 4`) | PASS, 18 variants skipped | 12 of 12 (14 sites) |
| `audio_options_input` | 3,081 (11 recorded + 3,504 seeds: every button, wraps, setup call, title modes, both exits) | 4,405 (`--perturb 3`) | PASS, 222 variants skipped | 12 of 12 (22 sites) |

The seed generators declare the callee log from the C; the reference's own calls matched it for 3,504 of 3,504 (`audio_options_input`), 216 of 216 (`snd_node_alloc`) and 912 of 912
distinct seeds (`audio_options_setup`: 936 generated, 24 are the same flag value listed twice); `snd_listeners_init` kept 1,348 of 1,812 (302 per flag value with bit 8 clear, 70 per value
with it set: every dropped seed has the bit set, where the call returns at once; not diagnosed further).
Skipped perturbed cases (`tools/native/evidence/r3-B1-skips.tsv`, 320 hashes, all outside the function's domain): 222 `audio_options_input` (player index `unk_8015698C` outside 0..3: the
original read past the pad tables), 18 `audio_options_setup` (`res_name_index` outside the 9-entry name table), 80 `snd_node_alloc` (the list flag bytes, direct and doubly linked since boot,
perturbed: the list helpers fault, as `voice_play_3d`'s do). Evidence class: the archived entries are `via native-diffcheck` and all at or above 80% (100% for the six).
`tools/native/core_tests.sh` after the model change: exit 0 (the end of its output: `platform_test: 695536 checks, 0 failed`, `codec_check: deflate 134/134 resources equal, lzss 48/48`, sample_test ok; the serializer tests above them ran in the same exit status).
`make -C game/runtime regcheck` (this tree): 1172 registry entries, 240 hand entries, 0 errors; regcheck.py 3391 call sites, 1109 inlined copies, 35 allow-listed, 0 errors.
Not done here (integrator): `schedule.tsv` / `schedule.md` regeneration, `converted_status.py` lane list for `native/r3-*` (the six rows are in `converted.tsv` by hand), G-ram after the one-member model change.
## Round 3, B2 (branch `native/r3-B2`, audio: sound nodes, voice requests, command thread)

`snd_node_free`, `voice_entity_alloc`, `voice_request_doppler_set`, `sound_frame_update`, `sound_cmd_thread` (entry B2 of `tools/native/rounds/round3.json`) are native C. All five pass
diffcheck on recorded, perturbed and seeded cases (123, 1,122, 1,080, 141 and 3,264 cases) and keep V3 (mutation 1/1, 6/6, 2/2, 6/6, 40/40; `via: native-diffcheck` entries in
`tools/port/data/mutation/`). `sound_cmd_thread` is never called in the 22 sessions (a thread main that never returns); its loop body, which holds its logic, is verified through a
scratch registration (`tools/native/targeted/r3_B2_sound_cmd.py`, mutation through `r3_B2_sound_cmd_mutate.py`). 60 perturbed variants are left out with reasons
(`tools/native/evidence/r3-B2-skips.tsv`): an indirect list header the native list copies fault on, the unmodelled flag byte at 0x80144020, one callee word. Numbers and
details: `tools/native/evidence/r3-B2.md`. No header, model or table changed; `regcheck` 0 errors.
## Round 3, batch B3 (branch `native/r3-B3`: voice requests, View3Cam)

Converted (6 of 6): `voice_request_pan_set`, `voice_request_start`, `voice_request_stop`, `voice_request_surround_pan_set`, `voice_request_volume_set`, `View3Cam`. All pass diffcheck on
recorded cases (reference tree: `main` plus the four `PP_CALLREC` files) and `--perturb 24`, with 232 perturbed cases left out by hash (`tools/native/evidence/r3-B3-skips.tsv`, reasons per
group: a perturbed pointer word that is no RDRAM address, 30 cases of stop / start; a view index outside 0..3, 47 of `View3Cam`; a NaN result that differs only in its sign bit, 155 of
`View3Cam`). Cases: stop 292, start 1,214, pan_set 840, surround_pan_set 1,338, volume_set 1,547, View3Cam 3,805 (duplicates counted once). No function is unreached in the sessions.

| function | mutants killed (`--perturb 24 --mutate --archive`) |
|---|---|
| `voice_request_stop`, `pan_set`, `surround_pan_set`, `volume_set` | 3/3, 3/3, 3/3, 3/3 (100%: every executable site, `--per 12`) |
| `voice_request_start` | 7/7 (100%, `--per 30`; the first run, 6/9, left the handle counter wrap and the loop bound: the loop bound moved into `voice_slot`, `dc-vary` sets the counter to 0xFFFFFE / 0xFFFFFF / 0x1000000) |
| `View3Cam` | 27/30 (90%, `--per 30`; the first run, 8/12, left four exact-threshold comparisons: `dc-vary` forces speed exactly 100 and 30 and wheel averages 0.5 / 1.0 / 1.5) |

Design. The voice table slot (`heap_800A4CB8_384`, 24 bytes N64) and the request node (`heap_800A4CB8_1536`) are heap record objects made at their addresses (`game/native/nat_voice.h`: `voice_slot`,
`voice_req_free_back`, `voice_req_node_at`, thunk helper `voice_req_active_prepare`), as `nat_snd.h` does for sound nodes. The queueing and lookup copies each original file held stay in the file
(so their lines are mutated with the function); the recorded callee logs (`list_remove`, `list_insert_before`, and for `pan_set` `voice_req_find` / `voice_request_post`) are unchanged. Audit rows: the
float-bit pan is a float after the thunk (`nat_bits_f32`); null-base rows: an exhausted node pool drops the request (`start` returns -1 before it takes a slot); id-encoding: `voice_slot` refuses an index
above 255 or not below the voice count (`dc-const` / `dc-keep` hold the count 16, which no recorded stop / pan / volume call read). `View3Cam` calls `car_matrix_frame_scale`, `vec3_length`,
`vector_copy_scale`, `interpolate` directly (`dc-direct`); its ROM float constants are compiled in (`dc-const`).

Model (heap_types.spec, regenerated): voice slot bytes `unk_2 .. unk_5`; arrays `wheel_contact_count` (s8[4] at 0x801525F8) and `wheel_contact_avg` (f32[4] at 0x80152680), which replace
`elimination_timer.count`, `unk_801525F9`, `movcoll_item_count.unk_0_4` and `unk_80152684` (no converted file used them). Shared header added: `game/native/nat_voice.h` (new).
## Round 3, batch B6 (branch `native/r3-B6`)

All 6 functions of the entry are native, in the order of the entry: `anim_path_reset`, `coin_object_update`, `entity_hierarchy_update`, `event_free`,
`car_spark_update`, `car_spark_bottom_update`. Calls were recorded on a reference tree (`main` plus the four `PP_CALLREC` files of the branch), 22 sessions;
`entity_hierarchy_update` and `car_spark_update` have no recorded call (their callers hold file-local copies), so they run on targeted seeds the reference port
recorded (`tools/native/targeted/r3_B6_*.py`, `seed_cases.py`). `event_free` (4 recorded calls, one path) and `car_spark_bottom_update` (speed rarely at 13) got
seeds as well. Evidence = recorded + targeted + perturbed cases that pass; mutation `--per 12` (`"via": "native-diffcheck"`, `tools/port/data/mutation/wave1.json`).

| function | cases | recorded / seeds | mutants killed |
|---|---:|---|---|
| `anim_path_reset` | 43 | 7 recorded (all idx 0), 36 perturbed | 10/12 = 83% (the two survivors compare the key count of a ping-pong scene, a word no recorded call touches) |
| `coin_object_update` | 795 | 90 recorded + perturbed | 10/10 |
| `entity_hierarchy_update` | 319 | 336 seeds (207 kept distinct) + perturbed | no mutable site |
| `event_free` | 6,577 | 4 recorded calls (1 case), 480 seeds, perturbed | 1/1 (one mutable site) |
| `car_spark_update` | 576 | 148 of 154 seeds + perturbed | 10/12 = 83% (`>=` to `>` at the state limits 3 and 4) |
| `car_spark_bottom_update` | 819 | 97 recorded + 521 seeds + perturbed | 6/6 (before the seeds 2/6: the placing branch was not reached) |

Left out by hash, with the reason (`tools/native/evidence/r3-B6-skipped-cases.tsv`): 47 perturbed variants of `car_spark_bottom_update` whose slot car index is outside 0..5
(nat_idx trap), 1 of `coin_object_update` (the callee rewrites the low half of the word that holds `effect_node_count`; the half is no member).

**Model changes (shared inputs, `tools/native/heap_types.spec`; `types.h`, `native_layout.*`, `native_layout.tsv`, `native_model.md` regenerated with `gen_native.py`, `shape_check.py`)**
- `AnimKey` (68), `AnimCtl` (72), `AnimScene` (36), `AnimObj` (112): the path-animated level objects of `anim_path_reset` (object matrix +20, position +56, control +108;
  control: scene, time, key index +12, mode +14, look point, matrix copy; scene: flags +16, key count +20, key array +28, current control +32; key: position, scale, quaternion).
  A key beyond the first is made at its address (`anim_key`), as the sound nodes are; the index is not tested against the key count because the original reads the count only
  for a ping-pong scene (a recorded image holds the word only then).
- `TargetData` (the coin record): `matrix` +4, `position` +40, `spin` +60.
- `Target.link`, `AnimObj.link` (+0) and the root `level_obj_links` (130 records of 112 bytes from 0x8014D280, the pool of `level_object_pools_init`): `pool_node_remove`
  rewrites the first word of the neighbours of the node it removes, whatever record they are. **`cars` is now 6 elements** (it had 9; elements 6 to 8 were the level-object
  memory, as B4 and B5 noted): the 889 files that include `native/types.h` compile (syntax only), `tools/native/core_tests.sh` passes (ser_test: 3,458,450 bytes in 6,754
  ranges, one home per byte, 0 bad bytes; platform_test 695,536 checks, 0 failed).
- `coin_object_update` calls `rotateuv` through `NAT_CALL` (the spin step is a local; the direct call is `pp_rotateuv`), so its diffcheck links `game/math/rotateuv.c` (`--extra`).
## Round 3, batch B8 (branch `native/r3-B8`)

All 9 functions of the entry are native (include `native/types.h`): `car_part_slots_init`, `car_parts_color_set`, `car_slots_clear`, `car_visuals_hide`,
`display_list_traverse`, `dl_relocate`, `dl_tri_winding_flip` (the seven render files of round 1's B4 lane, now counted native by the schedule: the thunks of
`display_list_traverse` and `dl_relocate` gather a registered window of the list), `race_car_object_hit_test` and `car_visuals_update` (rewritten; `Target.pos / radius`,
`ObjNode`, `ObjPool` added to the model).

**How it was verified (measured).** Calls recorded on a reference tree (22 sessions); `display_list_traverse` has no session call and `car_visuals_hide`, `dl_relocate`,
`race_car_object_hit_test`, `car_visuals_update` got targeted seeds (`tools/native/targeted/r3_B8_*.py`, result recorded by the unconverted port). Then `diffcheck` with
`--perturb 24`, and `--mutate --per 12 --archive`.

| function | cases passed (recorded + perturbed + targeted) | left out (`tools/native/evidence/r3-B8-skipped-cases.tsv`) | mutants killed |
|---|---:|---|---|
| `car_part_slots_init` | 195 | 23: car index outside its table | 6 of 6 |
| `car_parts_color_set` | 775 | 202: car index or node id outside its table | 2 of 2 (1 equivalent) |
| `car_slots_clear` | 100 | none | 1 of 1 |
| `car_visuals_hide` | 335 | none | 4 of 4 |
| `display_list_traverse` | 1,120 (0 recorded: no session call) | none | 12 of 12 |
| `dl_relocate` | 819 | none | 9 of 12 = 75% by the tool; the 3 survivors are listed in `equivalent_manual.tsv` (op 5 in `op < 5`; the saved 0xE1 address read only by an opcode 4 that the original faults on) |
| `dl_tri_winding_flip` | 337 | none | 3 of 3 |
| `race_car_object_hit_test` | 1,324 | 153: car, tree-node or pool index outside its table | 12 of 12 |
| `car_visuals_update` | 4,172 | none | 10 of 12 = 83% |

`car_visuals_update` links `mat3_copy`, `mat3_rotate_x`, `scene_node_pose_set` for the direct branch of `NAT_CALL` (`--extra` of those files).
Shared files touched (additive): `tools/native/heap_types.spec` and the regenerated `game/native/types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md`
(`Target.pos`, `Target.radius`, `ObjNode`, `ObjPool`); `tools/native/converted.tsv` rows of the batch.
## Round 3, batch B9 (branch `native/r3-B9`)

Nine functions: `snd_cmd_music_fade_handle`, `video_options_exit`, `video_options_screen` (render), `ghost_entries_drop`, `pak_block_checksum`, `pak_notes_close_all`,
`profile_controls_default`, `records_merge_player`, `stats_totals_accumulate` (save). Four of them (`pak_block_checksum`, `profile_controls_default`, `records_merge_player`,
`stats_totals_accumulate`) were already native from rounds 1 and 2 (windows and typed record shapes) and showed as `todo` only because the file did not include `native/types.h`, the
schedule's marker; they include it now and were re-verified. The other five were converted here:

- `snd_cmd_music_fade_handle`: the node is a `heap_800A4CB8_1536` (the free list's tail word is an N64 address in the model, `nat_map_host`); the thunk makes the tail node an object.
- `video_options_exit`, `video_options_screen`: the screen state is `video_options` (its flags at +0x1B8, +0x1BB[1], +0x1C0 keep the generator's placeholder names), `video_nodes[12]`,
  `options.screen_x_offset / screen_y_offset`, `pads[]`, `unk_80156998[]`, `repeat[]`, `p1_cur_words[]`; the word at 0x8011AD68 is `video_options.title_box` (a first attempt
  to extend `unk_8011AD60` was dropped by the generator: the bytes belong to `video_options`). The current-player index is `NAT_AT`-checked.
- `ghost_entries_drop`: the ghost and pending lists are `GhostRefA` / `GhostRefB` link records (as `ghost_ref_replace`); the list headers 0x8012E6D8 and 0x80152020 stay literal list
  addresses for the callee `list_remove`, as `voice_request_post` does for its lists; `players[i].handle_48` is compared with `nat_map_n64(node)`.
- `pak_notes_close_all`: `PakNote.func` (+8, the completion callback, a code address called through the registry: its only target is `ghost_entries_drop`, `nat_dispatch.h`
  `NatPakNoteFn`) is the one model change (`tools/native/heap_types.spec`; the generated `types.h`, `native_layout.*` and `native_model.md` regenerated). The word at 0x8014607C was the
  placeholder root `unk_8014607C`; it is now `pak_notes[63].func` (no source used it).

**Measured** (recorded on a reference tree of `main` plus the `PP_CALLREC` files, 22 sessions; `diffcheck` with the generated state module, `--perturb 24`, `--mutate --per 12 --archive`):
all nine pass every case inside the domain, 4,962 cases in all (196, 90, 1,594, 301, 16, 2,427, 81, 86, 171). Seeds of `tools/native/targeted/r3_B9/` (entry words and callee log,
the reference records the result): `video_options_exit` 30 of 30 and `ghost_entries_drop` 72 of 72 (no session calls either), `pak_notes_close_all` 48 of 48 (sessions: 2 cases),
`video_options_screen` 362 of 405 (sessions: 11 cases), `records_merge_player` 66 of 68 (equal saved and table times), `stats_totals_accumulate` 16 of 16.
174 perturbed cases are left out (`tools/native/evidence/r3-B9-skips.tsv`), all one class: an index word perturbed outside its table (`pak_notes_close_all` port index outside the four lists,
`ghost_entries_drop` `num_humans` above the four players, `video_options_screen` current player outside the pad tables), a `native array index out of range` fault where the original read the
neighbouring words.
Mutation: 100% for eight functions; `stats_totals_accumulate` 10 of 12 = 83% (the two survivors are `<` to `<=` on a maximum, where equal values assign the value already there; entered in
`equivalent_manual.tsv`). All nine keep V3. The native sources of the four re-verified functions carry new `src_sha` entries.
## Round 3, U1-platform-handports (branch `native/r3-U1-platform-handports`, from `native/loop`)

The assignment is 21 ROM-only `convert` callees, 42 owned units and the platform check. This task did not finish it: 16 functions are converted and verified (6 callees, 10 units; pak_error_box is the 17th file), everything below the
tables is open work. Recorded on a reference tree (the merge base `c6757b7a` with the `PP_CALLREC` files of `native/loop`; the reference copies of `pak_dirty_mark`, `pak_dirty_next` and `pak_note_flush`
were split out of `fe10_ptpak.c` into their own files so that `--perturb` can link them as inline callees): 48 of the 63 functions of the assignment have recorded calls in the 22 sessions (67 MB,
not kept); `pak_dirty_mark`, `pak_dirty_next`, `pak_note_flush` and `pak_note_flush_locked` are each called in one session only.

### Converted (diffcheck on a clean build directory, perturbation 24, mutation V3, all `PASS`)

| function | ROM | file | cases (recorded + seeds / with perturbation) | mutation |
|---|---|---|---|---|
| `pak_dirty_mark` (callee) | 0x800A1DD4 | `game/save/pak_dirty_mark.c` | 2 / 43 | 7 of 8 = 88% |
| `pak_dirty_next` (helper of the flush, not in the assignment) | 0x800A1C6C | `game/save/pak_dirty_next.c` | 2 / 40 (4 skipped) | 8 of 8 |
| `pak_note_flush` (callee) | 0x800A1F18 | `game/save/pak_note_flush.c` | 33 (1 recorded + 32 seeds) / 350 (7 skipped) | 8 of 8 |
| `pak_note_flush_locked` (callee) | 0x800A2378 | `game/save/pak_note_flush_locked.c` | 11 (1 + 18 seeds, 8 duplicates) / 83 (9 skipped) | 1 of 1 |
| `pak_note_mark_dirty` | 0x800A2504 | `game/save/pak_note_mark_dirty.c` | 8 / 76 | 1 of 1 |
| `pak_port_flush` | 0x800A21A4 | `game/save/pak_port_flush.c` | 14 (3 + 11 seeds) / 102 (14 skipped) | 4 of 4 |
| `profile_mode_set` | 0x800CDA90 | `game/objects/profile_mode_set.c` | 8 / 72 | 1 of 1 |
| `profile_car_set` | 0x800CCA04 | `game/save/profile_car_set.c` | 7 / 87 | 2 of 2 |
| `profile_view_set` | 0x800CC8C8 | `game/save/profile_view_set.c` | 7 / 87 | 3 of 3 |
| `profile_track_set` | 0x800CDAE0 | `game/save/profile_track_set.c` | 38 (7 + 31 seeds) / 115 | 4 of 4 |
| `profile_ctrl_config_set` | 0x800CCE5C | `game/save/profile_ctrl_config_set.c` | 6 seeds (no session calls it) / 6 | 3 of 3 |
| `profile_load` | 0x800CCEFC | `game/save/profile_load.c` | 3 / 3 | 1 of 1 |
| `profile_progress_erase` | 0x800CD544 | `game/frontend/profile_progress_erase.c` | 7 seeds (no session calls it) / 7 | 5 of 5 |

- The seeds are `tools/native/targeted/r3_u1_*.py` (entry words and the callee log only; the reference records the result, `seed_cases.py`). Skipped perturbed cases (`tools/native/evidence/r3-U1-skips.tsv`, one
  row per hash with the reason; the file also keeps the hashes of superseded perturbation runs): every one is a variant whose note record names a port (+16) or a file entry (+17) outside the 4 ports / 16 entries;
  the original indexes past the port table, native code faults on `NAT_AT`.
- Mutation survivor: `pak_dirty_mark`, `last < first` to `<=` (a one-block range is not in a recorded or perturbed case).
- Where a converted callee makes registry calls of its own (`pak_note_flush`: write-back, `osPfsReadWriteFile`, `pak_err_map`, lock queue, error callback), its callers `pak_note_flush_locked`,
  `pak_port_flush` call it through the registry macro with `nat_map_n64(handle)` until the switch: a direct call (`dc-inline`) would put those calls into the caller's replay log, which records only what the
  caller itself calls. Callees without registry calls of their own (`pak_dirty_mark`, `pak_dirty_next`, `pak_note_mark_dirty`, `pak_port_dirty_refresh`, `pak_block_checksum`, `profile_mode_set`) are called directly (`dc-inline`).
- Model (heap_types.spec, `gen_native.py` rerun): `PakNote.length` (+64), `paks[].file_bitmap` (+136 of the file entry), `ProfileBlock` (2064 bytes: control config +56 / +60, mode +71, the four mode groups with
  their checksum words, the six progress regions +140 ... +1780), `ProfileSlot` (note handle +8, name +20, control config +33). `ser_test` 4 random images 0 bad bytes (`core_tests.sh`, platform_test 695,536 checks, 0 failed).
  The first member of a heap record has the address of the record: `&p->ctrl_sum` is `nat_map_n64(p)`, so `profile_ctrl_config_set` takes the dirty address as `nat_map_n64(p) + 56`.
- Harness: `diffcheck` builds are keyed by source files only: after the `types.h` change every build directory was deleted and the 13 functions re-run from scratch (earlier results were discarded).
  `tools/refactor/gram.py` named both scratch roots `build-scratch-game` (the base and head builds overwrote each other); the build directory now carries the root's name.
- Removed from the unconverted hand ports: `pak_dirty_mark_port`, `pak_dirty_next_port`, `track_data_decompress_port`, `maxpath_zero_controls` (`fe10_ptpak.c`), `pak_dirty_mark`, `pak_dirty_next` and their cases in
  `game/modes/pak.c`, `pak.h`, `test_modes.c` (that test compared them with the ROM; the native versions have diffcheck instead). The hand-port registrations point at the native entries
  (`playthru_adapters.mk` lists the new files).

Second session (continued from the commit above), converted the same way (`tools/native/targeted/r3_u1_pak_note_delete.py`, `r3_u1_pak_note_load.py`, `r3_u1_pak_error_box.py`; no session calls any of the three, so every case is a
seed whose result the reference recorded; scratch reference tree with `pak_error_box` split out of `fe10_ptpak.c` into its own file so `--perturb` can link it):

| function | ROM | file | cases (seeds / with perturbation) | mutation |
|---|---|---|---|---|
| `pak_note_delete` (unit) | 0x800A2680 | `game/save/pak_note_delete.c` | 16 / 115 | 8 of 8 = 100% |
| `pak_note_load` (unit) | 0x800A2990 | `game/save/pak_note_load.c` | 20 / 201 | 7 of 8 = 88% (`retry + 4` argument address survives) |
| `pak_error_box` (callee: the error callback of the pak spine) | 0x800DE20C | `game/frontend/pak_error_box.c` | 12 / 156 | 8 of 8 = 100% |

- Model: `PakNote.done` (+8, the completion callback address), `paks[].file_game` (+144 of the file entry) and `paks[].file_company` (+148). `ser_test` 4 random images 0 bad bytes, `platform_test` 695,536 checks 0 failed
  (`core_tests.sh`). The thunks of `pak_note_delete` / `pak_note_load` use `nat_ptr` (pool handles), not `nat_obj_at`, which would make a second object for a handle that is already a member of the pool.
- `pak_error_box` was the body of `save_settings_port` in `fe10_ptpak.c` (removed there; the hand-port tables and `playthru_adapters.mk` point at the new file). Its frame cells (0x98 bytes) hold the six fog arrays that
  `view_fog_get` fills and the done byte `prompt_box_update` sets; it also writes the caller's three argument slots (frame +0x98, +0xA0, +0xA4) because the replay compares them.
- `gram.py --native-head` on the 22 sessions after the model change (base = merge base `game/`, head = the same with this tree's `game/native/`): 22 of 22 sessions identical in every field, 140,876 fields, 988 s wall.
- `schedule.md` after both sessions: 261 units to convert (was 272 at the start of the round), 65 convertible, 196 blocked; 896 native. `converted.tsv`: 16 rows of lane `r3-U1`.

### What remains of the assignment (not done)

- 17 rows of `callee_interfaces.tsv` at `convert` (0x800B4360 and 0x800BE9E8: the variadic text routines `rdl_sprintf_wrapper` / `rdl_text_printf` of `game/render/rdl_hud.c`, which read their arguments from the ROM
  caller's slots by the format string; `crash_effect_spawn` 5,544 bytes; `viewport_setup` (host function without a registry entry); `trk_scenery_cull`; `pak_ghost_entry_add`; `pak_ghost_save`; `road`;
  `race_branch_remap` (+ `race_branch_map`: needs a typed model of the 16-byte road branch records, now the opaque `RoadBranchTable.b[30656]`); `rf_car_surface_layers`; `ai_drive`;
  `highscore_name_entry_draw`; five battle overlay functions), `pak_note_check_repair` (hand port) and the 29 owned units whose reason in `schedule.tsv` is one of those callees or a pointer / opaque reason.
  `profile_load_or_init` needs `profile_init` (not converted; it reads ROM tables at 0x8011103C ... 0x801113E0 that no native constant holds).
- The platform check and the `keep` rows (items 3 and 4 of the goal) are as stated above and were not re-run beyond `platform_test`.

### Tables

- `callee_interfaces.tsv`: rows at disposition `convert` 21 to 17 (`pak_dirty_mark`, `pak_note_flush`, `pak_note_flush_locked` are `native`; `pak_note_check_repair` 0x800C7818 left the table because its only caller in
  a unit still to convert (`profile_load`) is converted, **but it is still an unconverted ROM-only hand port that `profile_load` calls through the registry**). The table does not say 0 `convert` rows.
- `schedule.md`: 263 units to convert (was 272), 65 convertible, 198 blocked; 893 native.
- `converted.tsv`: 9 rows (lane `r3-U1`).

### Platform check (os_shim.c against nat_platform.c)

All 11 functions have a body in `game/native/nat_platform.c` (no stub): `osCreateThread` 16 lines, `osStartThread` 16, `osStopThread` 12, `osMotorInit` 10, `__osMotorAccess` 10, `osContInit` 15,
`osPfsInitPak` 24, `osPfsFileState` 16, `osPfsFreeBlocks` 8, `osPfsDeleteFile` 18, `osPfsReadWriteFile` 26; each is declared in `nat_platform.h` and referenced by `platform_test.c` (2 to 16 references).
`game/core/os_shim.c` has none of the thread, motor and pak functions (it only has the message queues), so the reference of those paths is the independent model inside `platform_test.c`.
`osPiStartDma` has no declaration and no body in `nat_platform.h` / `nat_platform.c` (it appears in a comment): removed, it vanishes into the loaders. `osViClock` is the variable `nat_vi_clock` (defined with its
default 48681812 and used by `osAiSetFrequency`). `platform_test`: 695,536 checks, 0 failed (unchanged: no path was found without a check).

### The two `keep` rows

`pp_interp` and `pp_Hidden` are no longer rows of `callee_interfaces.tsv` (no unit still to convert calls them) and `callee_interfaces.py` keeps both entries as "no ROM code in the end state". Remaining callers
(`callgraph.py` rerun on this tree): `pp_interp` none (its caller `enginetorque` is converted and `interp` is a static function of `physics/enginetorque.c`); `pp_Hidden`: `pp_AnimateDot` (2 sites) and
`pp_AnimateTraffic` (5 sites), both converted, and `Hidden` is a static function of each of the two files (and of `boot/blit_hide_callback.c`).
## Round 3, U2-types-model (branch `native/r3-U2-types-model`)

Entry `U2-types-model` of `tools/native/rounds/round3.json` (18 units). Measured on this branch; evidence of each function is in its file header, `tools/port/data/mutation/*.json`
(`via: native-diffcheck`), `tools/native/targeted/r3_*` (seeds, skip rows in `r3_u2_skips.tsv` with a reason per group) and `tools/native/design_decisions.tsv`.

**Converted (14 of 18):** `hwInitSamplePlayback`, `synth_mcmd_start_sample`, `macHandle` (first session), `vsprintf`, `modf`, `__ecvt_internal`, `__round_helper`, `hw_codebook_fetch`,
`hw_sample_cache_resolve`, `res_slot_fixup`, `res_load`, `track_coin_mark_collected`, `controls_map_apply`, `audio_init`. All 14 are `native` in `schedule.tsv`.

| function | evidence | mutation (V3, `--per 12`) |
|---|---|---|
| `hwInitSamplePlayback`, `synth_mcmd_start_sample`, `macHandle` | recorded + perturbed 24 (1,540 / 589 / 1,275 cases) | first session's archive |
| `vsprintf`, `modf`, `__ecvt_internal`, `__round_helper` | no session calls them: `targeted/r3_vsprintf_diff.sh`, 1,500,000 random comparisons (formats with every flag, width, precision, `*`, length, conversion and invalid ones; doubles of every magnitude, Inf, NaN, strings, `%n`; digit strings) against the unconverted file, 0 differ | 15/15, 8/8, 16/16, 12/12 (`r3_vsprintf_mutate.py`; 5 mutants equivalent by analysis, listed in the script) |
| `hw_codebook_fetch` | 92 recorded + 24 perturbed, 680 cases | 8/8 |
| `hw_sample_cache_resolve` | 109 recorded + 24 perturbed, 1,688 cases | 12/12 |
| `res_slot_fixup` | 22 recorded + 24 perturbed, 231 cases (10 slot-71 variants skipped) | 10/11 (91%) |
| `res_load` | 25 recorded + 24 perturbed, 126 cases | 5/6 (83%) |
| `track_coin_mark_collected` | no session: 166 seeds (`r3_track_coin_mark_collected.py`), perturbed 24, 1,537 cases | 12/12 |
| `controls_map_apply` | 3 recorded + 52 seeds (`r3_controls_map_apply.py`), perturbed 24, 772 cases | 6/6 |
| `audio_init` | no session: 9 seeds of 17 (`r3_audio_init.py`; the seeds that make the initialised byte change in the start-up branch and the ones with more than one idle poll are not recorded by the reference), perturbed 24, 20 cases | 10/10 |

How the functions are written. The libc group takes byte pointers and an argument area (`NatVa`: the big-endian stack words the caller laid out, doubles on an 8-byte
boundary); the ROM's frame buffers are locals and its data-segment constants (digit strings, Inf, NaN, `(null)`, the two rounding constants 0.01 and 0.0001, read from a RAM dump) are compiled in.
`hw_codebook_fetch` / `hw_sample_cache_resolve` keep the faithful port: the cache nodes and list heads are typed pointers (`active` and `freel` were `void *` and are typed now), the PI request
list is `recs[nrec]` (the harness thunk hands the function a host window of the entries it can reach, `game/native/nat_pireq.h`), the data-cache hint is the recorded call under the harness and
no call in the end state, and the `id` / tag / ROM-base words are SampleSource words that are only compared and added to (`design_decisions.tsv` rows now say `converted`; the "decided"
copy-from-bank form with no request stays a change for the updated version). `res_slot_fixup` / `res_load` do on the resource words what the original did (the relocation is the
addition the file format asks for, `nat_word_get / put`), the callees are the recorded calls (`NAT_CALL`); the end state of `res_load` reads the resource through the new resource store
(`nat_res_fill`, `game/native/nat_res_fill.c`: copy, LZSS or DEFLATE of the extracted file, by the method of the game's table). `track_coin_mark_collected` writes the loader's `NlProfile`
through the chain of `profile_types.h` (`nat_profile_rw.h`: the thunk parses the profile out of the state, flushes it before the replayed `profile_coins_commit` and at the end).
`controls_map_apply` and `audio_init` call `profile_ctrl_config_set`, `voices_init`, the sound API and the platform objects through registry calls on the addresses of typed model objects
(`ctrl_config` rows are now `s8 values[10]`; the queue and the two thread records are model roots), the way the converted `profile_ctrl_config_set` calls `memcmp`: those callees convert
in U1, U3 and U4 and their registry thunks take the addresses.

**Model:** `ptrglobal active / freel`; `extend ctrl_config` (`values`, which also settles `ctrl_config[4]`: the fifth row overlapped `blast_effects`); `AudioPieces` (nat_audio_types.h);
`shape_check.py` counts `Vec3` / `Mat4` as concrete structs (EXACT, `sizeof` asserted): 17 EXACT, 4 INTERIOR, 11 MISSING, 10 NOSTORE (was 10 / 4 / 11 / 10 and 7 GENERIC).
`core_tests.sh`: ser_test, nested_test, tree_test, heap_test, platform_test (695,536 checks), codec_check, sample_test pass. `lang_init`, `lang_update`, `lang_text_parse` PASS with
`--perturb 24`, `lang_res_swap` on its recorded case; the users of the retyped `active` / `freel` / `recs` (`hw_codebook_cache_age / init`, `hw_sample_cache_take_line`,
`hw_dma_list_reset / start`, `hw_dma_init`, `hw_sample_cache_init`) PASS.

**Not done, with the reason:**

- `hw_voice_build_sfd`: its command (80 bytes) and block (2,576 bytes with the command counter) have no spec struct in this branch, and U3 defines `AudioBlock` in its own branch for the same
  bytes (its `hw_subframe_build` calls this unit); the unit also stores the data-cache result in a word of `hw` that has no member (0x80038034) and calls `f64_trunc_u32` (ROM-only).
- `prompt_box_update` (339 lines, frame of 1,768 bytes, 13 callees including U4's `prompt_box_text_draw`, `menu_assets` / language string tables as loader data).
- `circuit_session_rebuild`: the racer record array at 0x80154450 (76 bytes), the 5-byte schedule rows at 0x801543D8, the counts at 0x80154FD0, the skill tables at 0x801117C4 / 0x80111794 /
  0x801117A4 and the profile chain have no members; one recorded call only.
- `car_models_quads_create`: `CarData` has no members for its three 24-byte records at +512 (the quad records), the colour word at 0x8011AD8C lies inside `unk_8011AD60` with no member, and
  `prim_alloc` takes N64 addresses of a frame-local colour record and the corner table.
- Pointer words: `pointer_untyped.tsv` keeps one `*` row, `models.obj` (its pointee is a transform whose owner type differs: the pool, an effect object, a car part; typing it as one of them
  puts `pos` at the wrong native member for the others); `text.bank`, `text.glyphs` and `arr_80150E68[5]` are still `u32` words that converted code reads through the address map
  (`nat_font.h`, `font_char_width`, the `text_*` functions): their pointees are `NlFontMetrics` / its glyph array and a `Slot136` run, and retyping them changes eight converted users.
- Shapes: 25 rows are not EXACT (11 MISSING: `Car` +908 / +12 / +1214 / +4 / +24, `ghost_t` +0 / +41744, `seq`, `snd_priority_tree`; 4 INTERIOR: `ghost_t` +220 / +224, `Car` +1868 / +4; 10
  NOSTORE: loader arrays and `rec13`, `LangStrings`, `HandleTable`, `List`, skid-mark records). Each needs a nested struct or members in a record that belongs to the owner of the function
  that uses the shape.
- Gates after the last model change: `gram.py --native-head` (head = the merge base's `game/` with this tree's `game/native/`): 22 of 22 sessions identical in every field, 140,876 fields, 1,020 s wall at `-j 2`; `core_tests.sh` as above.
## Round 3, U5-pointers-physics-render-inflate (branch `native/r3-U5-pointers-physics-render-inflate`)

Assignment: physics, camera, render, cars, ai, inflate and runtime shims (39 units). **Converted and verified: 21 of the 39** (all `native` in `schedule.tsv`, lane `r3-U5-pointers-physics-render-inflate` in `converted.tsv`): 17 of the 18 units of `game/inflate`
(every one but `deflate_mem`: `_tr_init`, `_tr_tally`, `bi_windup`, `compress_block`, `fill_window`, `flush_pending`, `gen_bitlen`, `gen_codes`, `init_block`, `longest_match`,
`pqdownheap`, `scan_tree`, `send_tree`, `_tr_stored_block`, `build_tree`, `_tr_flush_block`, `deflate_slow`) and four camera / car / render units (`model_record_f10_get`,
`init_camera_on_track`, `car_orient_on_path`, `car_place_on_path`).

| function | cases (targeted seeds + recorded + perturbed, passing / left out) | mutation (`--per 12`) |
|---|---:|---|
| `_tr_flush_block` | 288 seeds + 3033 perturbed, 3105 / 216 | 9/11 (82%) |
| `_tr_init` | 18 seeds + 216 perturbed, 234 / 0 | no mutable site |
| `_tr_stored_block` | 336 seeds + 3744 perturbed, 4080 / 0 | 6/6 (100%) |
| `_tr_tally` | 684 seeds + 7524 perturbed, 7578 / 113 | 11/12 (92%) |
| `bi_windup` | 420 seeds + 4400 perturbed, 4161 / 290 | 2/2 (100%) |
| `build_tree` | 108 seeds + 1271 perturbed, 1369 / 10 | 9/9 (100%) |
| `car_orient_on_path` | 42 seeds + 309 perturbed, 301 / 44 | 12/12 (100%) |
| `car_place_on_path` | 384 seeds + 2152 perturbed, 2050 / 0 | 12/12 (100%) |
| `compress_block` | 360 seeds + 3858 perturbed, 4090 / 103 | 11/11 (100%) |
| `deflate_slow` | 328 seeds + 1663 perturbed, 1925 / 64 | 10/11 (91%) |
| `fill_window` | 168 seeds + 1831 perturbed, 1967 / 21 | 9/10 (90%) |
| `flush_pending` | 120 seeds + 1015 perturbed, 1067 / 14 | 4/4 (100%) |
| `gen_bitlen` | 96 seeds + 1079 perturbed, 980 / 194 | 12/12 (100%) |
| `gen_codes` | 189 seeds + 2192 perturbed, 2204 / 99 | 5/5 (100%) |
| `init_block` | 12 seeds + 144 perturbed, 156 / 0 | 3/3 (100%) |
| `init_camera_on_track` | 147 seeds + 1129 perturbed, 1238 / 34 | 10/12 (83%) |
| `longest_match` | 1556 seeds + 18451 perturbed, 19320 / 201 | 10/10 (100%) |
| `model_record_f10_get` | 108 seeds + 1221 perturbed, 771 / 64 | 1/2 (50%) |
| `pqdownheap` | 102 seeds + 1191 perturbed, 859 / 33 | 3/3 (100%) |
| `scan_tree` | 174 seeds + 2014 perturbed, 1809 / 280 | 12/12 (100%) |
| `send_tree` | 375 seeds + 4263 perturbed, 4428 / 31 | 12/12 (100%) |

**Mutation.** Every row is at or above the V3 bar of 80% except `model_record_f10_get` (1 of 2): the survivor is `idx >= lang.unk_0_0` to `>`, which differs only for an id equal to the list count, where the original returns before it reads the table, so no case can hold the table words the mutant would read (the recorded and the targeted cases pass; the mutant is unreachable by the harness, not an untested branch). The survivors of the other rows are single mutants, not argued equivalent: `_tr_tally` `dcode < D_CODES` to `<=` (reads `dyn_dtree[30].freq`, which no case makes non-zero), `fill_window` and `deflate_slow` `lookahead < MIN_LOOKAHEAD` to `<=` (no case holds a lookahead of exactly 262 at that test), `_tr_flush_block` two `+` to `-` in `opt_lenb = (opt_len + 3 + 7) >> 3` (a 4-bit change that no case turns into a different block type), `init_camera_on_track` two mutants of the height `pos[1]` of the random placement (the callee log only holds the address of that vector, so its value is not observed). Boundary seeds for these were not added in this attempt. `_tr_init` has no mutable site (its code is calls and stores).

**How they are verified.** `tools/native/diffcheck` with the generated state module, perturbation 12, the recorded cases of the 22 sessions
where a session calls the unit (`model_record_f10_get`, `init_camera_on_track`, `car_orient_on_path`, `car_place_on_path`), and for every unit no session calls (all of
`game/inflate`) targeted seeds whose result is the reference's (`tools/native/targeted/u5r3/*.py`: `dfl.py` / `dfl2.py` are the shared builders of an `internal_state`, the static
trees and a Huffman heap as `build_tree` leaves it, the state `deflate_mem` hands `deflate_slow`; the seeds of `flush_pending` and `init_camera_on_track` / `car_orient_on_path` /
`car_place_on_path` declare the callee log, with floats as the IEEE bits). The reference is the merge base's unconverted port (`ref/game` of the build recipe). Cases left out by hash are in
`tools/native/targeted/r3_u5_skips.tsv` with the reason of each group, and every group is a perturbed variant outside the domain:

- `fault`: a pointer word perturbed into a non-pointer, or a length beyond the buffers: the original reads through it as a raw address, the native state has no object there (the replay faults);
- `oob` / `len15` / `bits` / `negmax` / `treeidx` / `window`: a perturbed counter, index or code length that lands outside the buffer or array the native code (or the thunk) bounds
  (`pending`, `last_lit`, `strstart`, `cur_match`, `max_code`, a code length above 15 / 16): the original writes or reads the neighbouring words of RDRAM, native code cannot;
- `overlay`: dead bytes of the shared `pending_buf` / `d_buf` / `l_buf` allocation (zlib's overlay): the original leaves the last writer of the shared bytes, the native code keeps the arrays
  apart and the live bytes are equal;
- `uninit_heading` (`car_orient_on_path`): `matrix_heading` leaves its out value unwritten in the recording and the original then reads that stack slot (an uninitialised local).

**Method that unblocks the "callee takes the address of a local" units.** Round 2 listed `init_camera_on_track`, `car_orient_on_path` and `car_place_on_path` as blocked on a callee that
takes the address of a local. `nat_local_addr` (`native/nat_buf.h`) gives a native local a pseudo stack address for the call and the harness applies the callee's recorded writes to it, so the
callee stays a registry call; the route and road tables are typed views the thunk gathers (`RoadPointV`, `RoadView`, `Position16V`, the B6 pattern) and the checkpoint records are read through
`cp_first_point` and the `.node` member (the table `checkpoints[]` starts 12 bytes after the header word `0x80151CE8` that the original names).

**Thunks of the deflate units** (`game/inflate/deflate_thunk.h`). The state `internal_state` is a native record; its `window`, `prev`, `head`, `pending_buf`, `l_buf`, `d_buf` and the stream's
`next_in` / `next_out` are raw heap bytes the model does not type. A thunk binds a host copy of each buffer to its member for the call (`dfl_bind`, halfword arrays `dfl_bind16`), runs the
function and writes back only the bytes or halfwords the call changed (the buffers overlay each other in the game's allocation). Sizes are fixed (the state's own sizes are words a call may
not read and a replay holds as 0). Native code uses the members as ordinary `u8 *` / `u16 *`.

**Harness change** (`tools/native/harness/dc_main.c`): when a targeted seed lists no call of an inline callee (`dc-inline`, here `memcpy` 0x80007C68 in `flush_pending`, `fill_window`,
`deflate_slow`), the reference runs that callee for real instead of failing with "extra call" (a seed cannot know how many `memcpy` calls a whole compression makes).

**Model changes** (`heap_types.spec`, regenerated): `z_stream_s` (28 bytes), `static_tree_desc_s` (20 bytes), the roots `static_desc` (0x8011E9D4, 3), `static_ltree` (0x801249F0, 288),
`static_dtree` (0x80124E70, 30), `arr_80152600` counted 30 (the 23 the sessions touched were too few). Gates: `core_tests.sh` ser_test 4 random images 0 bad bytes (6,531 ranges, one home per
byte), `nested_test`, `tree_test`, `heap_test`, `res_test` (183 resources) ok; `gram.py --native-head` (head = the merge base's `game/` with this branch's `game/native/`, base = the merge base):
**22 of 22 sessions identical in every field, 140,876 fields, 856 s wall**. `make -C game/runtime regcheck` does not link on the mixed tree (undefined `static_ltree` ...: the native
globals are defined by `game/native`, which the runtime library does not carry): deferred to switch, as for the earlier rounds' converted units.

**Not done: 18 of the 39 units.** Each is work not finished in this attempt, not an impossibility; the exact state of each:

- `deflate_mem` (0x800AAE68): allocates the state, window, prev, head and overlay from the game heap (`heap_alloc` registry calls) and frees them through `zcfree`; the converted form needs the
  payload buffers as host objects with the original's leftover bytes exported (the replay compares them), plus seeds that declare five `heap_alloc`, the `memset` and the `heap_free` chain and
  run `_tr_init` / `deflate_slow` directly. Not started. Everything it calls is converted.
- `camera_scene_dir_get`, `camera_scene_trigger_update`, `anim_object_start`, then `surface_push_apply` (calls `camera_scene_dir_get`): the camera records. `camera_list_8013C300[i].camera` is a
  `u32` word to an animated-object record (an interior of the 2,056-byte car-slot array, `ctl` at +108), `ctl` -> `heap_800B2DF8_1536`, scene -> `heap_80097798_1194272`; the generator has one type
  for the 36-byte scene and the 68-byte keys behind it, with different members at the same offsets. Needs `Camera` / `CamCtl` / `CamScene` / `CamKey` in the spec and typed `ptrfield`s.
- `tex_anim_init` (hand-opaque `MBOX_FindTexture_Err(...) + 24` over the texture-animation records), `race_hud_and_hint_update` (`icon_f[i][j]`, `icon_h[i][j]` and `menu_assets.strings` two-base
  tables), `car_anim_slot_init` (`scene_node_matrix_get(hd) + 40`, the `SndSlot` records at `players + 704`) and `car_scene_slots_init` (calls `car_anim_slot_init`): the records behind
  those expressions have no spec struct.
- `gate_path_lengths_compute` (goto-structured, 180 lines): reads and writes the checkpoint header words at +42, +44 and +48 of the 80-byte records (`cp_hdr`, `checkpoints[]` and
  `cp_hdr_80151CE8` are three models over the same bytes and no member names those halfwords).
- `car_wheel_fx_spawn`, `skid_segment_update`, `car_skids_update`, `venue_object_node_activate`, `venue_object_spawn_node`, `model_node_tree_create`, `voices_update`, `render_display_list`
  (1,100 lines): the track / effect-node / voice / display-list records (`track+*`, `ghost+*`, `Car+*` interiors and `rect`) have no spec struct yet; not started.

The remaining step of each is typing, not a blocker outside this task's files.

## Round 3, U6-pointers-objects-race-hud-modes (branch `native/r3-U6-pointers-objects-race-hud-modes`, from `native/loop`)

Assignment: 25 units (objects, race, track, battle, boot, hud, modes). **Converted and verified: 10 of 25** (`converted.tsv`, lane `r3-U6-pointers-objects-race-hud-modes`). `schedule.py`: 262 units to convert (was 272). Recorded on a
reference tree (`main` plus the `PP_CALLREC` files of `native/loop`, 22 sessions): 22 of the 25 functions have calls (`debris_object_update`, `trk_road_tube`, `scene_node_model_draw` have none). Every converted function passes diffcheck over all
recorded cases, the targeted seeds and the perturbed variants (24 per case); the variants that fail by leaving the domain of the function are listed by hash with the reason in `tools/native/evidence/r3-U6-skips.tsv` (3,266 hashes:
`stunt_detect_flip` 1,256 and `stunt_detect_spin` 1,332 variants whose player index is outside the four native records, `code_string_encode` 669 whose stream width reaches past the 32-byte bit buffer, `AnimateSpeed` 6, `init_state_begin` 3).

| function | file | cases | mutation (`--per 12`) |
|---|---|---:|---|
| `stunt_detect_flip` | modes | 8,182 | 11 of 12 = 92% |
| `stunt_detect_spin` | modes | 8,278 | 10 of 12 = 83% |
| `code_string_encode` | modes | 4,253 | 5 of 5 |
| `snd_listener_voice_pools_init` | hud | 1 | 9 of 11 = 82% |
| `AnimateSpeed` | hud | 368 | **7 of 12 = 58%, below the bar**: the five survivors (`+ 0x30` of two digits, `metric != 0`, `f0 < 0`, the speed product) change only the digit buffer, a local that `text_draw` reads from the original's frame; the harness compares no frame word, and `f0 < 0.0` to `<=` is equivalent (negating 0.0). Same harness limit as `target_knockdown_start` (round 2) |
| `circuit_code_build` | save | 1 (one recorded call, perturbation keeps no variant: the callee log changes) | 2 of 2 |
| `init_state_begin` | modes | 480 | 10 of 12 = 83% (survivors: `i < num_humans` to `<=` needs a seed with a handle in the next player slot, and one `mirror_mode >= 2`) |
| `unl_recompute` | modes | 1,742 | 12 of 12 (`r3u6_unl.py`: every threshold of the mileage, stunt-point and battle-point totals at the threshold, one below and one above) |
| `pak_note_block_checksum_update` | objects | 23 | 3 of 3 |
| `player_conditional_check` | race | 25 | 1 of 1 |

**Seeds:** `tools/native/targeted/r3u6_code.py` (`code_string_encode`: 230 seeds, 212 recorded by the reference), `r3u6_stunt.py` (the two detectors: 1,260 and 1,242 seeds, every side of the window, assist and limit tests), `r3u6_unl.py` (75 threshold seeds);
`init_state_begin` takes `dc-vary` variants of the mirror mode word.

**Opaque rows rewritten:** `AnimateSpeed` `LD(g_lang_strs) + (metric ? 0x32C : 0x328)` is `nat_str_entry(lang_text.strs, metric ? 0x32C : 0x328)`; `init_state_begin.c:135 / 137` the option byte run is a switch over the members of
`options` (byte 17 is `unk_80146119`, the model keeps it apart) and the circuit rows `circuit_schedule[race_index]` / `arr_801543D8[race_index]`; `stunt_detect_flip.c:219` and `stunt_detect_spin.c:216` call `nat_stunt_award` (`native/nat_stunt.h`).

**Model, loader and harness changes** (`core_tests.sh`, G-ram below):
- `heap_types.spec`: `global unk_8013C090 f32` (the float `snd_listener_voice_pools_init` stores; `ctrl_config` shrinks to its four rows), `field heap_800C84FC_320 +4 u32 prev` (the link `list_insert_before` writes).
- `tools/loaders/layouts.spec`: `ProfSession` members `b5`, `b7`, `b8`, `b9`, `w12` (`nl_gen.h` regenerated): the circuit session bytes `circuit_code_build` writes into the code stream and `init_state_begin` reads at profile +1785 / +1787.
- `native/profile_types.h`, `native/nat_thunk.h`: the profile views carry the N64 words behind the typed pointers (`ProfileResource.fields_n64`, `ProfileObject.lookup`), and `nat_profile_store` writes a changed profile back (a writer of the profile: `pak_note_block_checksum_update`).
- `native/nat_font.h`: `nat_font_bank` decodes a font the thunk did not register (a font a callee installed during the call: `text_font_set` followed by the refresh) on first use; the eight text functions that use the header were re-recorded and pass (117 unique cases).

**Gates (measured):** `core_tests.sh`: `ser_test` 4 random images, 0 bad bytes, 6,532 ranges, 3,459,416 mapped bytes, one home per byte; `platform_test` 695,536 checks, 0 failed; the other standalone tests pass.
G-ram `--native-head` (head = the merge base's `game/` with this tree's `game/native/`, base = the merge base `c6757b7a`): **22 of 22 sessions identical in every field, 140,876 fields, 730 s**.

**Left (15 units), with the reason of each:**
- `car_sounds_stop`: converted and verified in this session (12 recorded cases, 288 perturbations of which 96 valid, mutation 7 of 7) and then **reverted**. It needs the sound layers as members (`arr_80140420` handle and values of its four 20-byte layers, `arr_80140640`
  values 2 and 3, `layers`, `sfx_enable.ready_all`); every one of those `extend` lines takes bytes from the 1,056-byte block `unk_801403DC` and the generator then drops that block's members (64 to 52, 40 or 9) that converted files read
  (`options_defaults_init` `unk_3D4`, `AnimateDot` `unk_3FC`, `scene_reset` `unk_23C`). The block's members have to be re-homed first (a model decision for the lane that owns `unk_801403DC`).
- `car_engine_sound_update`: the same layer members, and the car sound definition rows at 0x8010FD80 (one struct root whose `u16` members the model holds as `f32` views). `schedule.py` lists it as convertible since `player_conditional_check` is native.
- `trk_surface_probe`, `trk_road_tube`, `world_raycast`: the road segment table behind `g_segs` (132-byte records of the loaded track) has no typed view, and the callees `coll_quad_find`, `trk_polylist_decode`, `trk_poly_test`, `trk_rot01`, `trk_rot12`, `fPathInterp` fill the caller's frame cells. Not started.
- `AnimateTrackMap`: `Blit.info` is an untyped pointer; the texture record it points at (`data` at +24, a 64 by 64 4-bit buffer) has no model entry. Not started.
- `RaceStateMachine_Update`: the level object list is `Target` records of the object pool (members +0 next, +96, +100 are not in the spec), the table at 0x8015418C indexed by the pad is not a model array (`track_801527A4.unk_0_19E8` is its first byte), and 15 callees. Analysed, not converted.
- `race_stats_commit`: writes the stats of the profile (`NlProfile.track` is read-only in the views, the record layout of the global table at 0x80150F88 is not in the model: `samples`, `means`, counts, distance), the `places` table and `players.handle`. Analysed, not converted.
- `car_exhaust_flames_update`: the scene nodes behind `ModelRec.obj` (a `u32` address of a node with the matrix at +0 and the translation at +36) have no record type. Analysed, not converted.
- `object_box_car_collide`: the `object` argument is a record at 0x8014E4F0 .. (not `cars[]`: `rec_Car_1640` is the decompiler's name) with the table index at +101; no model entry. `MovcollBody` / `MovcollRec` of round 2 cover the box records it reads. Analysed, not converted.
- `debris_object_update`, `playgame_state_change` (610 lines), `race_car_reset_check`, `scene_node_model_draw` (1,454 lines), `scene_walk` (1,841 lines): not started.

## Round 3 integration (branch `native/loop`)

The 15 round 3 branches are merged in the order B1 .. B9, U1 .. U6 (one merge commit each, a syntax-only compile of the 889 to 1,064 files that include `native/types.h`
after each merge). Generated files (`types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md`, `shape_check.*`, `ptr_placeholders.h`, the callee, opaque and
pointer tables, schedule) were regenerated from the merged spec and generator, never merged by hand; the mutation archives are merged by function (three functions were
measured by two sides: `player_coin_count` and `track_coin_collected` are re-measured on the merged source, `profile_track_set` keeps U1's measurement of the same source sha).
Two files that two lanes had written but never committed are taken from their worktrees: B5's `results_menu_row_blit_update` (native C, its spec rows and seed spec; the
lane's diffcheck had not finished) and U1's `game/frontend/pak_error_box.c` with its seed spec (the lane's mutation entry names it and its sha matches).

**What the merge changed in the model (each one a few lines of spec):**

- The level-object pool (130 records of 112 bytes at 0x8014D280) was typed by B4, B5, B6 and B8 four ways. One `LevelObject` (B4's `next` +0, B5's `model`, `pos`, `handle`, `state`,
  `ctrl`), one root `level_objects`; B6's link-only root `level_obj_links` is gone (the link is `LevelObject.next`). The two pool headers at 0x80143FC8 (`level_obj_pool`) and
  0x80151AA8 (B4's `small_pool`, B8's `obj_pool`) are `LevelObjPool` and one `ObjPool` over `ObjNode`: the 15 nodes of the battle pool are 15 heap records of 8 bytes (B8's `ObjNode`,
  link and `Target`), not a block with link members; `level_object_pools_init` makes them with `nat_obj_new`. `coin_object_update` follows (`level_obj_pool`).
- `PakNote` +8 is `func` (B9's completion callback); U1's `done` was the same word, `pak_note_delete` follows.
- `ctrl_config` is four rows with `values` (U2); B5's `kind` is the same ten bytes. `AudioLoop` is one 16-byte record (U2's `start` / `length`, U3's size); `hw.sfd_used_ptr` and
  `hw.delay_loop` are typed pointers (U2) next to U3's `AudioBlock` (`hw_frame_begin`, `hw_subframe_build`, `snd_audio_frame` follow).
- `car_tex_index` (U3, 182 bytes from 0x8011157C) covers the byte tables `arr_8011157C`, `car_model_type` (+136) and `car_part9` (+68) that U4's `profile_car_parts_default_set`
  read; the file reads them through it. U3's word at 0x8016137A is the tenth halfword of `arr_80161368` (the table `car_model_tables_init` fills), not a global of its own.
- `ProfileObject.note_n64` (U4) is U6's `lookup` (the note image word at +8). `PlayerRec.handle_48` is a typed pointer (U4): the callers of B4 (`setcamview`, `steady_move_cam`), U6
  (`init_state_begin`, `unl_recompute`, `circuit_code_build`) and B9 (`ghost_entries_drop`) go through `nat_map_n64`. `snd_buffers.listener` / `voice_manager` are typed (U2):
  U6's `snd_listener_voice_pools_init` follows. `audio_options.blit` is a `Blit *` (B4): B1's `audio_options_setup` makes it with `nat_obj_at`.
- U5's `z_stream_s` has the tag of the system zlib's stream: `nat_host.c` and `platform_test.c` include zlib.h under an alias for the tag.

A silent kind of break found by the merge: a pointer compared with a `u32` (`ghost_entries_drop`, `-Wpointer-integer-compare`) and a table that a new global cut short (`arr_80161368`: the
generator shrinks an array over a spec global, and `NAT_AT` then traps where the old code indexed; the layout of `native/loop` against the merged one lists the 11 roots whose count changed
and the 150 that vanished into another one; none of the latter is named by a file that still compiles).

**Production-link programs** (`regcheck`, `prodcheck`, `stubscan`, `shimcheck`): the Makefile's `NATIVE_DEPS` also links `native/nat_res_fill.c`, `native/nat_host.c` and `boot/title_pos_calc.c`
(called directly by B5's two frontend files and by `res_load`); five `INLSIG` lines in `tools/port/data/regcheck_allow.txt` for native signatures (`init_state_begin`,
`unl_recompute`, `circuit_code_build`, `track_coin_mark_collected`, `voice_request_pan_set`). The frontend suite's fe10 oracle (`game/frontend/test_fe10.sh`) links the converted pak files with the
native state and defers its five kinds that run native ports (`maxpath` = `pak_note_flush_locked`, `paktdd` = `pak_note_flush`, `pakdmark`, `pakdnext`, `saveset`: 510 cases) to the switch.

**Gates (measured on the final tree):**

- Syntax-only compile of the 1,064 files that include `native/types.h`: 0 errors; the warning pass (`-Wpointer-to-int-cast -Wint-to-pointer-cast -Wint-conversion -Wincompatible-pointer-types
  -Wfloat-conversion`) shows only B9's `!pad->connected != flag` (the original's precedence, kept).
- `tools/native/core_tests.sh`: `ser_test` on 4 random images, 0 bad bytes, 3,463,648 mapped bytes in 7,115 ranges, one home per byte (every member byte has one native home); `tree_test`, `nested_test`,
  `heap_test` (6 seeds of 600 operations), `res_test` (183 resources, 1,510 map entries), `platform_test` (695,536 checks, 0 failed), `codec_check` (deflate 134/134, lzss 48/48), `sample_test`: pass.
- G-ram `--native-head` (head = the merge base's `game/` with this tree's `game/native/`, `tools/native/integrate/README.md`): 22 of 22 sessions identical in every field, 140,876 fields, 816 s wall.
- `game/run_all.sh` (`GC_BUILD_DIR=/tmp/fsLoop3/ra`, `-j 2`): 14 pass, 0 fail, 9 skip (the six oracle suites and `race` defer to the switch, `ai` has no suite, `track` needs the legacy dumps). The first run
  failed in `frontend` (the fe10 oracle linked `fe10_ptpak.c`, whose table names the converted pak files): fixed as above.
- `make -C game/runtime regcheck`: 0 errors (1,172 registry entries, 240 hand entries; `regcheck.py`: 3,291 pp_call sites, 994 inlined copies, 107 IPA-mapped addresses, 40 allow-listed).
- Host functions without a registry entry: `b9_shim_diff` 253,000 comparisons, 0 failed (`vec3_length`, the `gu*`, `mem*`, `str*`, `modff`, `os*` shims); `r3_vsprintf_diff` 1,500,000 checks, 0 failures
  (`vsprintf`, `modf`, `__ecvt_internal`, `__round_helper`).

**Diffcheck of every converted function (measured; 1,072 functions in the files that differ from `native/core`, `converted.tsv` regenerated by `converted_status.py`, which knows the `native/r3-*` lanes):**
recorded on a reference tree (the merge base `c6757b7a` with the `PP_CALLREC` files of this branch, 22 sessions), the lanes' seed generators re-run on it
(`tools/native/integrate/r3_seeds.sh`: the TEMPLATE specs, the r2u6 entries, the exact seeds of b1 / u2 / u5, the b8 variants, the specs without TEMPLATE, the synth cases), one clean build directory:
**972 PASS (132,766 cases), 99 NOCASES, 1 NOSRC** (`vec3_length`, a host function without a registry entry: `b9_shim_diff`). The 163 functions that round 3 converted ran with perturbation (8 variants of every case), the functions
that the integration edited or re-seeded with 24 (the pak ports and their callers on a reference tree that has the unconverted pak ports in files of their own, `splitref.py`, because the lanes'
`dc-inline` callees need one: 40 to 350 cases each, the numbers of U1's report). The first full run on the merged tree (recorded cases and seeds) failed in one function (`car_model_tables_init`, through the
`arr_80161368` cut) and could not link two (`res_load`: the zlib tag; `profile_init`: a symbol that the driver's index resolved to another file); the perturbed runs then found only variants outside the
domain (below), and the run of the seeds of `unl_recompute` found that the 12-site sample of the integration's first measurement lacked U6's threshold seeds (7/12 without them, 12/12 with).

- Perturbed variants outside a function's domain (3,686 hashes in 29 functions, `tools/native/evidence/r3-integration-skips.tsv`; the lanes' own lists stay): an index outside its native table (the native
  array traps, the original read the neighbouring words), a pointer argument that is no address of the stack or of a native object, a word whose half no member holds. Left out with `--skip`.
- Mutation (V3), re-measured with `--per 12` and archived for the 43 functions whose archived entry no longer matched the merged source or that had no entry for the current cases (`tools/port/data/mutation`):
  `car_model_build` 11/12, `hw_codebook_fetch` 8/8, `hw_frame_begin` 3/3, `hw_subframe_build` 11/12, `snd_audio_frame` 11/12, `macHandle` 10/12, `dataGetKeymap` 2/2, `ghost_entries_drop` 6/6,
  `pak_note_delete` 11/12, `scene_find_by_name` 4/4, `venue_ids_init_and_spawn` 11/12, `player_coin_count` 10/10, `track_coin_collected` 8/8 (4 equivalent), `level_object_pools_init` 4/4,
  `profile_car_parts_default_set` 6/6, `snd_listener_voice_pools_init` 9/11, `init_state_begin` 10/12, `profile_load` 1/1, `pak_note_block_checksum_update` 3/3, `audio_options_setup` 12/12,
  `cam_path_follow` 11/12, `steady_move_cam` 11/12, `setcamview` 10/12, `unl_recompute` 12/12 (with U6's threshold seeds), `circuit_code_build` 2/2, `results_screen_step` 10/12, `coin_object_update` 10/10,
  `results_menu_row_blit_update` 11/12 (33,834 cases), `AnimateDot` 11/12, `ctrl_map_entry_valid` 10/10, `in_any_enable_get` 3/3, `in_stick_dpad_get` 3/3, `pad_init` 1/1, `car_steer_input` 18/22 (82%, all sites),
  `car_pedal_input` 17/22 (77%, all sites: the five survivors are `<` to `<=` on a clamp at 0 and on `brake_min`, and `*` to `+` on a sign test that is never negative), `prompt_box_mark_done` 3/3,
  `prompt_box_mode_clear` 6/6, `options_defaults_init` 4/4, the four `car_spark_update_tire*` 5/5, `scene_reset` and `voiceKill` and `heap_free_locked_tail` (no killable mutant). No entry is stale any more
  (the check: the sha256 of the source against `src_sha`). New in the list below the 80% bar: `synth_mcmd_start_sample` 3/5 (U2), `model_record_f10_get` 1/2 (U5, argued unreachable), `dl_relocate` 9/12
  (B8, three survivors logged as equivalent), `AnimateSpeed` 7/12 (U6, a digit buffer the harness does not compare); `car_pedal_input` was 5/8.
- Seeds added by the integration (`tools/native/targeted/r3_int_*.py`): `prompt_box_mark_done` (528), `prompt_box_mode_clear` (128), `options_defaults_init` (121: the 41 option defaults, the volume and fade calls),
  for the three functions whose archived entries could not be re-measured without a call.
- The 99 NOCASES: 37 musyx units no session calls (`dataInsertKeymap` .. `voiceInitPrioSort`, `hw*`, `inp*`, `seq*`, `sndQuit` ...), 18 host shims (`runtime/shims/gen`: compared by `platform_test`, `b9_shim_diff` and
  `r3_vsprintf_diff` above), the thread mains (`audio_thread_main`, `dma_thread_main`, `rumble_thread_main`, `sound_cmd_thread`: the last through a test registration of its loop body in scratch copies of both
  trees, `r3_B2_sound_cmd.py make_trees`, 3,264 cases on the merged tree, mutation 40/40 by B2), and 41 small units in audio, save, track, memory, physics, frontend, render, objects, camera and others
  (no session reaches them and the repository has no seed generator for them). The lanes' evidence for them is unchanged.

## Round 4, batch B2 (branch `native/r4-B2`, audio and objects)

`car_sounds_stop` and `object_box_car_collide` (entry B2 of `tools/native/rounds/round4.json`, in its order) are native C: typed `Car`, `arr_80140420_t`, `arr_80140640_t`, `layers_t`, `Target`,
`MovcollBody` / `MovcollRec`, real locals, no `PP_FRAME`. Recorded on a reference tree (`c6757b7a` plus the four `PP_CALLREC` files), 22 sessions; `diffcheck` with the generated state module,
`--perturb 24`, mutation `--per 12` / `--per 30` (`"via": "native-diffcheck"`, `native-handports.json`, `wave1.json`). Both functions are called in the sessions (10 and 9 sessions).

| function | recorded | seeds | cases that pass (distinct) | skipped | mutants killed |
|---|---:|---:|---:|---:|---|
| `car_sounds_stop` | 12 distinct | 524 (`targeted/r4_B2_car_sounds_stop.py`: slots 0..5, ready byte, modes 2 / 0 / 1 / 3, every mix of live and empty handles, the impact layers and handles of mode 2) | 2,250 | 38 | 7/7 (100%, 7 executed sites) |
| `object_box_car_collide` | 55 distinct | 517 (`targeted/r4_B2_object_box_car_collide.py`: centre distance exactly at, below and above the radius sum, car not collidable, every corner as the first inside, points on and just outside each of the six limits) | 10,813 | 38 | 24/24 (100%, 24 executed sites, on the 572 recorded and seeded cases) |

Evidence class kept (V3, both at 100%). The recorded sessions of `object_box_car_collide` stop at the radius test; the corner loop is reached only by the seeds. Seed notes:
- A seed's callee answers (`vec3_mul_mat3`, `mat3_mul_vec3` results) are chosen by the author; the reference does not run the callees, so the record it writes carries no words-read for them
  and the harness could not check the corner and offset vectors the function leaves in the frame (the first mutation run left the six arithmetic sites of the corner on 18/24). `targeted/r4_B2_add_in_words.py`
  puts the words the callees would read back into the reference's records; the unconverted port is run on the result first (`diffcheck --cases DIR --tree REF`, 572 of 572 pass, the words are enforced there),
  then the native code. Seeds that differ only in a callee's answer collapse into one case unless an entry word differs: the unused low half of the slot cell tells them apart.
- `dc-direct` in the header of a file that calls its callees through `NAT_CALL` hides the callee calls from the harness (a missing call is not flagged: a function that returned at once passed 572 of 572);
  `object_box_car_collide` has no `dc-direct` line, its diffcheck links the callee files with `--extra` (`car_object_collide.c`, `vec3_mul_mat3.c`, `mat3_mul_vec3.c`, `car_push_apply.c`, `vec3_length.c`).

Skipped perturbed variants (`tools/native/evidence/r4-B2-skips.tsv`, 76 hashes, all outside the domain): a car slot outside the tables (`car_sounds_stop` outside 0..7 at `NAT_AT(sfx_ready, slot)`: 38;
`object_box_car_collide` outside 0..5 at `NAT_AT(cars, slot)`: 38). The audit rows are resolved: `car_sounds_stop` row 64 (OOB overlay aliasing: every table indexed through `NAT_AT`, the mode 2 tables hold the
four local players, a slot of 4 or 5 in mode 2 faults); `object_box_car_collide` rows D01735 (frame -> locals, three vectors), D01502 / D01420 (the stale frame word and the never-written reads: every value read
comes from the image or a local), D00652 (`arr[i]` over `cars` and `movcoll_body(index)`, the index and the table pointer tested first), D00071 (the frame locals handed to the callees are `&local`; under the
harness `NAT_CALL` replays the registry call, with the 40-byte frame of the original at +0 offset, +12 corner, +24 box-frame point).

Model change (additive, `heap_types.spec`; `types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md` regenerated with `gen_native.py`; `shape_check.py` unchanged): `MovcollRec.bodyy` (+16, two floats: the box's upper
and lower y limit), `MovcollRec.radius` (+24), `Target.index` (+101, s8: the slot of the object's moving collision body, read by `object_box_car_collide`; `venue_object_spawn_node` stores it as `Node.index`). Names are proposals.
Shared files touched: `tools/native/heap_types.spec` and the five generated files above, `tools/native/converted.tsv` (two rows), `tools/port/data/mutation/native-handports.json` and `wave1.json` (two entries).
Gates: `make -C game/runtime regcheck` 0 errors (1,172 registry entries, 240 hand entries; regcheck.py 3,291 call sites); `tools/native/core_tests.sh` exit 0 (`platform_test: 695536 checks, 0 failed`,
`codec_check: deflate 134/134, lzss 48/48`) after the model change.

## Round 4, batch B3 (branch `native/r4-B3`: visual_objects_update, results_flow_update)

Converted (2 of 2). Reference tree: `c6757b7a` plus the four `PP_CALLREC` files of `native/loop`, 22 sessions. `visual_objects_update`: 3 recorded cases, `--perturb 24` 11 cases, all pass; mutation 3/3 (100%, the first run 2/3 left `i < 4` to `<= 4`: the list index is now `NAT_AT`). `results_flow_update`: no session calls it, so 162 targeted seeds (`tools/native/targeted/r4_B3_results_flow_update.py`: modes 0 to 6, song, human count, changed unlock table / player, finished flag, race index against its limit, note word, high-score byte; all recorded by the reference) plus `--perturb 24` = 3851 cases, all pass with two left out by hash (`tools/native/evidence/r4-B3-skips.tsv`: perturbed bytes of the word at 0x80154628 that the model keeps no member for, written whole by the declared `circuit_code_pack`); mutation 18/18 (100%, the first run 17/18 left `i < 6` to `<= 6`: `NAT_AT(game_car, i)`).

Design. `visual_objects_update` walks `pak_note_lists[i].head` (PakNoteHandle -> PakNote.next / .enabled); the handler `pak_note_flush_locked` makes registry calls, so `NAT_CALL` replays it under the harness. `results_flow_update`: the sound command is a SndCmdSlot from the directly called `pp_snd_cmd_alloc` (dc-direct); the unlock snapshot is the new model rows `old_unlock_*[4]` and copy / compare are memcpy / memcmp of those rows (dc-inline 0x80007C68, 0x800A1910); the six places for `circuit_code_pack` are a local array (staged into the original's frame words under the harness), its time `game_car[cur].fintime`; sync_entry_register, snd_master_volume_queue, circuit_code_pack, name_entry_init, controller_and_player_input_clear, results_boxes_free are `NAT_CALL` (replay under the harness, direct in the end state). `unl_recompute` and `circuit_code_build` take a `ProfileOwner` view that only thunks build (`nat_profile_owner_view`), and `results_stats_commit_by_mode` / `results_screen_mode_set` are not converted: those four stay registry calls.

Model (`heap_types.spec`, regenerated): `UnlockTrackRow` and roots `old_unlock_tracks`, `old_unlock_cars`, `old_unlock_circuits`, `old_unlock_trans`, `old_unlock_engines`, `old_unlock_tires`, `old_unlock_frames` (4 rows each, replacing the sparse generated `old_tracks`, `old_cars`, `old_trans`, `old_engines`, `unk_801426A1`, `unk_80142ADC`); globals `old_track_flag` (0x801426EC, was `old_tracks[4].track1_0`) and `old_trans_flag` (0x801427A0, was `old_trans[4].unlocked`). Edits outside the batch: `game/modes/init_state_begin.c` and `game/frontend/options_defaults_init.c` use the two flag names (`init_state_begin`: 483 cases with `--perturb 24`, 3 fail with the index-out-of-range faults of its documented out-of-domain class; `options_defaults_init` is not called in any session). Generated: `game/native/types.h`, `native_layout.c`, `tools/native/native_layout.tsv`, `native_model.md`. `tools/native/core_tests.sh` passes; all 1,066 files that include `native/types.h` compile.

## Round 4, batch B6 (branch `native/r4-B6`)

Both functions of the entry are native, in its order: `circuit_code_apply` (race) and `ghost_record_match` (save). Neither is called in the 22 sessions
(`record_calls --fn` on a reference tree, `merge base c6757b7a` plus the four `PP_CALLREC` files: 0 functions recorded), so both run on seeds that the
reference port records (`tools/native/targeted/r4_B6_circuit_code_apply.py` 308 seeds, `r4_B6_ghost_record_match.py` 475 seeds, `seed_cases.py`), then
`--perturb 24` and `--mutate --per 12 --archive`.

| function | cases that pass | left out (`tools/native/evidence/r4-B6-skips.tsv`) | mutants killed | evidence |
|---|---:|---|---|---|
| `circuit_code_apply` | 5,497 (308 seeds, the rest perturbed variants) | 56: 35 with the player index or a limit index outside its table (nat_index fault), 21 where the perturbed frame slot already held the value the callee `code_bits_read` writes (the recorded callee changes no word, the native local starts at 0) | 10/11 = 91% (1 equivalent) | kept (V3) |
| `ghost_record_match` | 2,209 (336 distinct seeds, the rest perturbed variants) | 218: the slot index outside the four-entry tables | 12/12 | kept (V3) |

- `circuit_code_apply`: the nine fields are read through `code_bits_read` into a local byte array of big-endian words (`nat_frame_local`, the frame address the original's slot had), the
  ranking is a local index array, the session record is bytes +1780 of the profile block (`nat_profile_blk.h`). The code string is a window the thunk opens. A table index
  of four or more (the 3-bit limit index) is a fault. `dc-const` in the header adds weights 1..5 (`0x80111770 ..`) to the cases that lack them: a code the bound check rejects never reads
  them, and without them the replay's sum check rejects what a mutant let through (the survivors `<`/`+` of the ranking were 7/9 = 78% before).
- `ghost_record_match`: the list at `0x80152028` is the `pak_note_scan` chain of `PakEntrySlot` / `PakEntry`; the head is declared `GhostRefB*` for the other users of the list and is cast
  to the slot type. The reference is player 0's profile slot, the id and name come from the Controller Pak note behind the entry's note handle. `strncmp` / `strcmp` stay registry calls.

**Shared inputs changed (additive, `tools/native/heap_types.spec`; `types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md` regenerated with `gen_native.py`)**
- `PakEntry`: the placeholder `unk_0` is now `next` (ptr PakEntrySlot), plus `note` +4 (ptr PakNoteHandle), `track` +8, `hhigh` +9, `name` +10 (13 bytes), `ident_a` +24, `ident_b` +28.
- `ProfileSlot`: `w12` +12, `w16` +16. `PakNote`: `name` +18 (14 bytes).
- new `CircuitScoreRow` (12 bytes, six halfwords `h`) and root `circuit_scores` (4 rows at 0x80155148), replacing the generated `arr_80155148` (no source used it).

## Round 4, batch B7 (branch `native/r4-B7`)

`race_stats_commit` (race/race_stats_commit.c, ROM 0x800F56E0) is native (includes `native/types.h`). The profile's track record is the 96 big-endian bytes of the note image
(`pb_at`), read into a `RankWeights`, updated and written back; the session table is `rank_weights[]`; one routine serves both sets (as in `race_stats_commit_mode2`), the second also
shifts the rank-holder bytes (`places[k / 5].slot[k % 5]`) and the handle words (`rank_ids[table].id[k]`). Every array index is bound-checked (`NAT_AT`).

**Measured.** Recorded calls: 3 (2 of 22 sessions: `pt_race_end`, `pt_circuit`); targeted seeds `tools/native/targeted/r4_b7_race_stats_commit.py`: 324 (1, 2, 4 players, tracks 0 / 2 / 5 with the high byte
clear and set, insertion at every position of both five-entry lists, empty and filled lists, places 1 to 3 with the car count 1 to 4, elimination rule, note present or not,
early return, unset handle); `--perturb 24`: 6,860 valid variants of 7,848. `diffcheck` PASS on 7,041 cases. Left out (`tools/native/evidence/r4-B7-skips.tsv`): 123 perturbed variants whose car index byte
is outside 0..5 (the original reads the car record of a car the table does not have; the native table traps). Mutation `--per 24` with perturbation: 7 of 7 killed (V3 kept; archived in
`tools/port/data/mutation/wave1.json`).

Shared files touched (additive): `tools/native/heap_types.spec` and the regenerated `game/native/types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md` (`RankWeights`: `first_count`
+72, `second_count` +74, `third_count` +76, `flag_count` +80, `flag_all_samples_count` +82); `tools/native/converted.tsv` row. `core_tests.sh` passes.

## Round 4, batch B8 (branch `native/r4-B8`)

`profile_load_or_init` is native (`native/types.h`): it takes the `ProfileRef`, tests the note handle of its slot and calls the converted `pp_profile_load` / `pp_profile_init`
directly (the ROM's private copies of profile_load, profile_init and profile_car_parts_default_set make the same registry calls as those files), then releases the note
with `pak_note_delete` through the registry with `nat_map_n64(slot->note)`. `dc-inline: 0x800B466C` (the checksum inside `profile_init`).

**Measured.** No session calls the function (NOCASES). 29 targeted seeds (`tools/native/targeted/r4_B8_profile_load_or_init.py`: data already attached, no data, check pass 0 / 1
combinations, name equal / different, three note pool slots, and four default-profile builds with 13 x 12 part defaults, 21 + 19 x 20 option defaults, 7 modes; the
memset / memcpy effects and the checksum computed on a word model), result recorded by the unconverted port (`seed_cases.py`, reference tree = `native/loop` with the unconverted
`pak_block_checksum`). `diffcheck --perturb 24`: 75 valid variants of 623 tried, 92 cases PASS. `--mutate --per 12 --archive`: 1 of 1 killed (one executed mutable site;
the branches of load and init live in `profile_load.c` / `profile_init.c`, which keep their own evidence). Evidence class kept (V3). `converted.tsv` row added; no shared header touched.

## Round 4, batch B9 (branch `native/r4-B9`)

`playgame_state_change` (modes, wave 2) is native: the state dispatch is an if / else-if chain on `state` (the `goto block_84` reloads of `gstate` kept as `state = gstate`), the
private helper copies (`game_load_overlay`, `overlay_b_load`, `display_enable`, `text_font_tables_refresh`, `res_slot_find`, `res_request`, `snd_master_volume_queue`,
`text_font_set`) are static native functions over `arr_80156D38[64]`, `arr_8002E580[184]`, `pp_ovl_flag_a/b`, `display`, `text` and the loader's font metrics (`nat_font.h`); the ghost
list is `ghost_refs_a` (the original read it as `arr_8012E690[6].z`); the pak note of a player is `players[i].handle_48->object->note` handed to the callee as an N64 address; the
async receive slot is a local (`nat_local_addr`). A resource request with `skip` set and no free slot used an uninitialised register in the original; the native code uses -1 (no caller
passes skip). No model, header or generator change. Shared files touched: `tools/native/converted.tsv` (row), `schedule.tsv` / `schedule.md` (regenerated), `tools/port/data/mutation/wave2-ui.json` (archive entry).

Measured: the sessions call it 220 times but take one state change (0x4000000: only the fog), so 878 seeds (`tools/native/targeted/r4_B9_playgame_state_change.py`: every state bit and
priority pair, humans, pak notes, ghost lists, overlays, resource slots found / made / full, fonts) were made, 712 recorded by the reference. diffcheck with `--perturb 24`: **PASS, 7,102
cases**; 69 perturbed variants left out (`tools/native/evidence/r4-B9-skips.tsv`: an index word outside its native table, a slot data word that is no object address, a font header with the
kerning flag whose glyph-record words have no model member). Mutation `--per 12`: **12 of 12 killed** (25 of 25 sites executed, V3 kept). Lines no case executes: the kerning-row loop
(the written words have no member), the async branch of `res_request` (no caller), the `text_spacing_set` call of `text_font_set(0)` (callers pass 5, 6, 7), the table-full fault.

## Round 4, U1-platform-handports (branch `native/r4-U1-platform-handports`, from `native/loop`)

The assignment is 17 unit files, 7 hand ports (`rdl_sprintf_wrapper` / `rdl_text_printf` 0x800B4360 / 0x800BE9E8, `viewport_setup`, `trk_scenery_cull`, `pak_ghost_entry_add`, `pak_ghost_save`,
`pak_note_check_repair`), the computed call of `pak_poll` and the platform check. Calls were recorded on a reference tree that is the merge base `c6757b7a` with the `PP_CALLREC` files of
`native/loop` (`core.c`, `core.h`, `os_shim.c`, `runtime/Makefile`, `pp_registry.c`, `pp_rt.h`; a reference tree of `native/loop` itself does not link: the runner needs the native loaders), 22 sessions;
24 addresses recorded, 16 have calls (`video_options_title_box_set`, `audio_options_title_box_set`, `options_title_box_place`, `ghost_save_update`, `game_late_init`, `pak_ghost_entry_add`,
`pak_ghost_save` and `pak_note_check_repair` have none). The reference copy of `viewport_setup` is a file of its own in the reference tree (`boot/viewport_setup.c` with `#include "boot_vi.c"`), as the harness has no
registry entry for a port of a built-in table.

### Converted (diffcheck with the generated state module, perturbation 24, mutation V3 with `--per 12 --archive`)

| function | ROM | file | cases (all kinds) | mutation |
|---|---|---|---|---|
| `text_sprintf` (callee) | 0x800B4360 | `game/render/rdl_text_sprintf.c` | 166 | 1 of 1 |
| `text_printf` (callee) | 0x800BE9E8 | `game/render/rdl_text_printf.c` | 228 (14 seeds) | 1 of 1 |
| `viewport_setup` (callee) | 0x80001B44 | `game/boot/viewport_setup.c` | 405 (24 seeds) | 11 of 11 (1 equivalent) |
| `hud_lap_counter_anim` | 0x80107EDC | `game/hud/hud_lap_counter_anim.c` | 130 | 12 of 12 |
| `options_screen_draw` | 0x8010AEAC | `game/frontend/options_screen_draw.c` | 465 (37 seeds) | 11 of 12 = 92% |
| `audio_options_slide_draw` | 0x800FEE04 | `game/frontend/audio_options_slide_draw.c` | 237 (12 seeds) | 11 of 12 = 92% |
| `video_options_names_layout` | 0x800B8650 | `game/objects/video_options_names_layout.c` | 248 (20 seeds) | 11 of 12 = 92% |
| `video_options_title_box_set` | 0x800B574C | `game/audio/video_options_title_box_set.c` | 179 (64 seeds) | 9 of 9 |
| `options_title_box_place` | 0x800DA174 | `game/frontend/options_title_box_place.c` | 173 (64 seeds) | 10 of 10 |
| `audio_options_title_box_set` | 0x800D67C0 | `game/frontend/audio_options_title_box_set.c` | 179 (64 seeds) | 12 of 12 |
| `results_standings_stunt_draw` | 0x80101D84 | `game/frontend/results_standings_stunt_draw.c` | 79 (8 seeds, 4 recorded) | 12 of 12 |
| `battle_round_text_draw` | 0x8010B5D0 | `game/battle/battle_round_text_draw.c` | 113 | 8 of 9 = 89% |

- The text routines take a format and a typed argument list instead of reading the caller's argument slots (`game/render/rdl_text.h`: `RdlArg`, an integer or a pointer, ended by `k == 0`; the thunk reads the
  format to know which word is a `"%s"` pointer). No caller passes a floating point value (the 14 call sites in 12 files pass integers and string addresses), so the ROM routine's double and 64-bit layout has no native
  counterpart. The argument words vsprintf walks are a local array staged into the original's frame words (`NAT_STAGE_U32V`, `nat_stage_u32v` in `nat_stage.h`): the harness compares them with the words the replayed
  vsprintf read (changing one by one fails 52 cases). The two routines are split out of `rdl_hud.c` into files of their own (`render_adapters.mk` lists them; `rdl_hud_vararg_ports()` moved to `render_adapters.c`).
  `callee_interfaces.tsv`: both rows are `native`.
- `viewport_setup` is a boot hand port; the native version is its own file (`boot_adapters.c`, `runtime/Makefile` NATIVE_DEPS and `lib.mk` point at it; `bv_viewport_setup` is gone from `boot_vi.c`, its row
  from `boot/test/oracle_boot.c`). The VI mode table at 0x8002B1B0 and the per-TV-type offset table at 0x8002AFF8 are ROM data of the boot block that no native array holds: they are read with `nat_peek_u32`
  (state words of the model where a session read them). The recorded call is one (TV 1, mode 0, 320 x 220, no mode buffer); the 24 seeds take the 50 Hz branch, other types and modes, both table fields with bits above
  the 10-bit masks and the branch with a mode buffer (viewport_scale with both quotients).
- Seeds: `tools/native/targeted/r4_u1_*.py` (entry words and the callee log the original makes; the reference records the result: `seed_cases.py`). New helpers: `dcc_lib.kid` takes float arguments (`('f', bits)`) and
  read words (`ins`); `inject_in.py` puts the words a callee reads (the upper-cased text `audio_options_slide_draw` draws) into the seeds the reference recorded, and the identity run of the reference
  (`diffcheck --cases DIR --tree REFTREE FUNCTION`, no `--state`) passes them first; `nat_stage.h` gains `NAT_LOAD_BYTES` (a frame buffer starts from the bytes the original's frame held: a callee that writes it in part
  reads the rest back) and `NAT_STAGE_BYTES`. `dc.py`: the mutation step tries each name of a two-name level-table entry (`text_printf / music_tempo_adjust`).
- ROM constants compiled in with `dc-const`: the five limits of `audio_options_slide_draw` (0x80124828 ... 0x80124838) and the 32 words of the lap counter anchors of `hud_lap_counter_anim` (0x80115DA8; the
  values come from the shipped `.data/.rodata` block `Rush2049-Mac/Resources/data/code/gamecode/data_8010FD80.bin`).
- `results_standings_stunt_draw`: the 8 seeds state the box colour words for `inject_in.py` (the identity run of the reference passes them) and `stunt_scores[slot]` / `players[slot]` are indexed with `NAT_AT`: a slot of 4 or more (the original
  read the neighbouring words) is outside the native domain; the 4 recorded calls are the `pt_stunt` session.
- Survivors: `options_screen_draw` `<` to `<=` in the scroll test; `audio_options_slide_draw` `<` to `<=` against the colour threshold (0x80124838 lies inside the skip window of the angle test, so an angle equal to it
  never reaches the colour test: equivalent); `video_options_names_layout` `<` to `<=` in the name-width test (equal width: the second measurement returns the same value); `battle_round_text_draw` the second state test (`st == 8`).
- `pak_poll`: its four computed calls (`st_pak.error_callback`, word 0x80144008, always `pak_error_box` 0x800DE20C) have a static target set (`dispatch_targets.tsv`, `dispatch_units.txt`, rows appended to
  `dispatch_sites.tsv` by hand: `dispatch_sites.py` stops on this tree at `audio/audio_thread_main.c:54`, a line the round 3 edit moved from 53; the integrator regenerates). `schedule.py`: `pak_poll` is convertible.
- Schedule (`unblock.sh` on this branch): 85 units to convert (94 at the start of the round), 16 convertible, 69 blocked, `converted.tsv` has 11 rows of lane `r4-U1`. `callee_interfaces.tsv`: the rows at `convert` for the callees of this
  assignment are `trk_scenery_cull`, `pak_ghost_entry_add`, `pak_ghost_save` (the rest, `crash_effect_spawn`, `road`, `race_branch_remap`, `ai_drive`, `highscore_name_entry_draw`, the five battle overlay functions,
  belong to other tasks).

### Platform layer (checked again, not changed)

All 11 functions of the list have a body in `game/native/nat_platform.c`, a declaration in `nat_platform.h` and references in `platform_test.c` (2 to 16 each; grep, this round); `osPiStartDma` has no declaration and no body (`nat_platform.h` lists it as vanishing: native code
has no cartridge addresses; the loaders read resources); `osViClock` is the variable `nat_vi_clock` (default 48681812, used by `osAiSetFrequency`); `pp_interp` and `pp_Hidden` are no ROM code in the end state
(`interp` is a static function of `physics/enginetorque.c`, `Hidden` a static function of `boot/blit_hide_callback.c`, `hud/AnimateDot.c` and `hud/AnimateTraffic.c`; `grep pp_info_interp\|pp_info_Hidden game/` finds no registry entry).
`tools/native/core_tests.sh` on this tree (no model change in this task): `ser_test` 4 random images, 0 bad bytes; `nested_test`, `tree_test`, `heap_test`, `res_test` (183 resources), `sample_test` ok; `platform_test`
695,536 checks, 0 failed; `codec_check` deflate 134/134 and lzss 48/48 equal.

### What remains of the assignment (not done)

Measured: 12 of the 24 functions and callees of the entry are converted and verified (3 of the 7 hand ports / callees, 9 of the 17 unit files); `pak_poll` is convertible.

- Units not converted: `hud_coin_icons_draw` (the 104-byte coin records at 0x801541A8, two 52-byte icon records per player, are not a model struct: the access trace names them as overlapping `unk_` and
  `track_801527A4` members, so the unit needs a model type first, then `heap_types.spec` / `gen_native.py` and the serializer round trip; the anchor tables 0x80115E28 and 0x80394050 are rodata of two data
  blocks), `AnimateFlag` (a seed generator for its text branch: the decompiled port reads two uninitialised locals, the low halves of `sp+0x84` and `sp+0x80`), `hud_finish_panel_anim` (calls `text_draw_wrapped`, which is not convertible: `schedule.md` reason `escape: text_draw_wrapped`), `ghost_save_update`
  (calls `pak_ghost_save`), `pak_poll` (650 lines of goto-structured generated code over the pak spine; convertible, not started), `game_late_init` (convertible by the schedule now that `viewport_setup` is native, but it stores to `game_car[6].nav_seg_len`: index 6 of `game_car[6]`, one past the modelled array, so a model row for the
  seventh record comes first; no session calls it), `render_view` (needs `trk_scenery_cull` and a record type for the viewport pointer `vp`), `ui_frame_draw` (needs `render_view`).
- Hand ports not converted: `trk_scenery_cull` (the per-track scenery mask tables at 0x8011B898 ... 0x8011E75C, 11 KB of boot-block rodata, have no native array and no loader; a native home for them is a model
  decision), `pak_ghost_entry_add`, `pak_ghost_save`, `pak_note_check_repair` (the ghost note list: records of 0x30 / 0x300 bytes at 0x8013E5D8 / 0x8013C128 and the note object graph have no model type; no session
  calls them, so the work is the model rows, a seed generator and the conversion).
- `platform_test` and `platform_ref.c` were not extended: the existence of a body, a declaration and test references was checked for the 11 functions, the paths were not audited one by one.


## Round 4, U2-types-model (branch `native/r4-U2-types-model`, from `native/loop`)

Entry `U2-types-model` of `tools/native/rounds/round4.json` (4 core units, the SampleSource units, 25 pointer words, 29 shapes). Measured on this branch: recorded on a reference tree (the merge base `c6757b7a` with the
`PP_CALLREC` files of the branch, 22 sessions), the lane's seed generators run on it (`tools/native/targeted/r4_*.py`, entry words only, the reference records the result), one clean build directory per run,
`diffcheck --perturb 24` and mutation V3 (`--per 12 --archive`). The perturbed cases that fault on an index outside a native table or on a check of the function itself are listed with a reason in
`tools/native/targeted/r4_u2_skips.tsv` (`r4_skips_from_log.py` writes the rows from a `diffcheck -v` log and stops at any other kind of failure): 96 + 4 + 21 + 46 + 10 + 10 + 55 rows, all one class (a perturbed
index, count or handle outside the table the original read past).

**Converted (4 of the 4 core units):**

| function | cases | mutation (V3) |
|---|---|---|
| `circuit_session_rebuild` | 3 recorded + 303 seeds (`r4_circuit_session_rebuild.py`: every mode, flag, human count, port, limit, full-game flag, result bits), 7,284 perturbed: 7,482 pass, 96 left out | 10/11 = 91% |
| `hw_voice_build_sfd` | 116 recorded, 2,127 perturbed: 2,107 pass, 4 left out (a word whose half no member holds) | 11/11 = 100% |
| `prompt_box_update` | no session calls it: 3,182 seeds (`r4_prompt_box_update.py`: every mode 0..16, both slots, claim path, poll callback, pad words, state word, tick on both sides of the deadline, language tables; callee log written from the original), perturbed 24: 11,221 pass, 0 left out | 12/12 = 100% (first run 5/11: the survivors were the frame-buffer offsets `fa + N`, which the harness accepts as any stack address; they are one macro now) |
| `car_models_quads_create` | 14 recorded + 578 seeds (`r4_car_models_quads_create.py`: every pattern of cars in game, 0 to 4 humans, kinds, game mode 6, player counts, with the callee log), 8,981 perturbed: 9,415 pass, 21 left out | 10/11 = 91% |

How they are written. `circuit_session_rebuild`: no callee and no emulated frame; the session record is the loader's `NlProfSession` of the player's profile (`session`, with `f6` and `bits` named in
`tools/loaders/layouts.spec`; the chain players[current].handle_48 -> `ProfileOwner` built by the thunk as in `init_state_begin`), the generator `circuit.seed`, the standings rows `gShadowTextureId`
(extended with `races`, `points`, `skill`), the skill rows `skill_rows`, the saved scores `circuit_score_rows`; two order tables of the frame are local arrays; the xor exchanges are swaps; the result scale
`arr_8011176C` is the ROM's table that continues into `circuit_mode` (a result of 6 or 7 reads the first two track counts, as the original did). `hw_voice_build_sfd`: the voice is an `AudioState`, the command an
`AudioCmd` of `AudioBlock` (new spec structs: `AudioCmd` 80 bytes with the gains, phase, rate, two `AudioPieces`, block counts, skips, codebook, output and end positions; the block is a header and `AudioCmd cmd[32]`);
the frame of 0x78 bytes is locals, the goto structure is the two read pieces (A / B and D / C) and the marker (-1 inside the sample, -2 end of a one-shot, else the loop restart offset); the five callees are the recorded
calls under the harness and direct calls of the converted `pp_hw_sample_cache_resolve`, `pp_hw_codebook_fetch`, `pp_hw_env_update`, `pp_hw_voice_advance` (retyped from the heap record to `AudioState`) and the
native `pp_f64_trunc_u32` / `pp_dcache_create_dirty_range` in the end state (`NAT_CALL`); a voice format other than 0 and 3 (the original reads frame words it never wrote) is out of the domain. `hw_subframe_build` follows
the new command struct (`cmd[n].output`, `cmd[0].pieces[0].len[0]`). `car_models_quads_create`: the three 24-byte records of a car are slots 10 to 12 of its `CarSlot` table, the corner table is a root of four
`QuadCorner`, the colours are local words; `prim_alloc` takes `const Vec3 *` and `const u32 *` and calls `poly_record_set` directly (the thunk loads the words, the registry call of the harness gets the caller's
addresses), the two callees `car_model_build` and `car_scene_slots_init` are `NAT_CALL`.
Re-verified after their edits: `prim_alloc` 831 cases (89 recorded, 534 perturbed, 208 seeds `r4_prim_alloc.py`), mutation 5/6 = 83% (was 3/6 on the sessions' cases: the pool-count boundaries need seeds);
`hw_subframe_build` 410 cases, 11/12; `hw_voice_advance` 1,759 cases, 10/12; `hw_sample_cache_resolve`, `hw_codebook_fetch`, `hw_env_update` pass with the skips the earlier lanes recorded.

**lang_\*:** `lang_init` (40 cases), `lang_update` (7), `lang_text_parse` (50), `lang_res_swap` (564) PASS with `--perturb 24` on the final model. `lang_res_swap` is at the mutation bar: 3/3 (was 2/3) with 98 seeds
(`r4_lang_res_swap.py`: every outcome of its two lookups and of the slot's words).

**Pointer words (part 2).** The 25 trace-typed words of the plan were typed `ptr` by rounds 2 and 3 already; the enumeration (`pointer_decided.tsv`, `pointer_types_extra.tsv` against `native_layout.tsv`) leaves four words that
`types.h` still held as `u32`, all four are typed now and `pointer_untyped.tsv` has no `*` row: `text.bank` (`NlFontMetrics *`) and `text.glyphs` (`NlFontGlyph *`, `ext:` types of the loaders), `arr_80150E68[5]`
(the root `venue_slots`, `VenueSlot *`: the 136-byte venue object slots) and `models.obj` (`Xform *`: the transform embedded in the node's owner, written by `scene_node_create`; the owners' matrix and position are
consecutive floats). Converted users retyped and re-verified (perturbation 24, skips, mutation archived): the font group `text_char_spacing_set` 61, `text_line_spacing_set` 19, `text_line_height` 202,
`text_spacing_set` 58, `font_char_width` 831 (seeds `r4_font_char_width.py`: 7/8, was 6/8 without them), `text_width` 1,026, `object_type_byte3_get` 150, `text_glyph_height` 150, `text_font_tables_refresh` 621,
`AnimateSpeed` 368 (7/12 as before) and the scene node group `scene_node_create` 1,081, `scene_node_matrix_get` 86, `scene_node_world_pos` 50, `car_anim_slot_update` 317, `car_spark_update` 684,
`car_spark_bottom_update` 5,175, `car_spark_update_tire0` .. `3` (15,000 cases each). `nat_font.h`: the thunk's attach turns the pointer words into the registered metrics and back
(`nat_font_current` for the registry callee that installs a font during a call); `scene_native.h` / the readers go through `nat_map_host(nat_map_n64(obj))` until the switch.

**Left:**

- Nothing is left in this entry except what is stated above as a limit. `prompt_box_update` is native (its callee `prompt_box_text_draw`, `prompt_box_title_two_options_draw` and the poll callback stay registry calls; the poll is an `NatPromptPollFn` the thunk builds from the address the caller passed).
- Shapes (part 3): `shape_check.tsv` has 29 rows, all EXACT (11 before, 18 now by decision: `pointer_decided.tsv` rows marked `round 4 shape:` replace the shape-typed row of the variable, `pointer_typing.py` keeps the replaced shape in `shape_replaced.tsv`, `shape_check.py` checks the shape's members against the decided record at base 0 and `shape_check.c` asserts them). Records: `Blit`, `AnimObj` (+ slot, tbl, s5A, state), `EffectEntity` (+ handle, overlapping handle_hi / index), `EffectNode`, `ModelRec`, `SkidMark`, `Mat3x3`, `BodyCurve`, `voice_req_active_list_t` and the new `VenueNode`, `HeapHandleTable`, `HandleSlot`; scalar pointees `u32` (string table), `u16`, `u8`. The free list at 0x80146138 is still the split `unk_80146138` / `unk_8014613C` / `voice_req_free_list` (same five members as the typed list header).
- Nested struct-array support in `gen_native.py` is present (`AudioCmd[32:80]`, `AudioPieces[2:12]`, `internal_state` / `ct_data_s` of round 3); nothing needed adding.

**Gates after the last model change.** `core_tests.sh`: `ser_test` on 4 random images, 0 bad bytes, 3,463,926 mapped bytes in 7,091 ranges, one home per byte; `nested_test`, `tree_test`, `heap_test` (6 seeds of 600
operations), `res_test` (183 resources, 1,510 map entries), `platform_test` (695,536 checks, 0 failed), `codec_check` (deflate 134/134, lzss 48/48), `sample_test`: pass. `tools/refactor/gram.py --native-head`
(head = the merge base's `game/` with this tree's `game/native/`, `tools/native/integrate/README.md`): 22 of 22 sessions identical in every field, 140,876 fields, 730 s wall at `-j 2` (the stand-in roots carry this branch's `tools/playable`: the merge base's runner has no `--native-image`).
`make -C game/runtime regcheck`: 0 errors (1,172 registry entries, 240 hand entries, 3,289 `pp_call` sites, 993 inlined copies, 41 allow-listed: one `INLSIG` line added for `circuit_session_rebuild`'s native signature). `prodcheck`, `stubscan` and `shimcheck` do not link on this tree for a reason that predates the round: their link lines in `game/runtime/Makefile` lack `-lz`, which `nat_host.o` / `nl_save.o` (`NATIVE_DEPS`) need (`_inflate`, `_inflateEnd`, `_inflateInit2_`); no symbol of this round is undefined.
Syntax-only compile of the 86 files that include `native/types.h` and name an identifier this round changed: 0 errors.
`schedule.py`: 90 units to convert (was 94), 13 convertible, 77 blocked; the four core units are `native`. Re-verified on the final model: the lang units, the four core units, `prompt_box_update`; `tools/native/ptr_words_check.py`: 45 pointer words and 54 `ptrfield` lines, none a u32 (one `ptrfield` has no member: `ghost_8012E6F8_t` +44024, no code reads that word).

## Round 4, U3-handports-cars-crash (branch `native/r4-U3-handports-cars-crash`)

Converted to native C with native signatures: `crash_effect_spawn(slot, type, alt, const f32 *vec)`, `road(Car *)`, `ai_drive(Car *)`, `rf_car_surface_layers(Car *)`,
`race_branch_remap` and `race_branch_map` (`s32 *` results), and the six units `syminit`, `check_if_finished_resurrecting`, `update_model`,
`respawn_node_select`, `car_explosion_spawn`, `car_effects_update`. `schedule.py`: 0 reasons for all six, the six hand ports are units (native, done);
`callee_interfaces.tsv` has no convert row for the five addresses. diffcheck PASS on recorded cases, perturbation 24 and seeds for all twelve
(`converted.tsv` has the counts); skip list `tools/native/targeted/r4_U3_skips.tsv` (out-of-domain variants only: an index outside a native table).
Mutation (executed-line mutants, `--per 12`): road 8/12, syminit 2/2, check_if_finished_resurrecting 1/1, crash_effect_spawn 10/11, car_explosion_spawn 10/12,
car_effects_update 10/11, ai_drive 5/12, rf_car_surface_layers 10/11, race_branch_remap 1/1, race_branch_map 11/12, respawn_node_select 2/2, update_model 7/12.
The misses (road, ai_drive, update_model) are below 80%: the survivors are `<` to `<=` and `>` to `>=` on clamps and thresholds where the mutant stores the same value
at the boundary, and update_model's respawn tests, whose other side changes the callee log.
Model (heap_types.spec): `RoadBranchTable.b` is RoadBranch[1916] (section added), `RoutePtsBlock.pts` is RoadPoint[816] (y added), Car.wheel_basis, arr_8013C098.trail_b,
crash_fx_alpha[6], CarParticlePool.glow_mat. `ser_test` (core_tests.sh) passes, G-ram `--native-head` 22 of 22 sessions identical on 140,876 fields.
The pointer words road_graph.branches are tokens until an object exists, so the thunks bind the table (`nat_road_table.h`); point lists (branch points, route points) are gathered from the state.
Not typed: update_model's game mode 2 chain from the slot node table 0x80152698 (no session reaches it, no record type is evidenced; read with nat_peek_u32).

## Round 4, U4-frontend-save-text (branch `native/r4-U4-frontend-save-text`, from `native/loop`)

Assignment: the front-end text chain, results / pause screens, the ghost chain and the high-score entry (24 functions). **Converted and verified: 11 of 24** (`native` in `schedule.tsv`, lane `r4-U4-frontend-save-text` in `converted.tsv`);
every number is from `diffcheck` on the recording of the 22 sessions on the merge base with `main` (`PP_CALLREC` build), targeted seeds whose result the reference computed (`seed_cases.py`), `--perturb 24` and `--mutate --per 12`.

| function | cases passing (the recorded and seed counts are the inputs, the rest are perturbed variants) | mutation (`--per 12`) |
|---|---:|---|
| `text_glyphs_emit` | 836 (87 recorded, 177 seeds) | 11/12 = 92% |
| `text_draw_string` | 7,020 (88 recorded, 784 seeds) | 11/12 = 92% |
| `text_cmd_queue_replay` | 1,273 (3 recorded, 81 seeds) | 11/12 = 92% (the survivor `op >= 7` to `> 7` is equivalent: operation 7 has no case) |
| `text_draw_wrapped` | 71 (11 recorded) | 10/12 = 83% |
| `title_text_draw` | 51 (23 recorded) | 2/2 |
| `prompt_box_title_two_options_draw` | 649 (144 seeds) | 12/12 |
| `prompt_box_text_draw` | 1,095 (480 seeds) | 12/12 |
| `pause_menu_draw` | 127 (44 recorded) | 12/12 |
| `pause_panel_setup` | 31 (13 recorded) | 9/10 = 90% (2 equivalent) |
| `attract_text_draw` | 604 (5 recorded, 96 seeds) | 12/12 |
| `postrace_screen_draw` | 110 | 10/12 = 83% |

**Text chain.** `text_glyphs_emit -> text_draw_string -> text_draw_wrapped -> title_text_draw / prompt_box_*_draw` and the command queue (`text_draw_string` appends, `text_cmd_queue_replay` replays) are native on the loader's font
(`NlFontMetrics`, as `text_width`): no emulated memory, the callees (`text_draw`, `text_width`, `ui_*`, `draw_tex_rect`, `text_strcpy`, ...) stay registry calls with `nat_map_n64` addresses. A string argument is a `u8 *` into a mapped
window (`nat_win_map`; `text_draw_wrapped` writes the 0xFF marker byte before a 16-bit line and restores it). The 256 / 268-byte frame buffers of the originals (`strcpy` targets, `prompt_box_text_draw`'s string) are local arrays
at their frame address (`nat_frame_local`). `nat_text.h` holds the queue-active flag: the byte at 0x8011474C is the top byte of the generated float word `arr_8011474C[0]`.
The seeds found one fault of the first version of `text_glyphs_emit` that no session reaches (the fade byte of the colour, byte 3 of the big-endian word 0x80149B48, is the **low** byte of the host `u32`, not the struct member `raw_3C8`).

**Model** (`heap_types.spec`, regenerated; `ser_test` 4 random images `bad_bytes=0`, 7,114 ranges, one home per byte; `core_tests.sh` passes in full; G-ram `--native-head`: **22 of 22 sessions identical in every field, 140,876 fields compared, 1,216 s wall** (head = the merge base's `game/` with this branch's `game/native`, base = the merge base, -j 2)):
`track_801527A4.shadow_color` (+0x17BC, the colour word of the style the queue last recorded; amount / x / y / bank / mode / variant were generated members), `count text_cmd_buf 800` (the queue is 800 bytes, the sessions touched 752),
`title_text` (u8[12] at 0x8012029C: the static title string), `arr_80114A0C.strs` (ptr[11]: the 13 attract pages' string pointers), `pause_pos` (24-byte x / y records from 0x80117110, replaces `arr_801170B0` / `arr_801170B4`
and the scalars 0x80117128 / 0x8011712C), `entry_name` (u8[24] at 0x80143EF0, replaces the one-byte `unk_80143EF0`).

**Perturbed variants left out by hash** (`tools/native/targeted/r4_u4_skips.tsv`, 74 hashes, each a variant outside the function's domain): a box row / column or a table index perturbed beyond the table (native code faults on the bound where the original reads the
neighbouring global: `prompt_box_*`, `attract_text_draw`), a language-table pointer word turned into a non-pointer (`attract_text_draw`), and bytes of `input_buffer` / `last_notch` words that no state member covers and the
callee replay writes (`attract_text_draw`, `pause_panel_setup`: the known category of the earlier rounds).

**Not converted: 13 units.** None of these is impossible; each was not reached in this attempt, and the state of each is:
- `game_results_exit`, `results_player_panel_anim` (no session calls them; 1,916 and 116 lines): need seeds for the 12-row split-time table and the `results_rows` layout words (`b - 0x4E` is the `results_layout` table `ResultsLayout[16]` already in the model); `results_player_panel_anim` calls `game_results_exit`.
- `results_screen_mode_set`: the box-handle arrays at 0x80149418 / 0x80146208 / 0x80149778 / 0x80149798 have no typed members yet (`pointer variable slot`); the rect table 0x801148E8 is `unlocks_4`.
- `GetHighScoreName`: the charset pointer word 0x80117420 (`name_entry_80117420.charset`) points at a static string that needs a spec array at its address, and the per-player cursor halfwords at 0x80144C40 have no member.
- `profile_slots_init`: the 3 / 36 `GhostRecord` array allocation (`heap_alloc` + `memset`) and the list heads 0x8012E6D8 / 0x80152020 (members at +4 and +12 are not in the model).
- `blast_effect_spawn`: the effect-node and scene-node records (`track_10292`, `hud_options_x`, `models.v3C`) have no spec structs.
- `audio_options_draw`: seeds and the `audio_options` members for the four rows; the callee `audio_options_slide_draw` is converted by another lane.
- the ghost chain `ghost_slot_bind`, `ghost_load_inflate`, `pak_ghost_compress`, `ghost_slot_bind_back_select` (no session calls them) and `pak_note_scan` (calls `pak_poll`): the pak payload model (`h` / `arg0` interior pointers, the code-bit cursor 0x80116FE4) has no decided pointee, so none of the four can be typed.
- `highscore_name_entry_draw` (0x80104704, `fe10_ptend.c`): not started; `postrace_screen_draw` calls it through the registry.

## Round 4, U6-objects-race-battle (branch `native/r4-U6-objects-race-battle`, from `native/loop`)

Assignment: the five ROM-only battle overlay functions and 9 owned units. **Converted and verified: 14 of 14** (5 callee functions, 9 of the 9 units). `schedule.py`: 85 units to convert (was 94). Recorded on a reference tree (the merge base `c6757b7a` with
the `PP_CALLREC` files of `native/loop`, 22 sessions; `battle/prod/bx_ext_pp.c` of that scratch tree also names the registry signatures of six callees so that seeds make the calls the sessions made): 12 of the 14 functions have recorded calls (`debris_object_update`
and `battle_apply_damage` have none). Every converted function passes diffcheck over its recorded cases, its seeds and 24 perturbed variants of every case; each variant that leaves the function's domain (an index outside a native table, a pointer word that
names no native object) is listed by hash with the reason in `tools/native/evidence/r4-U6-skips.tsv`.

| function | ROM | file | cases (all) | seeds | mutation (`--per 12`, `--per 30` where marked) |
|---|---|---|---:|---|---|
| `battle_player_reset` | 0x8038CA24 | `battle/battle_player_reset.c` | 34 | recorded only | 1 of 1 |
| `battle_apply_damage` | 0x8038D3A4 | `battle/battle_apply_damage.c` | 6,734 | `r4_u6_battle_apply_damage.py` (3,476: every branch) | 5 of 6 = 83% |
| `battle_hud_attach` | 0x8038C910 | `battle/battle_hud_attach.c` | 649 | `r4_u6_battle_hud_attach.py` (172) | 1 of 1 |
| `battle_scorch_place` | 0x8038A408 | `battle/battle_scorch_place.c` | 753 | `r4_u6_battle_scorch_place.py` (106: gates, hit patterns, pair limits, ring) | 12 of 12 |
| `fe_car_slots_reset` | 0x8039156C | `frontend/fe_car_slots_reset.c` | 2 | recorded only | 2 of 2 |
| `car_slots_shuffle_load` | 0x800BB140 | `cars/car_slots_shuffle_load.c` | 932 | `r4_u6_car_slots_shuffle_load.py` (842: a model of the original's loop; room thresholds) | 10 of 12 = 83% |
| `AnimateTrackMap` | 0x80109468 | `hud/AnimateTrackMap.c` | 81 | recorded only | 11 of 12 = 92% |
| `race_car_reset_check` | 0x800CF69C | `race/race_car_reset_check.c` | 3,262 | `r4_u6_race_car_reset_check.py` (180: first loop boundaries) | 25 of 28 = 89% (`--per 30`) |
| `RaceStateMachine_Update` | 0x800DB81C | `race/RaceStateMachine_Update.c` | 5,802 | `r4_u6_race_state_machine.py` (900 of 900 accepted by the reference) | 12 of 12 |
| `explosion_flipbook_update` | 0x800908A0 | `objects/explosion_flipbook_update.c` | 779 | recorded only | 10 of 12 = 83% |
| `setFBCollisionForce` | 0x800CE358 | `physics/setFBCollisionForce.c` | 613 | recorded only | 24 of 30 = 80% (`--per 30`) |
| `debris_object_update` | 0x8010E4E4 | `objects/debris_object_update.c` | 2,232 | `r4_u6_debris_object_update.py` (168 of 168) | 9 of 11 = 82% (1 equivalent) |
| `car_exhaust_flames_update` | 0x800930A4 | `objects/car_exhaust_flames_update.c` | 553 | recorded only | 10 of 12 = 83% |
| `race_prepare_step` | 0x800FB2C8 | `render/race_prepare_step.c` | 1,973 | `r4_u6_race_prepare_step.py` (215 of 215 accepted by the reference: restart, first call with and without the HUD, venue not ready, countdown, fog, modes 6 and 4) | 12 of 12 |

All 14 mutation entries are archived (`tools/port/data/mutation`, `"via": "native-diffcheck"`, sha256 of the source current).

**Hand ports out of the battle translation unit.** The four battle overlay functions and `fe_car_slots_reset` live in files of their own (the way `pak_error_box` left `fe10_ptpak.c`); `battle_adapters.c` and `fe10_carfns1.c` list their `pp_info_*` entries, `playthru_adapters.mk` / `fe10_adapters.mk`
list the files. The remaining battle code reaches `battle_apply_damage` through the registry (`battle.h`, `ext_call4`), and the oracle cases of the removed functions are gone from `game/battle/test` (`test.sh`: the other cases and the 14-frame trace still pass); `test_fe10.sh` links `fe_car_slots_reset.c` and defers its kind `car_156c`
(6 cases) to the switch. The overlay dispatch of the old hand port (image B resident or not) does not exist in the native form.

**Model rows** (`heap_types.spec`, regenerated; `ser_test` and the serializer round trip re-run, below): `BattleLock` (268 bytes x 4 from 0x80399120: five handle words, flash time) and `BattleHud` (328 bytes x 4 from 0x80399550: five handles, centre marker, flag, frame, timer) replace the s16 views of the
state map; `MountRow` / `MountVec` (156-byte rows of 13 vectors from 0x803943A4; the generated `mount_tab` had 168-byte records); `ScorchRing` (0x80399A70: full flag, next slot, 25 poly record pointers, sprite id); `SceneObj` (heap record: the nine matrix floats and the translation behind `ModelRec.obj`); `TexAnimModel.pos` (+56). The HUD
draw record of a player is slot 20 of its `car_slots_N` table (CarSlot: state, handle, index, time, cb): no new member.

**Verification notes.**
- `battle_scorch_place`, `race_car_reset_check` (and `debris_object_update`) hand locals to callees that are not converted: the replay stages the floats into the original's frame cells and reads the results from them (`nat_stage.h`); `race_car_reset_check` takes the road descriptors and route points as the thunk-gathered views of `nat_track_b6.h`.
- `setFBCollisionForce` calls `mat3_mul_vec3`, `vec3_mul_mat3`, `vec3_length` and `ForceApart` directly (`dc-direct`); its three vector copy loops are unrolled (the `i < 3` to `<= 3` mutants write past a local array and are invisible to the harness).
- `AnimateTrackMap`: the original's search of the road descriptors for point i sat under `i >= map_net` inside a loop that runs while `i < map_net`; it never ran and is not carried over (the opaque row `AnimateTrackMap.c:83` and the three `race_car_reset_check.c` rows are rewritten: typed views).
- `explosion_flipbook_update` hands over the three floats of the scene object's translation from the thunk (`models[handle].obj + 36`): the `models.obj` word stays an address word (U2 decides its pointee); `car_exhaust_flames_update` makes the scene objects with `nat_obj_at(NAT_SID_SceneObj, models[id].obj)` and does not retype the word.
- A skip list by hash for every perturbed variant that is outside the function's domain: `RaceStateMachine_Update` 858 (a player index outside the four records, or the level object list head moved to a word that is no object), `battle_apply_damage` 803, `battle_scorch_place` 359, `battle_hud_attach` 36, `race_car_reset_check` 22, `debris_object_update` 10, `setFBCollisionForce` 8,
  `explosion_flipbook_update` 7, `battle_player_reset` 5.
- Seeds that pass through the reference (`seed_cases.py`): a scenario whose callee log differs from the reference's run is dropped by the harness; accepted: apply_damage 3,212 of 3,476, scorch_place 64 of 106, hud_attach 104 of 172, shuffle_load 842 of 842, race_state_machine 900 of 900, debris 168 of 168, race_car_reset_check 174 of 180.

**`race_prepare_step`** (0x800FB2C8, 2,356 bytes; 22 recorded calls, 20 repeats of another). Its model needs were one block: the fog colour rows `0x80114658 + 3 * old_trans[4].unlocked` (`heap_types.spec`: `FogColor` and `extend battle_state` with `fog`, 19 rows of three bytes, the bound the original keeps the track slot under; +45 mapped bytes). Everything else was in the model: the field of view scale is the float `unk_80154188.unk_0_f32` (the record one past the last car: 0x80154188, not a new member), `scene_801613B8.view_scale`, `rr_count` with `hi16_get` / `hi16_set` (the halfword count is its upper half), the order tables `rr_list` / `ai_list`, `track_801527A4.sched_row` / `ai_cursor`, `arr_801439F8`, the top byte of `repeat[4].buttons`, the player's car slot `players[i].raw_0`, `stunt_scores` / `stunt_tricks` / `score_grid` / `team_kills` cleared by the C `memset` (`dc-inline: 0x80002790`). The callees stay registry calls (`rom_calls.h` macros, `pp_call_v` for four without a macro: `race_load_slots_reset`, `props_render`, `world_physics_tick`, `ovl_803908D0`); the sound command byte uses `SndCmdSlot.kind` as in `RaceStateMachine_Update`. The opaque row `race_prepare_step.c:47` left `opaque_hand.tsv`. Diffcheck: the 22 recorded cases and 215 seeds (a model of the original's flow that writes the entry words and the callee log; the reference accepted all 215) pass, with 24 perturbed variants per case 1,973 cases pass (4,170 tried, 1,977 valid); 12 variants are listed in `r4-U6-skips.tsv` (a table slot or car / slot record outside its native table, or a word in a byte of the cleared stunt records that the model has no member for). Mutation `--per 12`: 12 of 12 killed (30 executed sites, none equivalent).

**Gates (measured on the final tree, after `race_prepare_step` and its model row):** `tools/native/core_tests.sh`: `ser_test` 4 random images, 0 bad bytes, 3,463,693 mapped bytes in 7,112 ranges, one home per byte; `nested_test`, `tree_test`, `heap_test`, `res_test`, `platform_test`
(695,536 checks, 0 failed), `codec_check` (deflate 134/134, lzss 48/48), `sample_test`: pass. G-ram `--native-head` (head = the merge base's `game/` with this tree's `game/native/`, base = the merge base with the `PP_CALLREC` files): **22 of 22 sessions identical in every field, 140,876 fields, 951 s**.
`make -C game/runtime regcheck`: 0 errors (1,172 registry entries, 240 hand entries, 43 allow-listed; three `INLSIG` lines for native signatures, none needed for `race_prepare_step`, whose signature is unchanged). Syntax-only compile of the 1,077 files that include `native/types.h` (and `battle_adapters.c` / `fe10_carfns1.c`): 0 errors.
`game/battle/test.sh`: the remaining cases and the 14-frame trace pass; `game/frontend/test_fe10.sh`: PASS (the six `car_156c` cases deferred to the switch). The world-batch oracle (`game/tests/oracle_world`, which links `race_prepare_step.c`) is deferred to the switch by `native_defer_suite`. `make prodcheck` did not link in this environment (zlib symbols of `nat_host.o`: the link line has no `-lz`; not touched by this task). `game/run_all.sh` was not run.


## Round 4 integration (branch `native/loop`)

The 15 round 4 branches are merged in the order B1 .. B9, U1 .. U6 (one merge commit each) onto `native/loop` (`814acdd9`). Generated files (`types.h`, `native_layout.c`, `native_layout.tsv`,
`native_model.md`, `shape_check.*`, `ptr_placeholders.h`, the callee, opaque and pointer tables, schedule) were regenerated from the merged spec and generator after every merge, never merged by hand; `plans/`,
`converted.tsv` and the spec's appended blocks were merged by keeping both sides; the mutation archives merged by function (`native-handports.json` of U3 against the others by entry).

**What the merge changed in the model (each one a few lines of spec or a line of code):**

- The score rows of a controller port's circuit session (6 halfwords a row, four rows at 0x80155148) were typed twice: B6's `circuit_scores[].h` and U2's `circuit_score_rows[].score`. One `CircuitScoreRow` (`score`), one root `circuit_score_rows`;
  `circuit_code_apply` follows.
- The halfword at +90 of `AnimObj` was `s5A` (U2) and `s5a` (U5): `s5a`, which `anim_object_start` uses.
- `texframes` was cut from 386 to 349 entries by U5's global `unk_80142A7A` (the halfword at 0x80142A7A is `texframes[349]`), and `venue_ids_init_and_spawn` (round 1, indexes it to 385) wrote past the array: all 13 of its
  recorded calls failed with a garbage pointer at export. The global is gone from the spec and `anim_object_start` reads `texframes[349].tex_id_0`. A roots table of the merged layout against `native/loop` lists every root whose count changed (`arr_801170B0`
  / `arr_801170B4` 2 to 1 and `battle_ovl_hud_marker_state` 10 to 8: replaced by U4's `pause_pos` and U6's records, no remaining reader indexes past the new count) and the six that vanished (`old_tracks`, `old_cars`, `old_trans`: B3's
  `old_unlock_*` rows and `old_track_flag` / `old_trans_flag`; `mount_tab`, `battle_ovl_lock1`: U6; `unk_8010FDA0`).
- `ModelRec.obj` is a typed `Xform *` (U2); U6's `SceneObj` (the same 48 bytes) is gone and `car_exhaust_flames_update` / `explosion_flipbook_update` go through `Xform` (`pos_x`, `pos_y`, `pos_z`). `race_prepare_step` reads the track
  slot as `old_trans_flag` (B3). `text.bank` is a typed `NlFontMetrics *` (U2): the private copy of `text_font_tables_refresh` in `playgame_state_change` and `text_glyphs_emit` follow (`nat_font_current()`).
- `crash_effect_spawn` (U3) failed `game/crash/test.sh` (`scan_literals`: the generator's multiplier written in hex and two `{0.0f, 0.0f, 0.0f}` tables): the multiplier is written in decimal as in `car_exhaust_flames_update`, the vectors are `{ 0.0f }`.

**Suites** (`game/run_all.sh -j 2`, `GC_BUILD_DIR=/tmp/fsLoop4`): the first run had 12 pass, 3 fail, 8 skip. `frontend`: `frontend/test.sh` compiles `fe_*.c`, which now also matches U6's native `fe_car_slots_reset.c` (excluded; the fe10 oracle already defers its kind);
`crash`: the literals above; `race`: `rftest/run_rf.sh` links `rf_sound.c` with U3's converted `rf_car_surface_layers` (the raceframe oracle defers to the switch like the other race oracles). After the fixes: **14 pass, 0 fail, 9 skip** (the six oracle suites
and `race` defer to the switch, `ai` has no suite, `track` needs the legacy dumps). `regcheck.py` had one stale allow-list line (`INLSIG 0x800A11E4 playgame_state_change.c`: the native `playgame_state_change` has no inlined `game_load_overlay`): deleted.

**Gates (measured on the final tree):**

- Syntax-only compile of the 1,142 files that include `native/types.h`: 0 errors. The warning pass (`-Wpointer-to-int-cast -Wint-to-pointer-cast -Wint-conversion -Wincompatible-pointer-types -Wfloat-conversion`) shows 19 warnings in 9 files, none of
  which round 4 touched (`!x != y` precedence in `video_options_screen.c`, unused values in `res_load.c` and `options_menu_setup.c`, `const u8 *` assigned to a `void *` in five musyx sequence files).
- `tools/native/core_tests.sh`: `ser_test` on 4 random images, 0 bad bytes, 3,467,590 mapped bytes in 7,147 ranges, one home per byte (every member byte has one native home); `tree_test`, `nested_test`, `heap_test` (6 seeds of 600 operations), `res_test`
  (183 resources, 1,510 map entries), `platform_test` (695,536 checks, 0 failed), `codec_check` (deflate 134/134, lzss 48/48), `sample_test`: pass.
- G-ram `--native-head` (head = the merge base's `game/` with this tree's `game/native/`): 22 of 22 sessions identical in every field, 140,876 fields, 758 s wall.
- `make -C game/runtime regcheck`: 0 errors (1,172 registry entries, 240 hand entries; `regcheck.py`: 3,202 `pp_call` sites to registered ports, 961 inlined copies, 107 IPA-mapped addresses, 43 allow-listed).

**Diffcheck of every converted function (measured; 1,151 functions in the files that differ from `native/core`, `converted.tsv` regenerated by `converted_status.py`, which knows the `native/r4-*` lanes):** the reference tree is the merge base `c6757b7a` with the four
`PP_CALLREC` files of the branch, copied three times (`splitref.py`, then `splitref2.py`): the pak ports of `fe10_ptpak.c` and `race_road_next` in files of their own (a hand port of a built-in table has a registry entry only where its own file holds
`pp_info_<name>`), the registrations of `viewport_setup`, `text_sprintf` and `text_printf`, and the signatures of seven callees that the battle overlay's `ext_call4` marshals (the table `bx_ext_pp.c`, U6's scratch patch). 22 sessions recorded for the 831 functions
they call; the seed generators of the repository re-run on that reference (`r3_seeds.sh` and the new `r4_seeds.sh`: the specs without a TEMPLATE address of U1; `r4_u6_battle_*` link the reference library and `game/physics/helpers.c`, `DC_LIB` / `DC_EXTRA`; the seed
counts of the lanes are reproduced: scorch_place 64 of 106, hud_attach 104 of 172, apply_damage 3,476 of 3,476, syminit 9 of 72 ...). Runs: the 1,044 functions of the earlier rounds on their recorded and seeded cases (one clean build directory; **delete it after any header change**:
a stale object of an older `types.h` failed `audio_options_input` on 2,624 cases, an artefact), the 155 functions of round 3 (not edited by round 4) with 8 perturbed variants of every case, the 107 functions that round 4 converted or edited with 24.
**1,052 PASS (457,376 cases), 98 NOCASES (no session calls them, no seed spec), 1 NOSRC** (`vec3_length`, a host function without a registry entry: `b9_shim_diff`), **0 FAIL**. The 81 functions of the round 4 lanes: all PASS, 194,624 cases (B1 16,722, B2 13,731, B3 3,862, B4 580,
B5 10,790, B6 8,288, B7 7,041, B8 92, B9 7,102, U1 2,602, U2 30,225, U3 12,525, U4 11,867, U5 41,345, U6 27,852).

- Failures found by the merge and fixed: `venue_ids_init_and_spawn` (above); the stale-object artefact; four functions had perturbed variants outside their domain that the lanes' skip lists (by hash, from their own recordings) do not name: `race_branch_map` 60 (`nat_idx` trap: a branch,
  depth or checkpoint index beyond its table), `rf_car_surface_layers` 61 and `font_char_width` 1 (native array index out of range), `longest_match` 3 (a perturbed chain index past the window: the native code writes beyond the block it was handed). All 125 hashes are in
  `tools/native/evidence/r4-integration-skips.tsv` with the reason; every other perturbed variant of every function passed.
- Seeds added by the integration (`tools/native/targeted/r4_int_*.py`): `race_road_next` (625: every recorded call with the main road and branches 0, 1, 2, 5 and the indices around the ends; the perturbed variants of its 25 recorded calls never take `branch == 0`: 3 of 4 mutants
  killed, 7 of 7 with the seeds) and `road_node_section_find` (241 of 262: U3 re-typed the table it reads and no session calls it; 12 of 12 mutants killed over 2,268 cases).
- Mutation (V3, `--per 12`, archived, none stale: every function with a mutation entry has the sha256 of the merged source): re-measured on the merged source for the 27 functions whose archived entry no longer matched (the round 4 lanes' entries named scratch paths or older sources, the merge fixes
  edited some): `car_engine_sound_update` 10/11 (1 equivalent), `gate_node_cross_find` 12/12, `car_slots_shuffle_load` 10/12, `options_defaults_init` 4/4, `results_flow_update` 12/12, `text_glyphs_emit` 11/12, `AnimateTrackMap` 11/12, `init_state_begin` 10/12, `playgame_state_change` 12/12,
  `debris_object_update` 9/11, `explosion_flipbook_update` 10/12, `setFBCollisionForce` 11/12, `RaceStateMachine_Update` 12/12, `circuit_code_apply` 10/11, `race_prepare_step` 12/12, `text_printf` 1/1, `race_road_next` 7/7, `road_node_section_find` 12/12, `battle_apply_damage` 6/6, `battle_hud_attach` 1/1,
  `battle_player_reset` 1/1, `battle_scorch_place` 12/12, `fe_car_slots_reset` 2/2 (its reference has no registry entry: recorded cases only), `car_exhaust_flames_update` 23/28 = 82% and `race_car_reset_check` 25/28 = 89% (`--per 30`), `crash_effect_spawn` 26/28 (`--per 30`), `anim_object_start` 12/12 (`--per 30`).
- Below the V3 bar of 80% (functions that round 4 converted, none of them had an earlier entry): `ai_drive` 19/40 = 48% (`--per 40`, 96 perturbed variants per case: 78 executed sites, the survivors are `<` to `<=` on float comparisons and the exact-100 distance test, which only an exact-boundary seed kills), `update_model`
  16/29 = 55%, `road` 8/12 = 67% and `trk_road_tube` 7/12 = 58% (`--per 12`; `road` at 96 variants does not finish: 6,038 cases a mutant). U3 listed the first three as left and wrote seeds for `road` only; `trk_road_tube` is U5's. They need seed generators, not a different measurement.

**Left after round 4** (`tools/native/schedule.md`: 29 units to convert, 4 convertible, 25 blocked; `callee_interfaces.tsv`: `trk_scenery_cull`, `pak_ghost_entry_add`, `pak_ghost_save`, `pak_note_check_repair` stay at `convert`): the units the lanes named as not done, with the schedule's reason.
Convertible now: `AnimateFlag`, `hud_finish_panel_anim`, `pak_poll`, `game_late_init` (its write to `game_car[6].nav_seg_len` needs a model row first). Blocked by an opaque address expression: `voices_update`, `GetHighScoreName`, `audio_options_draw`, `game_results_exit`,
`profile_slots_init`, `results_player_panel_anim`, `hud_coin_icons_draw`, `race_hud_and_hint_update`, `blast_effect_spawn`; by a missing record type: `results_screen_mode_set`, `venue_object_node_activate`, `render_display_list`, `ghost_load_inflate`, `ghost_slot_bind`, `pak_ghost_compress`,
`venue_object_spawn_node`, `pak_note_scan`, `scene_node_model_draw`, `render_view`; blocked by one of those: `ghost_slot_bind_back_select`, `ghost_save_update`, `venue_placements_spawn`, `model_node_tree_create`, `scene_walk`, `ui_frame_draw`.
98 converted functions have no case (no session calls them and no seed spec exists: 37 musyx units, 18 host shims, the thread mains, small units); their evidence is the lanes' own.

## Round 5, batch B1 (branch `native/r5-B1`, from `native/loop`: AnimateFlag)

`AnimateFlag` (ROM 0x80109F54, `game/hud/AnimateFlag.c`) is converted: the blit is a `Blit *` (the thunk is `nat_ptr`), the finish checkpoint `checkpoints[nat_idx(cp_hdr.finish_checkpoint, 10)].pos_0`, the map origin `map_origin[players - 1]`
(`NAT_AT`), the texture size `arr_80116198[5].unk_4`, the options byte `unk_80156B88.unk_54`; the two hide tests are expressions and the frame timer `unk_30` / frame `anim_id` are fields. No frame slots remain: the decompiler's `unksp82` /
`unksp86` (read uninitialised) were the low halves of `sp80` / `sp84` stored as halfwords, i.e. the unshifted x and y of the second text pass. The lap-count formats at 0x80120E48 / 0x80120E4C are read-only strings without a state block; the
address goes to `text_printf` as constants (`LAP_FMT_SHADOW`, `LAP_FMT_FACE`), as `AnimateTrackMap` does for 0x80120E40. The text branch is carried over but cannot run: the first test hides and returns whenever `laps_left >= 2`.
The two stores that the decompiler wrote to 0x80118E24 twice are `justify_v = 1; justify = 1` and `justify_v = 3; justify = 0` as in the sibling HUD callbacks (not exercised: the branch is dead).

**Cases:** the 22 sessions call it 6 distinct times (0x80109F54 recorded with the reference tree of merge base `c6757b7a` + the four `PP_CALLREC` files), every one hidden (two or more laps left, or game mode 5): the whole shown path was unrecorded.
`tools/native/targeted/r5_B1_AnimateFlag.py` writes 700 seeds (entry only, callee log predicted, the reference records the result: 700 of 700 kept) over players 1..5, laps -1..3, game modes 0..7, map option, gstate bit 8, hide byte, width,
frame, timer, walk-disable, frame time, mirror, six map bounds (both aspect cases and equal), texture size, origins, finish checkpoint index and position.
**Diffcheck** (`--perturb 24`, reference tree): 374 recorded and seeded cases give 7,367 valid variants; **6,936 cases PASS** (957 duplicates). 275 perturbed variants outside the domain are skipped by hash with the reason
(`tools/native/evidence/r5-B1-skips.tsv`): 167 with a player count outside 1..4 (the original reads the origin table before its start), 104 with a finish checkpoint index outside 0..9 (past the checkpoint table), 3 with both -- both `nat_idx` traps by rule --
and one whose entry has a byte that no model member covers (`ui_sprites[80]` padding +0x17) that the replayed `UpdateBlit` writes.
**Mutation** (V3, `--per 24`, archived in `wave2-world.json`): 23 of 24 killed = 96% over 51 executed sites (the survivor is `>=` to `>` in the first hide test, `nplayers >= 5` or `laps_left >= 2`; both were also run by hand on the 374 recorded and seeded cases and pass, which the harness explains: a case holds only the words the unconverted port read, the port
short-circuits at that comparison, so the words after it read as zero in the case, `unk_80156B88.unk_54 == 0` hides the blit anyway and the mutant behaves identically on every case that can exist for it; the evidence class is kept). Before the seeds the same function measured 2 of 7 = 29% on the recorded cases alone. `cc -fsyntax-only -Wall` with the pointer / int / float warning set: 0 warnings.
No shared header changed.

## Round 5, batch B3 (branch `native/r5-B3`: `pak_poll`)

`pak_poll` (650 lines of goto-structured generated code) is native in one function body: structured loops (port loop, set-up retry loop, error-callback loop), the per-port flags a local array, the OSPfs
copy and the two bytes the error callback writes in cells of the frame the unconverted port had (`NAT_FRAME_SLOT`, frame 0x100). Every callee stays a registry call with N64 addresses (osPfs*, osMotorInit,
memcpy / memcmp, the lock queue, `pak_err_map`, `pak_notes_close_all`, `pak_state_reset`, `pak_port_flush`, `pak_str_decode`, `pak_note_link`, `list_remove`, and the error callback through
`pak_80144008.error_callback`), as in `pak_note_flush`. The takeover branch of the original that runs when the same pak is found on another port while this port's `poll_pending` is clear is dead (the flag is
set just before the search) and is not written.

Model rows added to `tools/native/heap_types.spec` (`PakNote`, regenerated: `types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md`): `func_arg` (+12), `ext_name` (+52, 8 bytes: the four
characters `pak_str_decode` writes at +53), `pages` (+68), and `name` widened from 14 to 18 bytes (the decode writes 16 characters from +18, whole words are replayed). The
generator then folds three trace-made blocks (`unk_80146080`, `unk_801460A9`, `unk_801460B8`: bytes of the last note) into `PakNote`; nothing references them.
Not modelled (bytes only registry callees touch): the 104-byte OSPfs copy and the 32-byte pak ID of `PakState` (+12 ... +115), the extension / name bytes of the file entries (+150, +154).

Verification (reference tree: merge base `c6757b7a` with the `PP_CALLREC` files of `native/loop`): the 22 sessions only make the idle call (4 distinct recorded cases), so the cases are
`tools/native/targeted/r5_B3_pak_poll.py` (seeds through `seed_cases.py`: 61 of 64 seeds kept by the reference; lost pak in every state, status 10 with each callback outcome and the repair
path, other set-up results, the same pak with dirty / clean / missing images, a pak found on another port, flush failure and retry, new pak with the file entries, first-use queue, error port gate,
inactive system). `diffcheck pak_poll`: 1131 cases (65 recorded or seeded, 1115 perturbed variants) PASS. Mutation `--per 24`: 24 of 24 killed (84 executed sites), archived in `wave2-ui.json`.

## Round 5, U2-ghost-slots (branch `native/r5-U2-ghost-slots`, from `native/loop`)

Assignment: `ghost_load_inflate`, `ghost_slot_bind`, `ghost_slot_bind_back_select`, `pak_ghost_compress`, `results_screen_mode_set` (the ghost payload records and the results slot record). **All 5 are native**
(`schedule.md`: 24 units to convert, was 29; none of the five is blocked). The recorder was run on the merge base `c6757b7a` plus the `PP_CALLREC` files of `native/loop` (`core/core.c`, `runtime/pp_rt.h`,
`runtime/pp_registry.c`, `runtime/Makefile`): the 22 sessions call only `results_screen_mode_set` (pt_circuit, pt_ghost, pt_race_end, pak_ghost); the other four have seeds, whose result the unconverted port
records (`seed_cases.py`; `tools/native/targeted/r5_u2_*.py`, shared helpers `r5_u2_ghost_lib.py`).

| function | cases that pass (`--perturb 24`) | left out | mutants killed (`--per 12`, archived) |
|---|---:|---|---|
| `ghost_load_inflate` | 839 (108 seeds; 759 valid variants of 2,304 tried) | 0 | 2/2 |
| `ghost_slot_bind` | 1,472 (107 seeds; 1,432 valid of 2,561) | 1 | 4/4 |
| `ghost_slot_bind_back_select` | 18 (seeds: the entry words and the argument are pointers, so no variant exists) | 0 | no mutable site (0 executed sites) |
| `pak_ghost_compress` | 1,125 (135 seeds; 1,002 valid of 3,240) | 0 | 12/12 (15 executed sites) |
| `results_screen_mode_set` | 3,601 (recorded + 2,744 seeds, 1,122 distinct before the variants; 2,923 valid of 26,901) | 28 | 12/12 (21 executed sites) |
| `pak_block_verify` (retyped) | 300 (38 seeds; 345 valid of 573) | 0 | 9/9 |
| `ghost_entry_images_release` (retyped) | 210 (10 seeds; 203 valid of 240) | 0 | 2/2 |

Left out by hash (`tools/native/evidence/r5-U2-ghost-slots-skips.tsv`, each outside the function's domain): 22 variants of `results_screen_mode_set` with a human count of 5 to 261 (the four-row box tables trap, the original
read the neighbouring words), 6 variants whose entry word has bytes no state member covers and the replayed `ui_box_release` writes (a UI box record in `input_buffer` / `unk_` blocks: the category of the
earlier rounds), and 1 variant of `ghost_slot_bind` with a handle slot word of 0xFFFFFFFF (the object would run past RDRAM).

**The record the chain walks is the pak entry, not a note.** `h` of `ghost_slot_bind`, `ghost_load_inflate`, `ghost_entry_images_release` and `pak_block_verify` is a slot of the pak entry pool (`pak_entry_slots`),
whose word is a `PakEntry` (`pak_note_scan` and `pak_ghost_compress` fill the same record): `+4 note` (the note handle), `+36 samples`, `+40 image`. Rounds 2 and 3 had typed it as a note handle and a note and put
`image` / `bound` on `PakNote` at +36 / +40 (words no note has); those members are gone and `ghost_entry_images_release.c` and `pak_block_verify.c` take `PakEntrySlot *` (their seeds `r2_B8_*`, `r3_u4_*` moved to
the entry pool and re-recorded; their cases, perturbation and mutation re-measured above, archive entries replaced).

**Model changes** (`tools/native/heap_types.spec`; `types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md` regenerated with `gen_native.py`):
- `GhostHeader` (the 88-byte header of a ghost block): `checksum` +0, `format` +4, `loaded` +5, `cleared_36` +36, `ident_a` / `ident_b` +40 / +44 (were `ident` u8[8]), `samples_bytes` +64, `stream_sum` +68, `samples_sum` +72,
  `offset` +76 is now a pointer (the inflated sample buffer: a byte run in its own heap block, no members), `head` / `tail` unchanged. New `GhostDataHandle` (the heap handle slot of the samples: `samples` ptr).
- `PakEntry`: `samples` +36 (`GhostDataHandle`), `score` +32, `image` +40 (`GhostHandle`). `PakNote.image` / `bound` removed.
- `ResultsBox` (12 bytes: x, y, w, h s16) and the root `results_player_boxes` (16 records at 0x801148E8: four player counts of four rectangles; replaces the `unlocks.x/w/h` and `results_menu_80114728_t` rectangle
  members, no native code used them) and `ghost_save_row` (0x80144DA0, the ghost save screen's row cursor; `ghost_save_update` reads it).
- `game/native/nat_ghost.h`: the entry accessors (`ghost_slot_arg`, `ghost_entry`, `ghost_image`, `ghost_samples`, `ghost_header`). A pointer member of a pool record reaches the native code as the address the image
  import made of it (a token, or a member of a global block the address falls in); the accessors make the handle slot or block object that address names (`nat_obj_at`) before it is walked, as `ghost_record_insert` does
  for the handle it allocates. The registry callees (`pak_note_load`, `ghost_load_inflate`, `heap_block_relocate`) change those words behind the state; the same accessors pick the new objects up.

**Conversions.** The sample bytes and the deflated stream are no state members: `inflate_ram`, `deflate_mem`, `memmove`, `memcpy`, the checksums, `heap_handle_alloc`, `heap_alloc_top`, `heap_block_resize` / `relocate`, `pak_note_load`
stay registry calls on N64 addresses (`nat_map_n64` of the block / buffer objects). `pak_ghost_compress` indexes the six-entry table `arr_80111754` by `track_index` (a track beyond it is a fault; the ROM's call
that copies the 13 name bytes passes the handle in a fourth register: kept so the call log is the ROM's) and answers through `arg1` (the thunk writes the byte back). `ghost_slot_bind` calls the native
`ghost_entry_images_release` directly (`dc-direct: 0x800CBE8C`; the original had a private copy of the heap routines in the file). `results_screen_mode_set` is the hand port over the model:
`results_boxes[4]`, `results_80146208`, `results_menu_boxes[3]`, `results_title_boxes[2]` (the `slot` pointers that blocked it), `results_player_boxes`, `results.record_kind`, `lang_text` as in `results_standings_text`,
`ghost_save_row`, `ghost.save_port`.

**Gates.** `ser_test` 4 random images, 0 bad bytes, 7,018 ranges, one home per byte. Seeds in the harness need addresses no root covers (0x80600000 and up: `r5_u2_ghost_lib.FREE`; the dl_buffers heap of `r2_B8`
for the release path). G-ram `--native-head` on the 22 sessions (head = the merge base's `game/` with this branch's `game/native/`): PASS, 22 of 22 sessions identical every field (140,876 fields compared, 0 mismatches, 0 bad bytes).

## Round 5, U6-platform-threads (branch `native/r5-U6-platform-threads`, from `native/loop`)

Assignment: the four thread mains (`rumble_thread_main`, `dma_thread_main`, `audio_thread_main`, `sound_cmd_thread`), the pak units (`pak_system_init`, `pak_is_disabled`,
`pak_entry_alloc`), `hw_ai_init`, and the platform layer paths of the pak / rumble calls. All eight were converted in earlier rounds and carried NOCASES. **Now PASS in `converted.tsv`
(lane `r5-U6-platform-threads`); NOCASES 98 to 90, and `vec3_length` is no longer NOSRC (PASS).** Recorded on a reference tree (the merge base `c6757b7a` plus the `PP_CALLREC` files `pp_registry.c`, `pp_rt.h`,
`core.c`, `runtime/Makefile` of this branch); cases are targeted seeds whose result the unconverted port records (`seed_cases.py`), then `--perturb 24`, `--mutate --per 12 --archive`.

| function | cases (seeds) | mutants killed | notes |
|---|---|---|---|
| `pak_is_disabled` | 321 (39) | 2/2 | 41 perturbed variants left out: a port outside 0 to 3 whose table word the original read (`evidence/r5-U6-skips.tsv`) |
| `pak_entry_alloc` | 671 (80) | 2/2 | every first-free index 0 to 63, full pool, hole patterns |
| `hw_ai_init` | 346 (27) | 1/1 | the allocation hook word 0x80038018 is a `dc-const` (the native code names the target, `resource_alloc_init`, directly) |
| `pak_system_init` | 138 (9) | 2/2 | the callee effects of the 64 `list_insert_before` calls are declared by a model in the seed |
| `dma_thread_main` | 387 (21) | 1/1 | thread main |
| `audio_thread_main` | 886 (57) | 7/7 | thread main; every message kind, the clock wrap at exactly 14400.0 |
| `rumble_thread_main` | 1,371 (70) | 9/10 (1 equivalent counted by the tool, 1 survivor) | thread main; `level <= 0` to `< 0` survives: the table word of level 0 is `0x0000` in the shipped data and a seed cannot put another value there (the harness image holds the words the reference touched, and the reference never reads the table at level 0) |
| `sound_cmd_thread` | 6,637 (531) | 11/11 (1 equivalent) | thread main; the 414 message cases of `r3_B2_sound_cmd.py` wrapped into the thread's receive, alone and in 120 disjoint pairs |
| `vec3_length` | 11,925 (533) | 5/5 | was NOSRC: the seeds name the registry entry of the file (origin `g`), the hand port of `hand_adapters.c` is not involved |

**How a thread main gets cases.** A thread main never returns, so no call can be recorded and the harness had no way to end one. New: `dc-park:` in the header of the converted file (or `DC_PARK=1`, or `--park`):
a case is the thread's work for a message sequence (the declared log is each `osRecvMesg` with the message word it stores, then what the thread does with the message); the case ends at the first blocking `osRecvMesg`
(flag 1) the log has no answer for. The harness leaves the function there with `longjmp`, takes it as a return with no value and compares as for any case (words, no stray write, calls made). The reference run does
the same and closes its record: `pp_cr_park_finish` in the `PP_CALLREC` part of `game/runtime/pp_registry.c` (`pp_registry.o` without `PP_CALLREC` is byte for byte the previous one, md5 compared). Any other call
beyond the log is still an extra call. `dc.py` also gives the header flags to the coverage run of `--mutate` (without them each case of a thread main ran to its time limit). Documented in `tools/native/README.md`.
The seeds of the four thread mains are `tools/native/targeted/r5_u6_{rumble,dma,audio,sound_cmd}_thread_main.py` (`r5_u6_rumble_thread_main.py` generates the expected call log from a model of the C and the reference accepted all 70).
Two native changes came out of it: the received message word of `audio_thread_main` and `sound_cmd_thread` is a host `u32` local (the harness applies a callee's recorded write to a local as a word; the byte array in N64 order did not
take it), and `pp_thunk_sound_cmd_thread` makes the heap records the command slots name (thunk glue, as `snd_cmd_handle`'s thunk did in round 3); `rumble_thread_main` indexes `paks` with `NAT_IDX`.

**Platform layer (`platform_test`: 699,890 checks, 0 failed; was 695,536).** New sections: `osContInit` (all 256 slot configurations, missing status array and bitpattern pointer), `osMotorInit` (channels -1 to 4 against the four slot kinds,
a failed call leaves the record alone), `__osMotorAccess` (not initialised, channel out of range, device replaced or removed after the init, seven flag values, no sink, the log's limit of `NAT_RUMBLE_LOG` and the small buffer),
`osPfsRepairId` (no record, bad channels, no pak, valid id untouched, every id byte damaged, blank pak), `osPfsAllocateFile` (the refusals in the order the call checks them, sizes 1 to 123 pages, the directory entry byte for byte,
NULL names, every identity field, the first free slot, holes in the page chain, zeroed pages, nothing else changed, DATA_FULL before DIR_FULL), the thread calls without a check before (re-create, start of a non-stopped thread, stop of a
runnable thread, destroy of the running thread, priority of a parked thread, yield turns, `osGetThreadId/Pri` of a named thread) and `nat_post_event` for all 15 events. The checks found one defect: `osPfsAllocateFile` with `nbytes` near
INT_MAX wrapped (`nbytes + 255` in 32 bits under `-fwrapv`) and allocated a file with no pages; it computes in 64 bits now (the old file fails 5 checks on the new test, the new one none). The header comment of `nat_platform.h` said the
rumble log keeps the last events; it keeps the first `NAT_RUMBLE_LOG` and counts the rest (comment corrected). `tools/native/core_tests.sh` passes as a whole (ser_test 4 random images 0 bad bytes, 7,147 ranges; nested, tree, heap, res, sample, codec_check).
The model, generator and serializer are unchanged, so `ser_test` and the 22-session round trip were not re-run beyond `core_tests.sh`.

`callee_interfaces.tsv`: 3 rows at `convert` (`trk_scenery_cull`, `pak_ghost_entry_add`, `pak_ghost_save`, none a libultra shim), 7 `platform` rows; `callee_interfaces.py` reproduces the table unchanged.

## Round 5, U7-mutation-bar

The four functions below the V3 bar after round 4 now clear it (`tools/port/report.py` counts, mutants at `--per 40` for `ai_drive` and `update_model`, `--per 12` for `road` and `trk_road_tube`):
`ai_drive` 28 of 28 (12 survivors recorded in `equivalent_manual.tsv` with reasons: clamps and floors that store the boundary value over itself, and two zero-sign cases shown unreachable; raw 28/40),
`update_model` 37/39 = 95%, `trk_road_tube` 10/12 = 83%, `road` 8 of 8 (the four clamp survivors are equivalent; raw 8/12, entry unchanged). Diffcheck PASS: `ai_drive` 2,370 cases, `update_model` 552, `road` 397, `trk_road_tube` 1,277.
Seed generators: `tools/native/targeted/r5_ai_drive.py` (float32 model of the function; exact boundaries of every float comparison; 500 random scenarios), `r5_ai_drive_tires.py` (appends the two tire-flag words that the original does not
read at difficulty 2 and 3, so `dif < 2` against `<=` is visible), `r5_update_model.py` (callee log derived from the tested fields), `r5_trk_road_tube.py` (includes the round 4 family; seed_cases keeps one targeted file per function).
The seeds need the reference tree (`git archive` of main plus the four `PP_CALLREC` files) and `diffcheck` with the callee files as `--extra` for `update_model`.

## Round 5, U1-render-chain (code phase; branch `native/r5-U1-render-chain`)

Code only; diffcheck, mutation, seeds and the G-ram comparison run once at the end (owner decision). All six functions of the entry are native C
(`native/types.h`): `render_display_list`, `scene_node_model_draw`, `scene_walk`, `render_view`, `ui_frame_draw`, `trk_scenery_cull`.

- Records: `DlRect`, `NodeLights`, the scene node members `lights`, `mode`, `light`, `tex[4]`, `rect`, `clip`, `pal` (`models`), `SceneBox` / `SceneBoxTable`, the
  texture and palette tables typed with the loader's `NlTexture` / `NlPalette`, the display-list head `FrameHead` (viewport, vertex, projection, look-at and identity
  matrices of the frame block), `ui_ia_color` (the format-3 colour of the sprite draw, 0x8011ED08) and the per-frame vertex buffer `vtx_buffer`
  (`VtxRec[2][3200]`, output to the RSP like the frame block, not state; `vtx_cursor` runs through the one of the frame).
- `render_view`: poly list drawn through `poly_records` / `poly_vertices_k`; every display-list word is written through `gfx_emit` and the helpers of `nat_gbi.h`
  (`gfx_pipesync`, `gfx_geometrymode`, `gfx_othermode_l/h`, `gfx_setscissor`); the libultra and math callees take native pointers (`pp_guOrtho`,
  `pp_guPerspective`, `pp_guLookAtF`, `pp_guMtxIdent`, `mat3_*`, `vec3_mul_mat3`, `mtx_rot_to_fixed`, `billboard_yaw_mtx`), listed `dc-direct`.
- `ui_frame_draw`: the sprite slots are the `input_buffer` / `ui_sprites` records; image and palette words are resolved through the address map to the loader's
  texture and palette objects. A slot with flag 0x80 stays a computed registry call (`pp_call_v` on the function word of the slot): its targets are the HUD callbacks of
  the slot setters, which have no dispatch table yet.
- Harness glue (`nat_render_glue.h`): the thunks of the chain open the frame block, the vertex buffer of the frame, the cameras' viewport and scissor records, the
  textures and palettes the poly list and the sprite slots name, and put the pointer words back at close.
- Tree fixes the earlier attempt of this entry left open (it had retyped the texture and palette tables, `scene_boxes`, the scene node words and dropped the
  `unk_801403DC` block): the dependents (`poly_record_set`, `res_palette_find`, `MBOX_FindTexture_Err`, `car_model_tables_init`, `res_slot_fixup`, `car_model_build`,
  `crash_effect`, `track_prop_sound_init`, `car_paint_palette_build`, `model_bbox_vertices`, `nat_track_u6.h`, the lucent-flag users, `options_defaults_init`) now build.
- Builds: `game/runtime` library (production ports, registry, native state, stubscan link), `game` library, and a syntax check of the 1172 files that include
  `native/types.h` / `native/nat*.h`.

## Round 5 integration (branch `native/r5-integration`, code only)

Merged: `native/r5-B1`, `B2`, `B3`, `B4`, `U2-ghost-slots`, `U6-platform-threads`, `U7-mutation-bar`, `r5-U1-render-chain-cont`, the U3 tip (`worktree-wf_326f5cca-97d-2`), U4 (`d707ea2d`), U5 (`9ca07320`). Generated files (`types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md`, the unblock tables, `schedule.*`, `shape_check.*`) are regenerated from the merged `heap_types.spec`.
Spec conflicts decided: `PakEntry` takes the U2 members (`samples` +36, `image` +40; U3's `w36` / `data` renamed in its code), `PakNote` the B3 members (`func_arg` +12 for U3's `func2`, `ext_name` +52 for U3's `ext`, `name` 18 bytes; `image` / `bound` live on `PakEntry`), `GhostHeader` the U2 members (`ident_a` / `ident_b`). The road boxes (U1 `SceneBox` table) and the model nodes (U4 `ModelNode`) are the same 104-byte records: `SceneBox`, `SceneBoxTable` and the typed `scene_boxes` are dropped, `scene_boxes` stays the generated word and `trk_scenery_cull` reads `ModelNode` records made at their N64 addresses (a heap table and per-node objects would overlap in `nat_obj_at`). `scenery_first` (U1) replaces `unk_80149D90.unk_0` in `model_node_tree_create`.
`converted.tsv`: new rows and rows of files changed since `native/loop` are NOTRUN; the single test pass fills them in. Builds: game/runtime lib and stubscan, game lib, `-fsyntax-only` over every file that includes `native/types.h` or `native/nat*.h`. No tests run.

## Final switch (branch `native/all`, from `native/loop` 55a31d9b; code phase, no test suite run)

**What the switch is.** The game's state is the native state of `game/native` from power-on on. The image (`gc_rdram`) stays as the *residue*: the bytes no member or
object of the model holds (kernel objects at their ROM addresses, hardware words, heap payload bytes that are no record, display-list bytes). Code that still thinks in
addresses (the hand ports of `game/boot`, `game/frontend`, `game/race`, ... and the thunks of the converted units) reads and writes through an address view of the native
state; converted code uses the members directly.

- `game/native/native_ser.c`, "live memory view": `nat_attach(rdram, scratch)`, `nat_boot_import()` (the roots take their first values from the power-on image once),
  `nat_attach_enable()`; `nat_mem_r8/16/32`, `nat_mem_w8/16/32`, `nat_mem_read/write/zero/copy`, `nat_mem_snapshot` (the residue with every member and object exported over it:
  what the HLE renderer, the mixer and the hashes read). A word is served by the member or object that holds it, else by the residue (one bit per word says which: 256 KB).
  Typed pointer members written by address get their target object made from the live bytes (`import_ptr_typed`). Objects are made from the live bytes before their claim moves
  the homes (`obj_create`); the arena has a prefix per object (O(1) `nat_obj_n64`), a host-sorted index (`nat_map_n64` of an interior pointer is a binary search), zeroing on
  free and reuse through a quarantine. The harness paths are unchanged: everything new is behind `g_live` (set by `nat_attach`), `gc_mem_ops` is NULL until then.
- `game/core/core.{h,c}`: `gc_mem_ops` (NULL: the mirror is the memory); `gc_r*` / `gc_w*` / `gc_read` / `gc_write` and the `pp_ld_*` / `pp_st_*` / `pp_copy` / `pp_zero` of `pp_rt.h`
  dispatch through it once it is set. `boot_res.c`: resource and section loads go through `gc_write` after the attach (`put_res`); `boot_res_power_on` attaches and imports at the
  end of the power-on. `os_shim.c` (PI DMA) and `physics_host.c` (car copies) use bounce buffers under it.
- Resources: `res_load` already had its end-state form (`nat_res_fill` into the block the destination word names); `nat_res_fill` now takes the data from the resources folder
  (`arr_8011B5BC` offset, `arr_8002E580` length for a raw copy, the decoded file for LZSS / DEFLATE: the extractor stores decoded bytes) when no store was filled. The block is the
  residue (`nat_map_host` of an address no member holds is a residue pointer, no longer a token), and the words of it that a member or object holds take the bytes
  (`nat_mem_write`). Byte views of resource data (`nat_bytes_view`, MusyX `mxr_ptr`) are residue pointers (`nat_residue`: synchronised first, zero copy) instead of 256 KB copies.
- Locals handed to callees that still take an address: write-back stack cells (`nat_cell` is a copy of one word that is synchronised whenever the word is touched, so there is no
  flush at the end of a registry call and no thread ownership), pseudo addresses of locals (`nat_local_slot`: one counter for every translation unit, above the scratch at
  0x80840000 so no thread stack is hit), a "local" run reads and writes aligned words and halfwords as host values (struct members), any other run holds bytes in N64 order, and a
  host pointer that is no object of the state gets a 256-byte alias window when it is turned into an address (`nat_alias_n64`, the 16 most recent). `nb_view` keeps a ring of 64
  views in the direct call path (no thunk ends them) and lets them overlap. `frame_submit_and_poll_inputs` keeps its message record until the reply arrived.
- The native state is part of `libgamecore_ported.a` (`runtime/Makefile` `NATIVE_LIB_DEPS`: layout, serializer, heap, resource fill, host, save loader, `title_pos_calc`,
  `viewport_setup`); `tools/playable/run` no longer compiles the serializer itself. `track/track_collision.c` (the emulated copy of units that are native now) and the
  snapshot-path hand ports of `trk_edge_near` / `trk_grid_descend` in `gcb.c` are gone from the library (the Mac link failed on the duplicate symbols). `gcb.c`:
  `mirror_copy` composes the native state over the residue (HLE snapshots, boot image, hashes), the mixer gets that image.
- Suites: `game/native_branch.sh` and every `native_defer*` / `native_mixed` use are removed (oracle, oracle_loop, oracle_musyx, oracle_ui, oracle_vehicle, oracle_world,
  boot smoke, crash, race x5 stages, physics, render x4, `test_fe10.sh` skipped kinds): they run in the test pass. The six ROM-vs-port oracles run the ROM in mipsi on the
  image; they link the native state now and will need their own import step where they compare memory (the Test phase will say).
- Development aids: `GC_FATAL_BT=1` (backtrace at a fatal), `PLAYABLE_DUMP_THREADS=1` (thread states at a timeout), `PLAYABLE_REACH=1` (ports reached, first-reach order and counts, printed
  at the end), `--trace` (thread states at the end).

**Builds (measured, `-j2`, build dirs under /tmp/native-all, deleted afterwards).** `game/runtime` library, `game` library, the headless runner link (`tools/playable/run
--build-only`), the Mac app (`cd Rush2049-Mac && ./build.sh`: "Build complete"), `-fsyntax-only` of `tools/native/harness/dc_main.c`, `state_native.c`, `state_identity.c`.

**The one run (`tools/playable/run --fields N`, resources folder of the main checkout).** The game boots through the whole spine on the native state: boot, idle, main, scheduler,
loader, sim, audio (MusyX project data loaded, `sndPushGroup` x4, the AI thread streaming, the sound command thread consuming scheduler messages: 597 audio tasks in 600 fields),
`game_late_init`, profile and heap init, `game_loop`, `playgame_state_change`, `init_state_begin`, `frame_submit_and_poll_inputs`, `frame_event_dispatch` (x79); game state goes 0xFFFFFFFF -> 1
(field 23) -> 2 with `frames=1` (field 25). **It does not reach the title screen.** The game thread dies in `nat_font_attach` (`text_font_tables_refresh` thunk, called from
`text_draw_wrapped`): the glue reads the first word of the font slot's data as the bank address (`data.bank = nat_peek_u32(slot->p0C)`) and gets 0xC09B2780 (slot 7) / 0xED000000 (slot 0),
which is no address: the glue was written against recorded session images and was never run on the data the folder gives. The same kind of mismatch is to be expected in the other
thunks that build views from resource words (`nat_font.h`, `nat_nb.h` views, `nat_render_glue.h`, the profile views of `nat_thunk.h`): each is harness glue that the switch has
to replace by the loaders' typed objects (`nat_res_load`, `nl_*`), which the converted callers do not use yet.

**Left (exact reasons).**
- Title screen not reached (above). Needed: the font bank and the other resource-word views replaced by typed loader objects, or the real layout of the words they read re-derived; each fix is a
  rebuild of every unit that includes the changed header (the Makefile tracks only `pp_rt.h`: `touch` the includers).
- About 87,000 lines of hand-written, address-based code stay as they are and run on the address view: `game/boot` (spine, scheduler, libultra, pak, inflate, frontend / menu / players / mode
  screens), `game/frontend/fe10_*.c` and `fe_t3_gen.c` (48,559 lines), `race/race.c` and its siblings, the physics hand ports, `render/rdl_*.c`, `core/*`. They were never schedule units;
  converting them to typed state is a separate body of work (`converted.tsv` has no row for them).
- The kernel (threads, message queues, timers) is `boot_os.c` on objects at their ROM addresses (residue / members through the view), not `nat_platform.c`: the converted units still name
  queues and threads by address (`rom_osSendMesg(0x80152770u, ...)`).
- Direct calls: 1,594 `pp_call*` lines (923 `pp_call_v`, 534 `pp_call_i`, 32 `pp_call_f`) remain registry calls through thunks; the switch did not rewrite them to direct typed calls.
- Unverified by any run: every converted unit other than the ones the boot reached (see the reach list of `PLAYABLE_REACH=1`: 247 ports in the 100 fields run), the race, the front-end screens past the
  first text draw, the Mac app at run time (it builds; it was not started), audio / video output through `gcb.c`'s snapshot path.

### Final switch, continuation (debug runs of the headless runner, no suite run)

The runner (`tools/playable/run`, resources folder of the main checkout, key scripts of `tools/playable/scripts`) was used as a debugging aid; no diffcheck, mutation, G-ram, `run_all.sh` or oracle suite was run. What the runs showed and what was changed:

- **Font bank (the title screen blocker).** The glue had registered the font slot's data word as a host struct (`NatFontSlotData`) and the nested attach of a second thunk read it back through the address view as bytes, so `0x80279BC0` came back as `0xC09B2780`. The attach/detach glue is gone: `game/native/nat_font.c` makes the `NlFontMetrics` of a font block from its bytes on first use (`nat_font_bank`), keeps them (48 entries) as pointer-only map entries (`"map"` foreign runs: no byte of the block comes from them, they do not count as claims), writes the kerning row addresses into the block's glyph records as the original did, and drops them when `heap_free` releases the block (`nat_heap_free_hook`) or `res_load` loads a font again (`nat_font_forget`). The thunks keep one call (`nat_font_attach()`) that makes a test state's `text.bank` / `text.glyphs` addresses into objects (no live view: stale entries of an earlier state are dropped first).
- **Foreign hooks.** `nat_foreign_n64` was one pointer that `gfx_frame_begin`, `nat_nb.h`, `nat_thunk_buf.h` and `musyx_native.h` each overwrote, so the hooks of the others vanished after the first frame (a client record of `osScAddClient` then became a 256-byte alias window that a later alias evicted). `nat_foreign_hook_add` keeps every hook.
- **Resource fill.** `nat_res_fill` decodes the file into a buffer of its own and writes it through the view (`nat_mem_write`): the destination pointer of `res_load` can be a host object standing on part of the block, and the old `memcpy` into it overran into the neighbouring root (resource 48 overwrote `rec30`). Resources 6..8 (the MusyX banks) call `nat_exclude_roots`: 1,240 roots of the recorded session (`unk_801A0760` ... `unk_801B42B6`, the same bytes) lie over the three banks, nothing refers to them by name, and their words are residue now (`mxr_ptr` syncs 256 bytes instead of 256 KB: the 256 KB sync made every song step take seconds).
- **Chunk tables.** `res_chunks_init`, `res_chunks_rebase` and `lookup_with_output` read and write the words of the resource block through the view at once (`nb_get_u32` / `nb_put_u32`); they used `nb_view` copies that a direct call never flushed, so the relocated entry offsets were still file offsets when `res_chunk_find` (a registry call) read them, and every texture table address was `0x0003E2D8`-like.
- **Local runs.** A byte array handed to an address callee is `nat_local_bytes` (bytes in N64 order; `nat_local_addr` stays for structs and arrays of words, whose aligned words are host values); `raw_w8` no longer treats a pseudo address above the scratch as a stack byte. The rumble thread's client record and message words have pseudo addresses of their own (`0x8081A5F0` was a word of some thread's stack).

Measured (headless runner, `--fields N`, resources folder of the main checkout, one run each):

| run | result |
|---|---|
| 600 and 3000 fields, no input | exits 0; state 0x40000000 (title) at field 206, 290 / 1490 frames, 0 stubs |
| `title_menu.txt`, 1200 fields | exits 0; states 0x4 (field 302), 0x10 main menu (field 362); 592 frames |
| `menu_options.txt`, 2500 fields | exits 0; state 0x200 options (field 462); 1243 frames |
| `race.txt`, 2400 fields | dies at field 603 in state 0x100 (the car select screen, `fe_car_model`): see below |

**Open at the end of this continuation.** `car_model_build` (frontend car select) creates its scene nodes with `texframes[resource_index + k].tex_id_0` as the node id; the ids are `0xFFFF` (not found), so the first node looks free, the next `scene_node_create` takes the same slot and links it as its own child, and `scene_node_show` recurses until the stack ends. The lookup that fills the ids (`car_model_ids_lookup`: `sprintf` into a frame buffer, then `res_record_find_by_name` on it) builds names whose first word is byte-swapped (`3RACFRAME...` for `CAR3FRAME...`); the cause is not found yet (the same functions read the frame buffer through cells, the `sprintf` thunk writes it byte by byte). Also: `stack_hw` of the runner summary is 0x3C00 / 0x3C00 from the main menu on (the shadow stack high-water mark reaches its size; not looked at).

### Final switch, second continuation (race load and the first racing frames, runner as a debugging aid, no suite run)

The headless runner was used again to find faults; no diffcheck, mutation, G-ram, `run_all.sh` or oracle suite was run. Changes, in the order the runs found them:

- **Typed loader objects for OBJS slots** (`game/native/nat_res_typed.c`, `nat_res_typed.h`; hooked in `res_slot_fixup` and `res_load`): after the original's fixup of the block's words, `nat_res_typed_attach` loads the resource file again with `nl_res_load` at the block's address (flags and mirror state of the original loader) and `model_tabs[slot].ptr`, `arr_80151AE8[slot].first`, `arr_80138670[slot].pal` point at the loader's `NlModel`, `NlTexture` and `NlPalette` arrays (pointer-only `"map"` foreign runs; the words of the block stay the memory view's). The objects go when the slot loads again (`nat_res_typed_drop`), when `heap_free` releases the block (heap free hook chain) or when another resource stands on the block (`nat_res_typed_forget`).
- **The car select name lookup** (the byte-swapped key): `car_model_ids_lookup` builds the name in a local byte array (`nat_local_bytes`). The key still came out swapped because `nat_map_n64` took the first registered host run that held a pointer, and a 256-byte pointer alias made earlier (`nat_alias_n64`, host-order words) shadowed the exact run of a local made after it. `nat_map_n64` now takes the smallest run. Car select passes; the race loads.
- **Pseudo-address slots**: `nat_local_slot` and the pointer aliases share 16 slots; when none is free the oldest alias goes (a live local never does), and the fault dumps what holds the slots.
- **Display lists and texture lists of a freshly loaded block** (`res_slot_fixup`): `dl_relocate` and `dl_image_addrs_rebase` ran on a host pointer to the block (`nat_map_host`), which for a block whose words are members is the member storage in host byte order; they now run through the thunks' windows (bytes read through the view, changed words written back).
- **Several record types over the same bytes** (`native_ser.c`): the level object pool is a `LevelObject` root array, a `Target` to the venue code, an `AnimObj` to the camera code. Objects cannot overlap, so in the running game a record type that finds another at its address takes the bytes over: the older object's members go to the image, it turns dormant (its host stays valid and mapped by `nat_map_n64`, `nat_obj_n64`; the host index counts dormant views), and the new one is read through the older one first. A dormant view is read again in place when a caller asks for that type by address (`nat_obj_at`). A typed pointer member whose target type differs from the object at the address gets a dormant view of the target type (`dorm_view`, read once per import round; pointers in cycles). A typed pointer to the start of an element of a root array of the same record type names that element (`root_elem_is`), no object is made over it. A record that starts inside the span of an older one ends the older claim there; a record whose span reaches an object that starts inside it is trimmed. `nat_obj_free` frees the object at the address and every dormant view of it. These paths run only in the running game (`g_live`); the harness paths are as before.
- **Slow gathers**: `find_home` finds the element of an array member by division (it walked the elements); `trk_poly_test` reads the 512 KB vertex table only at the vertices its decoded indices name (the thunk gathered 65,536 vertices per call, each word through the address view: one race load took more than ten minutes).
- **Limits of the harness thunks removed**: `NewMultiBlit` sizes its descriptor table by the count (it faulted above 64; the race HUD has 89); `AnimateTraffic` reads the in-game halfword of a slot past `cars[]` from the memory that follows the array, as the original did (the radar names slots 6 to 15); `race_car_object_hit_test` hands the shape tests the player as a four-byte local in N64 order (the slot of the original's frame was only written by the harness); a registry port without a function faults with its name.
- **Runner summary**: `stack_hw` was 0x3C00 because the first word of each thread's slice is the entry frame of the thread below; the scan starts 16 bytes in. The value is 0x2F0 now.

Measured (headless runner, resources folder of the main checkout, `--fields N`, one build; the three menu runs are the same numbers as before this continuation):

| run | result |
|---|---|
| `title.txt` 3000 fields | exits 0; title at field 206; 1490 frames; 0 stubs; stack_hw 0x2F0/0x3C00 |
| `title_menu.txt` 1200 fields | exits 0; main menu 0x10 at field 362; 592 frames; 0 stubs |
| `menu_options.txt` 2500 fields | exits 0; options 0x200 at field 462; 1243 frames; 0 stubs |
| `race.txt` 2400 fields | car select (0x100, field 602), race load (0x40000), pre-race state 0x80000 at field 682 are reached on every run; the run then ends at field 689 in the first racing frame (state 0x200000, 343 frames) with a float-to-integer fault in `scene_mtx_instance`: see below (before the sanitizer fixes below the faults differed from run to run: a freed loader array, a released pseudo address, an audio assertion) |

- **Address-sanitizer build** (library built with `make GC_BUILD_DIR=... CC="cc -fsanitize=address -fno-omit-frame-pointer" lib`, the runner linked by hand with the same flag): two faults. `obj_create` read the live bytes of a record with the trimmed claim as the buffer length while the import reads the whole span (heap overflow read); the buffer is the span now. `nat_res_typed_drop` freed the loader arrays while scene node records (`ModelRec.tex[k]`) and the scene glue still held host pointers into them (use after free; the runs differed with where the allocator put things). The dropped resources now wait in a quarantine of 16 (`nat_res_typed.c`) and the slot's own table pointers go back to the bytes of the block at once. After this the library and the runner are sanitizer clean up to the first racing frame, and six runs of `race.txt` end identically.

Measured after the last change (headless runner, one build, six runs of `race.txt` 2400 fields): all six end at field 689 in state 0x200000 (the first racing frame, 343 frames) with the same fault, a float-to-integer fault in `scene_mtx_instance`. The `title_menu.txt` run gives 592 frames, main menu at field 362, stack_hw 0x2F0.

**Open at the end of this continuation.** The first racing frame draws a level object whose matrix is wrong. Printed at the fault: scene node id 36878 (bank 36, record 14), flags 0x20, matrix of the pool element at 0x8014E104 (`0.866025 -0 nan -2.8e-45 1 -0 -0.5 -0 0.866025` and `1 -0 nan -2.8e-45 1 -0 0 -0 1`): the diagonal and two cosine terms are right, the other words are not (a NaN, a denormal and signed zeros where zeros and a sine term belong). These are the `AnimObj` matrices of the path-animated level objects (`anim_object_start`, `anim_path_reset`: keys read through `anim_scene_key`, `quat_to_mat3`), written through the `Target` / `AnimObj` views of the same pool bytes (the dormant views of this continuation are the first suspect, then the key words). Not found yet. The other unfinished items of the previous continuation are unchanged: the hand-written address-based code (about 87,000 lines) is not typed, the kernel objects are at their ROM addresses, 1,594 `pp_call` lines are not direct calls, the Windows build and the app's audio and video path are not built or run, the oracle suites need their import step.

## Rest of the conversion, lane L01 (branch `native/rest-L01`, from `eada6c12`; audio and boot#4; code only, build only)

Measured with `tools/native/rest_plan.py` over the 27 files of lane L01: address uses 517 to 202, `#define`d state addresses 41 to 38.

Rewritten to end-state native C (state through the model, typed pointers, locals for frame slots, direct calls to the native callees, no `pp_ld_` / `pp_st_` / `pp_call_*` / `CI` / `CV`):
- audio: `voice_buffers_free` (45 to 0; typed `snd_buffers` pointers, `pp_heap_free_locked`), `music_stop`, `audio_shutdown`, `audio_thread_main` (the frame callback is `pp_snd_audio_frame`, the one target of the audio-frame dispatch set), `car_model_ids_lookup`, `car_model_tables_init`, `car_paint_palette_build` (palette read from `NlPalette.colors`, big-endian halfwords), `car_scene_slots_init`, `profile_track_option_set` (loader checksum, `pp_pak_note_mark_dirty`), `venue_placements_spawn`, `video_options_title_box_set`.
- boot: `boot_menu` (157 to 0), `boot_mode` (102 to 0), `boot_frontend` (140 to 0): the frontend overlay's menu rows, SELECT MODE records, constants, texture names, screen flags and handles are model blocks now (spec lines at the end of `heap_types.spec`: `MenuRow` / `menu_rows`, `ModeRecord` / `mode_records`, `menu_consts`, `menu_fade`, `menu_names`, `mode_consts`, `mode_names_text`, `startup_*`, `title_*`, `after_title_*`, `cheat_codes`, `menu_row_names`, `mode_names`, `mode_enabled`, `menu_row_enabled`, `fe_ovl` / `fe_ovl_803B4638` members for the scalars, `video_title_format`); `fe_marker_follow` takes `f32 *` for the speed and the coordinate.
- Spec changes were added only; the generated files were regenerated. The roots a spec struct replaced (`menu_rec`, `unk_803B93xx`, `unk_803B8xxx` strings and similar) have no user outside L01 (checked against the removed externs); the identity transform of the rows is the code constant `identity[9]` plus `unk_801141B0` (the zero vector the sound code also uses) for the position.

Left, with the reason:
- `boot_gfx` (25 uses): the sound manager's pools (`snd_sources.table`, 0x44-byte records; the events pool, 0x3C-byte records; the three list heads at 0x80143FF8 / 0x80144020 / 0x80144C50 and 0x80149808 / 0x80149860) have no record types in the model (members are `u32`), `pp_list_insert_before` takes typed shadows its thunk builds from `u32` link words, and the gfx thread is created on model blocks (`unk_80034F00`, a fixed stack address). It needs the pool records in the spec and `list_insert_before` / `heap_block_use_count_adjust` taking them.
- `audio_thread.c` (24) and `audio_task_submit.c` (3): the scheduler's task record and queues (`OSSched`, `OSScTask`, `0x8002E8E8`, `0x80155238`) are converted in lane L08 (`boot_sched.c`); `audio_thread.c` is the mirror-side host driver of those records. Both follow the native scheduler.
- `boot_res.c` (10): the resource folder loader writes cartridge sections into the mirror (`pp_p`, `pp_zero`); it is replaced by the loaders (`game/native/loaders`) at the switch, not rewritten.
- The `#define`d platform addresses of `audio_init.c`, `audio_thread_main.c`, `audio_thread.h`, `sound_cmd_thread.c`, `game_late_init.c`, `car_model_appearance_set.c`, `car_models_quads_create.c`, `musyx_rsp.h`, `test_audio.c`, `boot_overlay.c` (queues, thread objects, stacks, the scheduler, the task buffers): they name platform objects (`OSThread`, `OSMesgQueue`, stacks) that the platform layer (`nat_platform.h`) owns.
- Remaining registry calls in converted files, each a callee without a native-typed interface: `NewMultiBlit` (descriptor tables are ROM data read by address), `viScheduleTick` (boot adapter only), `ui_box_create` / `ui_box_move` (the group type differs between the two callees), the heap lock calls of `video_options_title_box_set` (the text lock queue is a model block, not an `OSMesgQueue`), `pp_sign_extend_call` (takes the row transform by address).
- Not run (owner decision): diffcheck, mutation, G-ram, `run_all.sh`.

## Rest of the conversion, lane L02 (branch `native/rest-L02`, from `eada6c12`; code only)

Lane L02 of `tools/native/rest_plan.json`: `game/frontend/fe10_mainui.c` (5 functions: `fe_mainui_frame`, `fe_mainui_board`, `fe_mainui_setup`, `fe_mainui_clear`,
`fe_mainui_close`), `fe10_plydraw.c` (`fe_players_draw`), `fe10_ptcird.c` (`fe_cir_draw`, `fe_cir_standings`). All 8 functions are native C (`native/types.h`): no `pp_ld_` /
`pp_st_` / `pp_call_*` / `CI` / `CV` / `F(` and no 0x80xxxxxx `#define`; `tools/native/rest_plan.py` counts 0 uses in the three files (512 before: 296 + 134 + 82). Diffcheck, mutation
and G-ram are not run (owner decision: one pass of tests at the end); the only check is the build.

- State: a board row of the name-entry board is a `ResultsRow` (the same 64-byte record as a results list row; `mat` +12 added: the matrix and the position +48 are the `Xform`
  `scene_node_create` is handed); the four boards are `results_rows[p * 17 + k]`; the players screen's panel is `PlayersPanel` (22 `ResultsRow`), `players_panels[p]`; the list
  layouts are `MenuLayout` (`players_layout` 0x803B5D0C, `board_layout` 0x80112A98: unit, scale, pitch, x0, top, bottom, depth, dist); the per-player flags of both screens are
  named arrays (`panel_built`, `player_substate`, `panel_snap`, `panel_slide_speed`, `row_slide_speed`, `rows_enabled`, `rows_visible`, `cursor_row`, `confirmed`, `car_row`,
  `name_pending`, `dialog_open`, `board_snap`, `board_slide_speed`, `board_row_slide_speed`, `has_duplicates`, `controls_changed`); `mainui_ready`, `mainui_blit` (`Blit *`),
  `mainui_done`; the background descriptor tables of the board are `BlitDesc` roots (`board_blits_race` 81, `board_blits_solo` 21, `board_blits_multi` 41); the circuit screen has
  `circuit_models_built`, `circuit_list_scale`, `circuit_kind`, and `box` is a typed `arr_80116DE4_t *`.
- `ResultsLayout` is rebased on the first word of its 24-byte record (0x80113EE0, `box_x` +0: the x of the box the board makes for each player; `y`, `width`, `height`, `x`, `box_y`
  at +4 .. +20): the name-entry board reads `box_x` of the same record the results screen reads the rest of. The four files that named the old placeholders follow:
  `game_results_exit.c` and `results_menu_row_blit_update.c` (`mainui.layout_depth` / `unk_80112A9C.unk_0` to `board_layout.depth` / `.scale`), `controls_map_apply.c`
  (`arr_80139300` to `controls_changed`), `mainui_ncols_update.c` (`arr_80113E8C[nplayers].unk_0` to `results_layout[(nplayers - 1) * 4].height`, the same word).
- Constants: the float and colour words of the original's data (the angles 2 pi, pi / 2, pi, 4 pi, the scales, the marker positions) are literals checked bit for bit against the
  words of the running game; the strings are literals ("BUTTON_SELECT", the 11 object names of the board rows, the "%s %s" family, "DEL"), taken from the language resource through
  `nat_str_entry`; the identity matrix is a local constant; `sprintf` is `nat_sprintf`; the message buffers are locals.
- Callees are direct calls on typed pointers (`pp_text_*`, `scene_node_*`, `mat3_*`, `pp_NewMultiBlit`, `pp_ui_box_create`, `RemoveBlit`, `pp_MBOX_FindTexture_Err`,
  `pp_res_record_find_by_name`, `ctrl_map_entry_valid`, `pp_controls_map_apply`, `pp_profile_controls_default`, `title_pos_calc`, ...). Open interfaces, all outside this lane: the
  texture value of `scene_node_tex_set` and the owner of `scene_node_create` are N64 addresses (`nat_map_n64` in one helper each); `ui_box_move` takes a file-local group of blits
  (built from the box record's handle words with `nat_ptr`); `fe_cir_str_908/988/a28/ae0` (lane L05, `fe10_ptcir.c`) are called as `(u8 *buf, s32 p)` and are still defined with `u32`
  buffer addresses there; `ctrl_map_entry_valid` takes the binding rows as `ControlRows` over `ctrl_config` (four rows in the model: a player of port 4 faults at the bound).
- Names of blocks shared with converted files outside the lane keep the generated placeholder (renaming them edits those files): `arr_8014A0F8` (column cursor), `unk_8015418C`
  (board active), `arr_80149DA8` (duplicate marks), `arr_80154618` (board built), `lang.unk_0_0` (last resource slot + 1), `unk_80156994` (expansion pak), `text_801146BC`,
  `gShadowTextureId` (the six circuit standings records, `id_vj_id`), `gPlayerInputEnabled` (the 55 driver names).

## Rest lane L06 (branch `native/rest-L06`, code only)

Files: `game/frontend/fe10_video.c`, `fe10_trackdraw.c`, `fe10_ptpak.c` (20 functions: 2, 3 and 15). Code phase only (owner decision): no diffcheck, mutation or G-ram run; the check is that the three objects and the 1,183 files that include `native/types.h` / `native/nat*.h` compile.

- Address uses (`tools/native/rest_plan.py` counting) before / after: 499 / 0 (`pp_ld_*` 321 / 0, `pp_st_*` 163 / 0, registry calls 15 / 0), `#define`d state addresses 29 / 0. The only literal N64 addresses left in the files are the registry rows (`PPPortInfo`).
- State: the VIDEO screen reads `video_options`, `video_options_slot_active`, `video_nodes[k].pos` (the title anchor is node 11) and the language tables; the SELECT TRACK draw callbacks work on `Blit` and `fe_ovl_track_rows` (label record k, value record k + 21); the pak manager screen state is three records (`fe_pak_overlay`, `fe_pak_page`, `fe_pak_list`). The display-list words go through `gfx2d_emit`, the text through the native `pp_text_*` callees, the format strings are C literals (`pp_text_sprintf` with `RdlArg`), every frame buffer is a local array.
- Spec additions (`heap_types.spec`, sections "rest lane L06"; no member or root that another file uses is renamed or removed, the 1,183 files that include the native headers still compile): `video_adjust_box_height`, `video_adjust_box_width`, `fe_ovl_track_rows` count 42 and member `x` (the anchor triple), `track_select_title_anchor`, `track_arrow_pos`, `track_arrow_blit_name`, `fe_pak_overlay`, `fe_pak_page`, `fe_pak_list`. Generated files regenerated.
- Kept as they are (shared names, renaming needs the owners of the other files): `video_options.adjust_on_1B8` / `adjust_on_1BB` (`video_options_screen_setup.c`, lane L13), `unk_8011AD60.unk_0` / `unk_4` (the box record words; `car_models_quads_create.c`, lane L01, uses the same root), `unk_8015698C`, `unk_8013F1D8`, `unk_80142724`, `unk_80142726`, `unk_80150EFC`, `unk_80156994`, `unk_803BA908`, `unk_803BA7EB`, `unk_80140800` (address word read by `results_screen_step.c`), `shown_3B7714`, `cursor_3BA85A`, `options.unk_21` / `unk_24`, `EffectNode.unk_14`, `gViewportStruct.unk_0`.
- Not reducible to typed pointers before the platform switch: `pak_note_open` (the pfs object is embedded in `paks[port]` at +0xC and the file-state slots follow it, the libultra calls and `pak_error_box` take N64 addresses; the file name / extension of a file-state slot have no native member and are read and written in windows), the heap image of a note (`pp_heap_handle_alloc` handle word, payload words, `rom_memset`), the text lock queue and the pak lock queue objects (`rom_osRecvMesg` / `rom_osSendMesg` on `nat_map_n64` of the queue block), the track names of the first track-select row (words of ROM data without a native home, `arr_8011A8D8`), the `RenameBlit` name words, and the blit callback word (`animfunc`, the registry address of `fe_pak_draw`).
- Behaviour notes for the test pass: `fe_pak_box_cb` takes no argument (the prompt box poll is called with none) and uses the selected controller; the ghost lists are walked as `ProfileRef` / `ProfileSlot` links in `profile_note_create` (the entries are the profile slots), the id words of both ghost lists are note handle addresses read through `nat_map_host`.

## Rest conversion, lane L12 (branch `native/rest-L12`, from `eada6c12`; code only)

Code only; diffcheck, mutation and G-ram run once at the end (owner decision). Files of lane L12 in `tools/native/rest_plan.json`: `frontend/fe10_attract.c`, `frontend/fe10_trackframe.c`,
`input/{fe_screen_dispatch,frame_callbacks_run,prompt_box_update}.c`, `input/input.h`, `battle/{battle_apply_damage,battle_round_text_draw,battle_scorch_place}.c`, `memory/{res_load,tree_insert,tree_walk}.c`.

- `fe10_attract.c` (`anim_object_update`, `att_rot`, `att_pos`): end-state C on `AnimObj` / `AnimCtl` / `AnimScene` / `AnimKey` (the keys through `anim_scene_key`), named scene, key and mode flags
  (proposals taken from what the code does with them), the effect-node, sound, collision-body, scene-node and quaternion callees called directly. Spec: `AnimKey.speed` / `.duration`, `AnimScene.linked`,
  `AnimObj.frame` / `.frame_first` / `.index`.
- `fe10_trackframe.c` (eight functions of the SELECT TRACK screen): rows, venues, carousel, transforms (`Xform`), the light and the venue display list / vertex blocks are typed records; the matrix, blit,
  scene-node and resource callees are called directly. Spec (all in the `lane L12` blocks at the end of `heap_types.spec`): row members `matrix`, `x` and 42 records, venue members `x_off`, `y_off`, `matrix`
  and 20 records, `TrackLight`, `TrackVenueDl`, the list and name transforms, the pointer globals of the venue blocks (`track_vertex_block`, `track_dl_block`, `track_vertex_src`, `track_dl_src`,
  `track_venue_name`), the overlay's f32 tuning values under names from their use (`track_list_*`, `track_sky_*`, `track_highlight_*`, ...), the four row-text resource names and the owner records of the venue sounds.
- `prompt_box_update.c`: the text, sound, input and prompt-box callees are direct; the joiner and title-format strings of the main segment's data are arrays (`prompt_join_mode_*`, `prompt_player_fmt`).
- `battle_scorch_place.c`: `prim_alloc` and `poly_record_set` are direct on `scorch_vertices` / `scorch_fade` (the battle overlay's data) and `poly_records` indices; `record_set_flag_8000` is direct.
- `fe_screen_dispatch.c`, `frame_callbacks_run.c`, `tree_walk.c`, `tree_insert.c`, `battle_round_text_draw.c`: callees direct; the callbacks are function pointers (`snd_voice_rank_apply`, `snd_priority_cmp`,
  `text_pulse_update`: the one target each of the recorded sessions and of the static call sites).
- Direct calls are written `NAT_CALL(registry call with the N64 operands, direct call)`: the first argument runs only under the harness (`nat_stage.h`) and vanishes at the switch.

Measured (`rest_plan.py` counting rules, the twelve files): address uses (`pp_ld_*`, `pp_st_*`, `pp_copy`, `pp_zero`, `pp_p`, `pp_call_*`, `CI(`, `CV(`, `F(`) 489 before, 16 after: 11 of the 16 only run under the harness
(8 in `NAT_CALL` replay arms, 3 in the `static` helpers `replay_v0`, `replay_prim_alloc`, `replay_poly_record_set` that only those arms call) and 5 are real registry calls (listed below); `#define`d 0x80xxxxxx addresses
62 before, 45 after (all in `input.h`). Builds: `game/runtime` library (1172 port objects, 91 hand objects) with `-j2`, clean; no test run.

Left, with the reason:
- `input/input.h` (45 address defines): read by `input/input.c` and `input/test_input.c` (the stand-alone controller module on the core memory, not lane files); they go with that module.
- `fe_screen_dispatch.c`: the twelve front-end overlay screen handlers (0x8038.... to 0x803A....) exist only as ROM code (no C function): one registry call on the entry address (`fe_overlay_screen`).
- `battle_apply_damage.c` (`battle_kill_credit`): the only implementation is the core-memory hand port (`battle_adapters.c` / `battle/src`), no native function; `battle_round_text_draw.c`
  (`text_sprintf` 0x800B4360): a ROM-only variadic with no port; `prompt_box_update.c` (`sprintf`, the libultra queue lock) and `battle_round_text_draw.c` (queue lock): libultra / libc routines without a native function.
- `battle_scorch_place.c` `trk_surface_probe`: its native form takes the grid, polygon table and lists that the thunk gathers (no direct call with the state alone).
- `fe10_attract.c` `pool_node_remove`: takes the pool and node by their link words (`nat_links.h` shadows), the model has no typed pool.
- `prompt_box_update.c` thunk: the poll callback is a ROM overlay routine called by the address the caller passes (one registry call in the thunk).
- `fe10_trackframe.c` `fe_track_venue_draw`: the fourth byte of the vertex colour word is stale frame data in the original (the caller's saved register); it starts as the recorded frame held it
  under the harness and as 0 in the end state, so the first vertices of a model differ in alpha there. `fe_track_light`: a venue value of 0x13 or more indexes `battle_state.fog` past its 19 entries (`NAT_AT` faults; the original read the next bytes).
- The `track_*`, `scorch_*` and `prompt_*` globals are new names in a region (the front-end overlay, 0x803B....) that lanes L04, L06 and L14 (`fe10_track.c`, `fe10_trackdraw.c`, `fe10_tracksetup.c`) also model: the specs must
  be reconciled at integration, one name per address.

## Rest of the conversion, integration (branch `native/rest`, from `ecb96d5e`, the switch; code only)

**Merged.** `native/rest-plan`, `native/rest-L01` .. `native/rest-L16` and `native/rest-fe`, in that order (18 merges). Conflicts and how they were decided:
- `plans/native-conversion.md`, `tools/native/heap_types.spec`: both sides kept (the lanes appended their blocks). `types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md`, `native_raw.tsv`: regenerated from the merged spec after every merge (`gen_native.py`: 12,985 roots in the first run, 12,957 at the end, 3,143 structs).
- L01 `car_model_ids_lookup.c`: the lane's version. L13 `race_adapters.{c,mk}`: every race unit that a lane made native is registered from its own file (`pp_info_race_*`), the includes of the old hand copies are gone. L15 `hud/NewMultiBlit.c`: the lane's `BlitDescriptor` table, allocated by the count as the switch had it. `native/rest-fe`: `lib.mk` loses the `fe_*` translation layer and `hud/hud.c`; the L16 edits of `fe_draw_main_menu.c`, `fe_draw_mode_select.c`, `fe_mode_select.c`, `fe_ram.h` applied to the moved test-only files without a conflict.
- No register-file or CPU-emulation code in the game library: checked by script over the 1,363 sources the game compiles (lib.mk, ports.mk, the adapter lanes and their `.mk` sources, the runtime and shim sources, the native-state sources): `FeCpu`, `fe_r8/16/32`, `fe_w8/16/32`, `c->r[`, `mipsi_*`: 0 hits after `boot_res.c` lost its development-interpreter branch (it probed for `mipsi_call` with `dlsym`). The R4300 interpreter, the ROM fallback, the differential oracle and the survey tool moved to `game/runtime/test/` (references in `game/*/test*.sh`, `tools/`, the runtime Makefile updated), the old core-memory unlock ports to `game/unlocks/test/`, the physics fixture tools to `game/physics/test/tools/`.

**One name per address (the integration the lanes asked for).** 74 spec roots lost their bytes to another lane's root of the same address (`gen_native.py` reports them: `GEN_SPEC_LOST=1`). Decided by renaming the code of the losing lane to the surviving name and deleting its spec line:
- car select (L05, L07, L09, L14, L15): 25 plain arrays and globals to the L05/L02 names (`car_choice`, `car_list`, `car_confirmed`, `car_row_cursor`, `car_select_slot_car`, ... `players_*` to `cursor_row`, `confirmed`, `player_pad`, ...), 14 more (`circuit_*` to `cir_*`, `car_select_ready` to `car_select_open`, ...), `car_boxes`, `car_rows`, `players_panels` (22 `ResultsRow` a player), `records_rows` (the 3D screen rows, `ScreenObject` and `ScreenRow` were the same record), `car_stat_bars` (StatBar), `track_level_saves`, `players_profile`, `players_boxes`, the option tables (`car_*.defaults` and `.current`; `choice` / `chosen` / `default_` are gone), `CarSelectModel` members (`paint_r/g/b`, `tyre`, `wheel_front/rear`), `TrackVenueDl`, `WheelLimitsRear`, `ResultsBox` (`centre_x`, `centre_y`).
- string pools: `car_select_text` (645 bytes from 0x803B83CC) and `cir_text` (407 bytes) end where an L01 table starts, the names that lay inside them are offsets of the pool (`players_text` grows to 72 bytes and holds the panel title).
- the track select screen: the 48 row records stand on `fe_ovl_track_rows` (the title anchor is record 42, the list transform and spin are record 43), the L12 `track_list_xform` / `track_list_spin` globals are those words; `tick` (0x8002EB64) is `sched.retrace_count`; the pending VI mode change is element 3 of `gViewportOffsetXExtra`; `voice_req_free_list` starts at its list header (0x80146138), `cheat_codes` has 22 records (the main menu code is record 21), `main_menu_blit` / `mode_select_blit` / `title_blit` / `startup_blits` / `after_title_blits` are `BlitDescriptor` roots (a pointer to the first member of `fe_ovl` maps to the record base: the table could not be a member there).
- `gen_native.py`: a spec `global NAME ADDR RECORD` takes its bytes before generated roots (`MenuLayout` lost `scale` and `pitch` to `fe_ovl` members).
- `tools/native/end_state_audit.py` (copied from the workflow assets) counts every compiled source as prod (lib.mk, ports.mk, adapter lanes, runtime and native-state sources), counts core-memory accessors (`gc_r*`, `gc_w*`, `PP_FRAME_ROM`, `NAT_FRAME_ADDR`) as addr, native bridge forms (`nat_map_n64`, `nat_local_*`, `nat_cell`, `nb_*`, `lk_*`) as bridge, call sites of the registry macros of `rom_calls.h` as macrocall, the residue and `pp_scratch` as image.

**Finished from the lanes' leftovers.** `unl_cheat_code_step` (called by `fe10_cheats.c`, defined only by the old core-memory port) is native (`unlocks/unl_cheat_code_step.c`); the hand-port copies `unlocks/cheats.c` and `unlocks/unlocks.c` left `lib.mk`; `modes/pak.c` and `modes/stunt.c` left `lib.mk` (the app merge found them redefining `pp_pak_err_map` and the two stunt detectors of native units); `nat_audio_task_submit` (called by the converted `hw_task_submit`) is in `native/nat_audio_task.c`, taken out of `nat_platform.c` (that file duplicates `os_shim.c` and is not in the game library yet); `NAT_CALL` is its direct call at the switch (305 uses in 76 files collapsed, 72 harness-only staging statements and the `NAT_HARNESS()` branches removed); registry call macros of callees that have a native function with the same arity and a plain thunk are direct calls (552 sites in 397 files, each site compiled with `-Werror=int-conversion -Werror=incompatible-pointer-types`; 554 sites that did not compile cleanly stay registry calls); `ui_box_move` takes a box record (`pp_ui_box_move_record`: L05 and L15 passed a record where the callee took a group of blits); the box handles stored as 32-bit words are `nat_map_n64` of the created box (`options_title_box_place`, `audio_options_title_box_set`, `video_options_title_box_set`); `gcb.c` took `HUD_A_RACE_TIME` and `RACE_ROAD` as local constants (L13 and L15 removed `hud/hud.h` and the `RACE_*` constants).

**Builds (measured, `-j2`/`-j4`, build dirs under `/tmp/native-rest*`, deleted afterwards).** `game/runtime` library (1,173 port objects, 98 hand objects, 18 shim objects), `game` library (`make -C game lib`), the headless runner link (`tools/playable/run --build-only`), `-fsyntax-only` of `tools/native/harness/dc_main.c`, `state_native.c`, `state_identity.c`.

**Run (headless runner, resources folder built from the ROM in `/tmp/boot-build6-game`, no suite).**

| run | result |
|---|---|
| `title.txt` 900 fields | exits 0; title (0x40000000) at field 206; 440 frames; 0 stubs; stack_hw 0x190/0x3C00 |
| `title_menu.txt` 1200 fields | exits 0; main menu (0x10) at field 362; 592 frames; 0 stubs |
| `menu_options.txt` 2500 fields | exits 0; options (0x200) at field 462; 1243 frames; 0 stubs |
| `race.txt` 2400 fields | car select (0x100) and the select-track screen run; the run dies in `fe_track_venue_models` -> `road_data_load` -> `gate_cross_indices_update` -> `race_road_length` (`race.c`, L13): `native array index out of range` 492 |

Faults the runs found and that are fixed above: the voice request free list passed as the address of its second word, `(u32)` of a box pointer, `ui_box_move` on a record, strings handed to registry text callees as alias windows (`text_draw`, `text_draw_wrapped` call `pp_text_width` / `pp_text_draw_string`), `main_menu_blits` mapped to the base of `fe_ovl`.

**Address view: what is left (measured by `tools/native/end_state_audit.py .`).**

```
class               addr       cpu  dispatch    bridge       lit      name      goto     image macrocall
prod                1519         0        96     14019      6735      5253        53       143      4811
header               210         0      1210      2413      3813      2014         0       131      1249
generated              0         0         0         1     12955   1708812         0         0         0
runtime-other          0         0         0         0         0         0         0         0         0
other                 94         0         0         4       843       211        20         5        47
test               10443     72705      2690      2551     12129      9196      4632       357        76
```

Measured with the extended script: `cpu` is 0 in every class except test (the interpreter is only under test directories). `addr`, `dispatch` and `image` are not 0 in prod, header and other. What stays, by file (hits of addr / dispatch / image; the sources are hand-written code on the emulated memory or on registry addresses that no lane converted):
- the kernel and boot spine on emulated kernel objects (`boot_os.c` 110, `boot_libultra.c` 76, `boot_spine.c` 121, `boot_pfs.c` 186, `boot_inflate.c` 172, `boot_online.c` 37, `boot_gfx.c` 26, `boot_res.c` 12, `audio/audio_thread.c` 23), `race/race_load.c` 118, `core/core.c` 46 + 18 image, `core/os_shim.c`, `runtime/shims/shims.c` 77, `runtime/pp_registry.c`, `native/native_ser.c` (the address view itself: 38 addr, 22 image), `render/rdl_live.c`, `rdl_interp.c`, `rdl_tmem.c` (display lists and the mixer read the image). Their native replacement is the platform layer (`nat_platform.c`: threads, queues, timers, pak, controllers, audio hand-off; it duplicates `os_shim.c` symbol for symbol, so the two cannot be linked together and it is not in the game library yet) plus the typed loaders; the 428 `rom_osSendMesg` / `rom_osRecvMesg` call sites and the objects at ROM addresses they name (queues, threads, the scheduler's clients) must move to typed queues first.
- hand ports on core memory in the game library and in the hand-adapter lanes: `input/input.c` 209, `debugmenu/debugmenu.c` 75, `modes/ghost.c` 49, `objects/texanim.c` 31, `physics/helpers.c`, `physics_host.c`, `ai_driver.c`, `anim_path.c`; `modes/stunt.c` (80) and `modes/pak.c` (14) are out of `lib.mk` and still files of `game/modes`.
- the registry itself: `rom_calls.h` (1,200 macro definitions), `pp_rt.h`, `records.h`, `state.h`, `pp_call_*` (96 prod sites), 4,811 uses of the registry macros of which 1,200 have a native function with the same arity (their thunks need arguments that are typed pointers; the sites pass N64 address words from model members that are still `u32`), the rest call ROM-only libultra / libc routines and converted units whose thunks present shadows (`list_*`, text pools, `nb_*` windows).
- not done in this run, with no technical obstacle found: replacing those 428 queue calls and the kernel, converting `input.c` / `ghost.c` / `texanim.c` / `debugmenu.c` / `race_load.c` / the boot files to the model, the typed `u32` link words, the mixer and renderer inputs. Mixer: `gc_mixer_render_task` still renders from RDRAM bytes while `hw_task_submit` now hands native `AudioBlock`s to `nat_audio_task_submit`: no sink is registered by `gcb.c` yet, so the app produces no audio until the mixer reads those blocks.
- open fault found by the runs and not fixed: `race.txt` (above).


## Rest round 2, plan (branch `native/rest2-plan`, from `native/rest` 2e353bc3; code only, nothing run)

`python3 tools/native/rest2_plan.py` (`--root DIR` measures a `git archive` export of a commit) writes `tools/native/rest2_plan.json`: the audit, every remaining addr / cpu / dispatch / image hit by file and function, the ROM functions without a C definition, the callees that still take or return an N64 address, the registry call sites, the u32 link words, and 16 lanes of whole files. The run measured `native/rest` exactly (an export of the commit), not the working tree.

**Audit table** (`end_state_audit.py`, now importable; a compiled source named `*_check.c` was classed as test, five prod files: `road_node_walk_check.c`, `voice_playing_check.c`, `race_car_reset_check.c`, `player_conditional_check.c`, `race_all_finished_check.c`; compiled sources are prod whatever their name; addr / cpu / dispatch / image are unchanged, prod bridge 14,019 -> 14,058 and macrocall 4,811 -> 4,821):

```
class               addr       cpu  dispatch    bridge       lit      name      goto     image macrocall
prod                1519         0        96     14058      6746      5281        53       143      4821
header               210         0      1210      2413      3813      2014         0       131      1249
generated              0         0         0         1     12955   1708812         0         0         0
runtime-other          0         0         0         0         0         0         0         0         0
other                 94         0         0         4       843       211        20         5        47
test               10443     72705      2690      2512     12118      9168      4632       357        66
```

Outside the test class: addr 1,823 (57 + 10 + 2 files), cpu 0, dispatch 1,306 (1,200 of them are the macro definitions of `runtime/rom_calls.h`), image 279. Every file with a hit is in a lane; the lane totals reproduce the audit (addr 1,823, dispatch 1,306, image 279, macrocall 6,117).

**ROM / overlay functions without a C definition.** Reached through the registry or by address (1,352 addresses: the `rom_calls.h` macros used by non-test code, the literal addresses of `pp_call_*` / `CI` / `CV` / `fe_t3_*`, the static targets of the computed calls, the 1,194 targets observed in the 22 sessions): 0 have no registration; 1,619 addresses are served (generated and hand ports, boot / overlay entries, the shim table; one is a shim with no PPPortInfo, `sprintf`). Of the 1,662 live ROM functions (`tools/coverage/data/functions.csv` minus `dead.tsv`) 59 have no registration and are called by nothing in the game: 8 have their C inside a parent definition (7 battle functions, `highscore_entry_anim`), 4 are compiler support routines (`__udivdi3`, `__ashldi3`, `__muldi3`, `__floatundisf`: the C operator), 19 are named only by the hand kernel / shim sources (work folded into another function: `osViInit`, `__osPopThread`, `__osProbeTLB`, `guOrthoF` ...), 28 appear nowhere (`osViModeTableGet`, `__osSpDma`, `__osTlbInit`, `osPiGetAccess` ...). The 51 that are not inside a parent are the kernel lane's to write (`rom.no_c_definition.functions` lists address, name and disposition). Ten shim-only entries (`viUpdateTime`, `viGetTimeToDeadline`, `sprintf`, `osCreateMesgQueue`, `osWritebackDCache`, `bzero`, `sinf`, `cosf`, `osVirtualToPhysical`, `sqrtf`) have C in `runtime/shims/shims.c` with address interfaces.

**Callees with an N64-address interface** (`iface.callees`: 204 functions outside the address view, 112 address-view primitives in `core`, `pp_rt.h`, `native_ser.c`, `nat_*` bridges; method in the JSON: integer parameters used as the base of `pp_ld_*` / `pp_st_*` / `nat_map_host` / `nat_mem_*` / `gc_r*` ..., integer returns of `nat_map_n64`, callers by name plus the macro / literal call files of the ROM address). 13 have a typed function that exists (`nat_platform.h`, the C library): their callers switch in their own lanes and the final lane deletes the old callee; the other 191 are inside one lane with all their callers (checked: no caller outside the lane except files of the final lane). Registry call sites: 4,752 macro sites + 48 literal sites over 886 callees, 733 of them to callees with an address interface. u32 link words: 604 `nat_map_host` / `nat_ptr*` sites, members in `link_words`.

**Lanes** (weight = 3 x (addr + dispatch + image) + 2 x macrocall + bridge / 2 + 8 per address-interface callee; deleted registry files weigh 1):

| lane | content | files | weight | addr | dispatch | image | macrocall | bridge | iface callees |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| L01 | hub callees (typed interfaces for callees with many callers) and all their callers | 130 | 6390 | 576 | 42 | 13 | 1427 | 2022 | 79 |
| L02 | kernel and boot onto the platform layer; ROM functions that have no C definition | 19 | 1636 | 329 | 8 | 4 | 94 | 209 | 40 |
| L03 | hand ports on core memory to the model | 62 | 2139 | 485 | 5 | 36 | 137 | 318 | 16 |
| L04 | files of frontend, save | 55 | 995 | 3 | 1 | 0 | 345 | 490 | 6 |
| L05 | files of frontend, hud, camera | 83 | 988 | 0 | 2 | 1 | 310 | 701 | 1 |
| L06 | files of render, camera | 68 | 986 | 8 | 1 | 34 | 308 | 466 | 1 |
| L07 | files of render, track | 81 | 993 | 0 | 0 | 5 | 320 | 596 | 5 |
| L08 | files of objects, track, physics | 86 | 990 | 6 | 5 | 12 | 284 | 674 | 2 |
| L09 | files of physics, race | 74 | 978 | 12 | 11 | 3 | 290 | 623 | 1 |
| L10 | files of race, battle, cars, hud | 72 | 980 | 2 | 8 | 12 | 220 | 581 | 23 |
| L11 | files of audio, ai, race, cars | 107 | 990 | 5 | 0 | 19 | 241 | 744 | 8 |
| L12 | files of audio | 141 | 992 | 0 | 0 | 1 | 243 | 926 | 5 |
| L13 | files of audio | 154 | 990 | 0 | 0 | 3 | 197 | 1174 | 0 |
| L14 | files of save, audio, libc | 99 | 990 | 0 | 0 | 0 | 246 | 851 | 9 |
| L15 | files of math, memory, inflate, unlocks | 136 | 996 | 6 | 2 | 3 | 201 | 993 | 8 |
| L16 | address view, registry and platform link-in removal (after every other lane) | 72 | 2851 | 391 | 1221 | 133 | 1254 | 5107 | 112 |

L01 is one component: the five hub callees without a typed alternative (`pp_text_sprintf`, `pp_scene_node_tex_set`, `heap_free`, `scene_node_create`, `pp_heap_block_use_count_adjust`) and the 130 files that call them (35 frontend, 21 audio, 15 boot, 12 memory, 10 render ...); removing those five leaves no component above 44 files. The component is 26 % of the weight and cannot be split under the rule that a callee and all its callers change in one lane. L02 holds the boot / kernel files not in L01, `audio_thread`, `race_load`, `libultra` and the 51 functions to write. L03 holds `input`, `debugmenu`, `modes` (`stunt.c` and `pak.c` are not built: delete or move to `modes/test/`), `texanim.c`, `anim_path.c`, `physics/helpers.c`, `physics_host.c`, `ai_driver.c`. L04..L15 are directory lanes packed to about 990. The open fault of `race.txt` (`race.c`, `gate_cross_indices_update.c`, `road_data_load.c`) is in L11 together with the mixer (`mixer.c`, `audio_out.c`); the display-list files `rdl_*.c` are in L06. L16 runs after L01..L15: it deletes the address view, the registry (`rom_calls.h`, `records.h`, `state.h`, `registry_prod.c`, `pp_registry.c`, the hand tables), `core/os_shim.c` and `runtime/shims`, links `nat_platform.c` into the game library and registers the audio sink of the app bridge.

## Rest round 2, lane L01 (branch `native/rest2-L01`, from `native/rest2-plan` 2e353bc3; code only, build only)

The plan files were committed first (8b2a5bee: `rest2_plan.py` / `.json`, `end_state_audit.py`, `audit_summary.json`, this document). Measured by `tools/native/end_state_audit.py` over the 130 files of the lane (the `lanes[L01].files` of `rest2_plan.json`), before and after:

| | addr | dispatch | image | bridge | lit | name | macrocall |
|---|---|---|---|---|---|---|---|
| before | 576 | 42 | 13 | 2022 | 1748 | 1201 | 1427 |
| after | 575 | 42 | 13 | 1927 | 1675 | 1185 | 1063 |

Whole tree, same script: prod macrocall 4821 to 3998, header macrocall 1249 to 782, header dispatch 1210 to 761, header bridge 2413 to 1503 (the dropped macro definitions). Real uses of the registry macros (a name followed by `(` in a file that includes `rom_calls.h` and does not `#undef` it: 503 in the lane, 2,655 in the tree) are the number that measures the registry: the audit counts every occurrence of the name, direct calls of a same-named native function included, so a macro leaves the count only when it is deleted.

Done:
- `tools/native/drop_dead_macros.py`: 449 macros of `rom_calls.h` that no source uses as a macro (every occurrence is in a file that `#undef`s it, or in a file that does not include the header) are deleted, with the matching `#undef` lines of the lane (names in `tools/native/dead_macros_dropped.json`). `rom_calls.h` now defines 750 macros, each with a real use (the second scan strips comments: a first version skipped lines that start with `*`, which are dereferences, and dropped `gate_route_cross_find`; the compile check found it, it was restored).
- Heap lock: `nat_heap_lock_take()` / `nat_heap_lock_give()` (`native/nat_host.h`, on the native one-token queue `nat_heap_lock()` that `nat_host.c` already had) replace `rom_osRecvMesg(0x80152770u, 0, 1)` / `rom_osSendMesg(0x80152770u, 0, 0)` in all 27 files that took the heap lock (lane files and the heap files of other lanes: a lock that is never contended behaves the same whichever queue holds it); `heap_system_init` creates the queue instead of `rom_osCreateMesgQueue(0x80152770u, 0x801527A0u, 1)`.
- Text display lock: `nat_text_lock_take()` / `nat_text_lock_give()` on `nat_text_lock()` (same file) replace the registry calls on `0x801461D0` / `arr_801461C0[4]` in 19 lane files (`tools/native/text_lock.py`); `game_late_init` creates it; `fe10_pt_text.h` loses `text_lock_queue()`. `boot_online.c` is a boot-layer file on `state.h` types that cannot include `nat_host.h`; its lock calls stay.
- `directize.py` also takes natives that carry the ROM name (no `pp_` prefix: `scene_node_hide`, `scene_node_show`, ...), adds the `#undef` they need, and detects an existing declaration only at the start of a line: 361 registry call sites in 56 lane files became direct calls (11 kept: the arguments are N64 address words).
- Matrix callees: `tools/native/typed_direct.py` calls `mat3_tilt_x` / `mat3_turn_z` / `mat3_rotate_x` / `mat3_rotate_y` / `mat3_scale` / `mat3_scale_rows` / `mat3_copy` on the typed matrices (`(f32 (*)[3])(row->mat)`) instead of `nat_map_n64(...)` words: 29 sites. `tools/native/typed_libc.py`: the identity copies `rom_memcpy(nat_map_n64(m), c_identity | 0x8011418Cu, 36)` are `memcpy(m, identity, sizeof identity)` with the file's constant 3x3 identity (a 36-byte f32 copy has the same bytes on both layouts; copies of records keep their registry call because the byte count is the N64 layout's) and `mat3_copy(&c_identity[0], ...)` reads `identity`.
- Text callees on typed buffers and strings: `audio_options_draw`, `audio_options_slide_draw`, `options_screen_draw`, `results_player_panel_anim`, `hud_coin_icons_draw`, `options_title_box_place`, `audio_options_title_box_set` call `pp_text_draw` / `pp_text_width` / `pp_text_strcpy` / `pp_options_row_draw` with the local `u8` buffers and `nat_str_entry` strings; their `nat_frame_local` / `nat_local_release` registrations of those buffers are gone (`tools/native/frame_text.py` for the mechanical ones).
- `MBOX_FindTexture_Err`: 15 registry sites in 7 files call `pp_MBOX_FindTexture_Err` (typed name, a temporary for the id halfword that no caller reads; `tools/native/typed_mbox.py`).
- Cache maintenance (`osInvalDCache` / `osInvalICache`, no-ops of the platform): 8 calls deleted.
- Tools: `tools/native/syncheck.sh` (`-fsyntax-only` with the pointer/int diagnostics as errors, for the files a rewrite touches).

Build (measured, `-j2`, `/tmp/native-rest2-L01`, deleted afterwards): `tools/playable/run --build-only` from a clean directory (the `game/runtime` production library with the native sources, the runner link), and `-fsyntax-only` of `tools/native/harness/dc_main.c`, `state_native.c`, `state_identity.c`: no error. Nothing run.

Left, with the exact reason:
- addr 575 / image 13 / dispatch 42: 542 of the addr hits are the kernel and boot spine on emulated kernel objects (`boot_inflate` 172, `boot_spine` 121, `boot_os` 110, `boot_libultra` 76, `boot_online` 37, `boot_gfx` 26): they run the scheduler, the pi/si queues, the inflate state and the thread objects at fixed addresses, and their native replacement is `nat_platform.c`, which is not linked yet (it defines the names `core/os_shim.c` defines: the final lane swaps them) and whose typed objects (`OSThread`, `OSMesgQueue`, `OSPiHandle`) have no spec roots for the fixed-address ones; converting them without that swap changes which object the boot code and the registry shims see.
- 503 real registry macro uses in the lane: 59 queue calls (`osSendMesg` / `osRecvMesg` / `osCreateMesgQueue` on the pak, sound command, scheduler, gfx and pi queues, 31 + 28 + 19) need typed `OSMesgQueue` roots and the platform swap above; `osCreateThread` / `osStartThread` (24) the same; `scene_node_create` / `heap_alloc` / `heap_alloc_top` / `heap_free` / `heap_poison` / `heap_block_use_count_adjust` (the hub callees, 70 sites) take payload and object addresses as `u32`: the heap hands out N64 addresses of the residue image and `models[].obj` / `ResSlot.p0C` / the pool link members are `u32` words, so a typed interface needs those members retyped in `heap_types.spec` and the generated `types.h` regenerated with every user of the members in every lane changed in the same commit; `NewMultiBlit` / `RemoveBlit` / `ui_box_move` / `ui_box_create` / `list_insert_before` / `res_record_find_by_name` (47) take descriptor tables and group handles by address with the same cause; `text_draw` / `text_width` / `options_row_draw` / `text_strcpy` sites that remain (`results_standings_stunt_draw`, `fe10_trackdraw`, `video_options_names_layout`, `results_standings_text`) pass `u32` string words from `arr_*` tables of ROM string addresses and call `text_ellipsize_to_width` / `results_cell_box_draw` on frame addresses.
- bridge 1927: 1,308 of the hits across the tree are the `pp_thunk_*` / `pp_info_*` / `PPArg` / `PPRet` of each ported function. They stay: `tools/native/harness/dc_main.c` finds a function through `dc_find(addr)` -> `PPPortInfo` -> thunk, so the thunks are the entry of the per-function verification of the Test phase; the registry entries go with the last lane. The rest are `nat_map_n64` / `nat_local_*` / `nat_ptr` on `u32` link words (`link_words` of `rest2_plan.json`).
- name 1185 (376 distinct names in the lane): `unk_*`, `arr_*`, `fe_<address>` function names and `<struct>_<address>` roots. A name needs the meaning of the datum; the lane has no source for them beyond the comments of the files, and 227 are used only inside the lane, so they can be renamed together with their spec roots in a naming pass (`rename` of spec root, `types.h` regeneration, one commit); that pass was not made here.
- lit 1675: the N64 address literals are the same string tables, queues and ROM entry points as above and leave with them.
## Rest round 2, lane L02 (branch `native/rest2-L02`, from `native/rest2-plan` 2e353bc3; code only, build only)

Lane L02 of `tools/native/rest2_plan.json` (19 files: boot, audio threads, resource chunk and slot fixup, `race_load.c`, two libultra helpers). The plan commit (`rest2_plan.py`, `rest2_plan.json`, `end_state_audit.py`,
`audit_summary.json`, this file) is the first commit of the branch. Measured with the plan's own counters over the 19 files (`rest2_plan.measure`), before -> after: addr 329 -> 329, dispatch 8 -> 8,
image 4 -> 3, macrocall 94 -> 62, bridge 209 -> 204.

- Direct calls: `UpdateBlit` in `blit_hide_callback.c`, `callback_init.c`, `struct_callback_init.c` (the `nat_map_n64(blit)` words are gone); `snd_master_volume_queue` in `sfx_flag_set_effects_volume.c`; the voice,
  music, sound-frame and sound-node callees of `sound_cmd_thread.c` (`pp_voice_request_*`, `pp_voices_stop_all`, `pp_music_stop`, `pp_snd_cmd_music_fade_handle`, `pp_sound_frame_update`, `pp_snd_node_free(node)`);
  `bv_mode_build` and `viewport_scale` in `viewport_setup.c`; the eleven scalar-argument callees of `race_load_venue`; `pp_snd_pre_nmi` and `pp_dma_list_next` in `audio_thread.c`.
- `boot_vi.c`: the `osSetIntMask` pair around the VI mode build is removed (the platform scheduler switches threads at blocking calls only).
- `design_decisions.tsv`: 59 rows for the ROM functions that have no C definition: 4 `c-operator` (libgcc), 2 `typed` (`guOrthoF`, `guPerspectiveF` are in `native/nat_host.c`) and `__write_exponent` (`nat_sprintf`),
  `platform` rows for the libultra kernel, TLB, thread-queue and device functions (none is reached by game code; the services are `nat_platform.c`; native code has no CPU status, TLB, cartridge or RSP registers), 8
  `inside-parent` rows.
- Build: `make -j2 -C game/runtime lib` (1,173 port objects, 98 hand objects, 18 shim objects) and the link of the headless runner (the link step of `tools/playable/run`) pass; no test suite was run.

Not converted, with the reason:
- `boot_pfs.c` (addr 186): its entry points are the callee side of the registry for `osPfsInitPak` ... `osMotorInit`; the callers (`save/pak_*.c`, `input/rumble_init_all.c`) pass `nat_map_n64(ctl) + 12` (the OSPfs embedded in the
  pak control record) and buffers by address. The typed callee is `nat_platform.c` (`OSPfs *`, host pak image); using it needs the pak record's `pfs` member typed in the spec (its `queue` word is a host pointer there)
  and the callers changed with it, then `boot_pfs.c` and `boot_pak.c` are deleted. That change is across `save/` and `input/` files that are not in this lane.
- `audio_thread.c`, `sound_cmd_thread.c` (queue and scheduler calls), `race_load.c` (`res_request` / `lookup_with_output` / list calls): the queues and the scheduler client are kernel objects at ROM addresses;
  `rom_osSendMesg` / `rom_osRecvMesg` / `osScAddClient` take their addresses until the kernel objects are typed `OSMesgQueue` roots and `nat_platform.c` replaces `core/os_shim.c`; the list callees keep u32 link words in the model.
- `race_load.c` (addr 118): the slot words, chunk iterators and ghost records it writes (`0x80143A10`, `0x801497C0`, `0x801526DC`, the ghost header and list tables at `0x80140A18`, `0x80142530`, `0x80140AF8`, `0x80140B28`) have no
  roots or record types in the spec, and `res_request` has no typed native callee.
- the 15 thunks and `PPPortInfo` records of the small files stay: the blit callbacks, `frame_callback_add`, `title_pos_calc`, `viewport_setup`, `osAiSetFrequency`, `dcache_create_dirty_range` are reached by ROM address from
  data tables and from other lanes' registry macros until those callers are direct.
## Rest round 2, lane L04 (branch `native/rest2-L04`, from `2e353bc3`; frontend and save, 55 files; code only, build only)

Code phase: diffcheck, mutation, G-ram and `run_all.sh` are not run. The plan files (`tools/native/rest2_plan.py`, `rest2_plan.json`, the updated `end_state_audit.py` and `audit_summary.json`) were staged in the plan worktree and are not in this branch; the lane list was read from there.

**Measured** (`end_state_audit.py` rules over the 55 files, before / after): `macrocall` 345 / 100, `bridge` 490 / 414, `addr` 3 / 0, `dispatch` 1 / 2 (`pak_error_box`'s poll callback and the 4-argument `memcpy` of `pak_poll`; the other `pp_call_*` sites are the 9 queue calls inside `nat_locks.h`, which is a header), `goto` 3 / 0, `image` 0 / 0. The audit counts a call of a native function that carries its registry name (`RemoveBlit`, `stat_race_update`, `view_fog_get`, ...) as a macro call even where the file `#undef`s the macro; counted by preprocessing each file (`pp_call_*` expansions that remain): **311 registry calls before, 39 after** (plus the 9 in `nat_locks.h`). Of the 414 `bridge` hits 330 are the registry rows and thunks of the 55 units (`pp_thunk_*`, `pp_info_*`, `PPRet`, `PPArg`: the units are still entered by ROM address from callbacks stored in model words and from the files of other lanes that call them through macros); the other 84 are the 38 `nat_map_n64`, 8 `nat_ptr`, 4 `nat_map_host`, 4 `nat_obj_at` and the byte windows of the three string thunks.

**Direct calls.** `tools/native/directize.py` fixed (a call statement was taken for a prototype, so a missing declaration was never inserted; calls without arguments were skipped; natives that carry the registry name are called after an inserted `#undef`): 144 sites of this lane. By hand, 121 more of the 265 (UI box, blit, text, view-fog, name-table, string and queue callees, with typed pointer arguments).
- `native/nat_locks.h`: the font mutex (`nat_font_set_locked`, `nat_font_lock_take` / `_release`) and the sound command lock and queue (`nat_snd_lock_take` / `_release`, `nat_snd_cmd_send`) and the Controller Pak lock (`nat_pak_lock_take` / `_release`) as functions; 45 calls of `nat_font_set_locked` and 9 of the sound helpers replace the take / release queue calls of the lane. The queues stay objects of the emulated kernel until the platform layer holds them: these nine calls are the only place that names their addresses.
- `font_size_set`, the font selection `results_menu_boxes_set` had inlined, and the take / `text_font_set` / release sequences are `nat_font_set_locked` (identical bodies: `text_font_set.c`).

**Typed model words** (`heap_types.spec`, section "rest2 lane L04"; the generated files regenerated, 12,955 roots / 3,144 structs): the UI box handles (`results_80146208.sound_handles`, `results_boxes`, `results_title_boxes`, `results_menu_boxes`, `pause_panel.box`) are `arr_80116DE4_t *`, and the five blit words of a box record are `parts` (`Blit *[5]`, replaces `part_vj_part` / `raw_10`); the blit words (`pause_panel.blit_*`, `options_menu.blit`, `players_hud_blit`, `snd_1148CC`) are `Blit *`; `ghost_save_header` (`GhostHeader *`) and `ghost_entry_pages` replace `unk_80140800` / `unk_803BA7EB`; `pause_pad_present`, `pause_menu_flip` are the two flag bytes that followed the pause descriptors; `language_names`, `random_names`, `standings_names` are tables of `u8 *` (replace `arr_801164D0`, `gPlayerInputEnabled`, `arr_80143FE0`). Descriptor tables as roots: `pause_blits` (5), `pak_box_blit`, `results_blit`, `cheats_blit` (`BlitDescriptor`); strings `results_title_text`, `fmt_place`. The old block `unk_80117284` lost its bytes to `pause_blits` (its two later members are the two flag globals). Users outside the lane changed with the types (one to six lines each): `options_menu_setup`, `options_screen_draw`, `fe10_ptend`, `fe10_ptu`, `fe10_ptpak`, `fe10_ptcird`, `results_standings_text`, `unlocks_msg_update`, `ui_box_create`, `ui_box_move`, `ui_box_release`, `ui_boxes_release_all`, `race_teardown`, `finish_state_alt`, `race_hud_and_hint_update`, `RaceStateMachine_Update`, `battle_round_text_draw`, `pause_confirm_draw`, `boot_frontend`, `tools/native/targeted/r5_u2_pak_ghost_compress.py`.

**Rewritten to end-state form**: `pause_panel_setup` / `pause_panel_clear` (blit descriptors and handles typed, `sound()` returns the chain), `postrace_screen_draw`, `game_results_exit` (name text a local array, no frame address, no `goto`: `overlay_draw`), `attract_text_draw`, `pause_menu_draw`, `results_menu_draw` (own copy of the language-table readers removed), `options_hud_list_draw` (the 14-case switch is `option_label` / `option_value`), `results_screen_mode_set`, `results_boxes_free`, `results_screen_step`, `results_menu_input`, `name_entry_init`, `name_table_find_or_add`, `prompt_box_text_draw` (local string buffer), `pak_error_box` (fog and flags are locals; `pak_error_box_show` takes typed flags, `pak_error_box` is the address form for the callers of other lanes), `pak_poll` (the callback flags are a local record). The iface callees: `w2_string`, `sound`, `frame_n64` of `pak_error_box` are gone; `str_width` returns a width, not an address.

**Left, with the reason** (39 registry calls, the listed bridges):
- `pak_poll` (19 calls; the pak lock is `nat_pak_lock_take` / `nat_pak_lock_release` of `nat_locks.h`): `osPfsInitPak` ×2, `osMotorInit`, `osPfsRepairId`, `osPfsFileState`, `osPfsFreeBlocks` ×3: the only typed C definitions are in `native/nat_platform.c`, which duplicates `core/os_shim.c` symbol for symbol and is not linked until the kernel lane and the final lane switch; the emulated `boot_pfs.c` serves them by address on kernel objects. `memcpy` ×6 / `memcmp` ×2: the 104-byte `OSPfs` and its id are cells of the frame the unconverted port had (they are operands of those kernel calls). `pak_str_decode` ×2: the file entry bytes (+10, +14 of the 40-byte entries) have no model members. `list_remove`: its header is a local type of `memory/list_remove.c`, not the model's list heads.
- `gfx_frame_begin` (7): `osVirtualToPhysical` ×3 (the display list words hold physical addresses: the display list consumer `render/rdl_*.c`), `osViSetSpecialFeatures` ×4 (no C definition; kernel lane).
- `viScheduleTick` ×6 (`results_screen_mode_set`, `results_screen_step`): its only C definition is `bv_deadline_set` in `boot/boot_vi.c`, a boot file the frontend objects do not link against. `res_request` (`lang_init`): `bsp_resource_request` in `boot_spine.c`, same reason.
- `init_state_begin`, `unl_recompute`, `circuit_code_build` (3): the native callees take a `ProfileOwner` view that `nat_profile_owner_view` builds from the image bytes; the profile owner chain is not a model type (lane of `modes/unl_recompute.c`, `save/circuit_code_build.c`). `profile_progress_erase`: `rom_memset` of block regions no member covers and `pak_note_image_release` (a `PakImageObj` view of a `ProfileSlot`, a different native layout). `fe10_attract`: `pool_node_remove` (its thunk presents `Pool` shadows from link words).
- the 55 registry rows and thunks and the `nat_win_*` windows of `FilterBadChars`, `checkword`, `res_record_find_by_name`: ROM-address callers (callbacks in model words, other lanes' macro calls); L16 removes them with the registry.
- `bank_addr` (`res_record_find_by_name`) and `frame_n64` (`pak_poll`): `bsearch` takes N64 addresses and its comparison routines by ROM address (`memory`/`libc` lane); the `OSPfs` frame above.
- `name_entry_init`: `arr_801424F0[i]` holds a profile address or a name index in one word.
- placeholder names (360 hits): roots and members from the generated model (`unk_`, `arr_`, `cur_80140B20`, ...) with no rushtherock name found; renaming them is the naming lane's work.
## Rest round 2, lane L05 (branch `native/rest2-L05`, from `native/rest` 2e353bc3; code only)

Files: the 83 files of `frontend` (38), `hud` (31) and `camera` (14) of lane L05 in `tools/native/rest2_plan.json`. Code phase only (owner decision): no diffcheck, mutation or G-ram run; the check is that the game library, the production port library, the headless runner link and every file the lane touched compile (`-Werror=int-conversion -Werror=incompatible-pointer-types -Werror=implicit-function-declaration`).

- Registry macro sites replaced by direct calls with typed arguments: the HUD draw callbacks (`AnimateShifter`, `AnimateSpeed`, `AnimateWrongWay`, `AnimateFlag`, `hud_*_anim`, `pause_confirm_draw`, `audio_options_boxes_create_once`, ...) call `pp_text_*`, `pp_ui_*`, `pp_UpdateBlit`, `InitBlit`, `stat_race_update`, `pp_snd_listener_vectors_set`, `pp_xform_alloc`, `pp_car_effects_update`, `pp_MBOX_FindTexture_Err`, the scene-node, matrix and vector functions directly. Their strings are `const u8 *` (language table entries through `nat_str_entry`, the gear letter, the speed digits and the glyph are local arrays: the `nat_frame_local` / `nat_local_addr` frame slots and `NAT_FRAME_SLOT` words of `AnimateSpeed`, `AnimateShifter`, `AnimateTraffic`, `hud_laptime_popup_anim`, `car_effect_entities_update` are gone). `text_draw_string` copies the colour word (big-endian bytes) and the string into the command queue byte by byte and copies the debug string into a local with `pp_strcpy` / `pp_strncpy`.
- New typed interface headers: `frontend/text_native.h` (text, ui draw state, ui boxes, `screen_fade_set`) and `hud/blit_native.h` (Blit functions). New functions: `pp_text_lock_acquire` / `pp_text_lock_release` (the one place the text display lock queue is taken), `pp_text_font_set_locked` (font change under the lock, replaces the ten private copies), `pp_ui_palette_fade_set` (the palette call of `ui_fade_apply`: the fade colour's prim / env words are model members, `unk_8011EACC`, `ui_8011EACF.fill_alpha`, `arr_8011EAD0[0]`).
- Spec (`heap_types.spec`, block "rest2 lane L05"): the UI box record (`arr_80116DE4`, 32 bytes, 16 of them) has `text_a` / `text_b` (the two 4-byte colours at +2 and +6) and `parts[5]` (`Blit *` at +12 .. +28) instead of the generated `unk_2` .. `h`, `part_vj_part`, `raw_10`. `ui_box_create` stores the blits, `pp_ui_box_move_record` moves a box record (the `UiBoxGroup` view and its thunk copy are gone), `pp_ui_box_text_pair_set` takes the record (no `UiTextPair` copy, no `nat_foreign_add`), `ui_box_release` and `ui_boxes_release_all` (L14) and `fe10_ptcird` (L04) use `parts`. The registry thunks of `ui_box_move` and `ui_box_text_pair_set` build the record with `nat_ptr`.
- `warning_text` (`AnimateWrongWay`) returns the string (`nat_str_entry(lang_text.strs, 0x68)`), not an address.

Left, with the reason:
- The thunk, `pp_info_*` row and `PPArg` / `PPRet` glue of each of the 83 files stay (about 500 of the remaining bridge hits): `diffcheck` replays every function through its registry thunk at the Test phase, and `registry_prod.c` / `tests/oracle/registry.c` reference the rows; the registry and its rows are deleted by the final lane.
- The two computed calls on blit callback words: `NewMultiBlit` (`curblit->anim_func`, shared with `UpdateActiveObjects`, L08) and `ui_frame_draw` (`e->tex`, a draw callback of a sprite slot). The words are ROM entry addresses held in `BlitDescriptor` tables and `Blit.anim_func` / `Blit.info` / `input_buffer.tex`, written by files of every lane, and the targets of `ui_frame_draw` include front-end overlay routines (0x8038.... to 0x803A....) that exist only as ROM code. They need the holder / id design of `native/nat_dispatch.h` for every writer of these words.
- Blit link words `name`, `image`, `anim_func`, `anim_id`, `unk_30` stay `u32`: `name` carries the sentinels 0 and 0xFFFFFFFF beside a string address, `image` is a palette address, a callback argument or the empty-image handle, and both are written by `fe10_*` / `hud_*` / `boot_*` files of other lanes (`pp_RenameBlit`, `ZOID_AddBlit`, `pp_NewBlit` keep the `u32` name / tex / pal parameters for the same reason: their callers outside the lane declare them).
- Queue locks: `rom_osRecvMesg` / `rom_osSendMesg` on `arr_801461C0[4]` (`pp_text_lock_*`), `unk_80142728` (`snd_listener_vectors_set`) and `unk_80152750` (`sync_acquire_menu`): the queue objects are the kernel's emulated `OSMesgQueue`s created by the boot code; `nat_platform.c` duplicates `os_shim.c` and is not linked yet (kernel lane L02).
- `res_request` (2 sites in `pp_text_font_set`): no shared C definition (a static private copy is in `modes/playgame_state_change.c`, L03; the registry entry is the hand adapter `hb_res_request`, L02). `tex_image_load_emit` in `text_glyphs_emit` (`page_setup`): the glyph page records are addressed by the words of `text.page_tex` (loader memory, written by `text_font_tables_refresh`, L12); `MBOX_FindTexture_Err` keeps its key in a frame slot and calls `pp_bsearch` by address (comparator ROM address; the texture banks are loader data).
- `rumble_box` (s32 words): the box handle stays an address word (`nat_map_n64` / `nat_ptr`) because `hud_finish_panel_anim` (L01) and `race_hud_release` (L15) hold the other users; `camera_list_8013C300[].camera`: a typed pointer member would resolve to the `LevelObject` element (see the spec note of round 4); `snd_listeners_update`: `players[i].handle_44` is the listener node's handle word (five files of the audio lanes).
- Placeholder names (`unk_*`, `arr_*`, hex suffixes: 317 hits in the lane's files) and address literals in comments (314): the names are model roots shared with every lane; renaming them is one cross-lane rename.
## Rest round 2, lane L06 (branch `native/rest2-L06`, from `native/rest2-plan` 2e353bc3; render and camera; code only, build only)

Lane L06 of `tools/native/rest2_plan.json`: 68 files of `game/render` (39) and `game/camera` (29). Code phase (owner decision): no diffcheck, mutation, G-ram, run_all.sh or playthrough; the check is that the game library, the native library and the headless runner link, and that every touched file compiles.

**What changed (each point is a call that went through the registry or an N64 address and is now a direct call on native types).**
- `car_orient_on_path`: the three vectors, the probe output and the matrix are passed as pointers (`race_vec_normalize`, `pp_matrix_heading`, `mat3_rot02`, `asin_acos_kernel`, `nat_rom_sinf` / `nat_rom_cosf`); the probe is the new `trk_surface_probe_at(f32 pos[3], f32 out[3], f32 mat[9])` of `trk_surface_probe.c` (the grid / polygon / list gather moved out of the thunk into one static function that both entries call). 4 `nat_local_addr` and 5 registry calls gone from the caller.
- `init_camera_on_track`: `fix_camera_in_space` and `path_point_next` direct on the car record, the table entry and the local matrix; the fixed-camera table is no longer registered at its address. `pos_pull_toward_target_if_blocked` is the typed `pp_` function (its two vectors are still mapped for it: the callee's ray cast names them by address).
- `setcamview`: `View3Cam(const CarData *, const f32 *)` direct (the eye is copied first: the original thunk passed a snapshot and the callee writes the view's eye).
- `level_object_pools_init`: `pp_heap_alloc(NULL, 120)` and the battle counter clear (the overlay function at 0x803914A8 clears one byte: `picktab_80399AE0`) instead of two registry calls.
- `tex_anim_init`: `pp_MBOX_FindTexture_Err` direct with a local id (the original wrote the id into its emulated frame and never read it): the last `NAT_FRAME_ADDR` of the file.
- `tire_friction_circle`, `view_setup`, `view_projection_set` (`pp_tanf`), `circle_camera_around_car`, `mat3_rows_rotate_y` (ROM-exact sine and cosine `nat_rom_*`), `voice_play_3d_checked` (`pp_voice_play_3d` on the position pointer: the address-interface callee of the lane is typed), `prompt_box_open` (`in_any_enable_get`, `in_stick_dpad_get`, `pp_player_state_set`, `pp_player_mode_set`), `profile_battle_stats_accumulate` / `profile_obstacle_stats_accumulate` (`pp_profile_stats_commit` on the handle: `default_car_t` and `ProfileRef` are the same one-pointer record), `car_anim_slot_init`, `car_trail_slot_init` (`scene_node_pose_set` on the local pose), `car_draw_cb`, `car_visuals_update` (`pp_snd_*`, `crash_effect_spawn` on the frame's own position vector, `visual_part_show_set` on the slot's handle member), `dl_relocate` (`dl_vtx_records_mark_at`, the gather of the old thunk as a function of `dl_vtx_records_mark.c`), `gfx_fill_screen` (the physical address of the frame buffer word is a local function: `osVirtualToPhysical` of the kernel segments), `prim_alloc` (the dead replay function and its two harness statics removed).
- `rom_calls.h` is no longer included by 27 of the 36 files of the lane that included it (9 remain: `setcamview`, `trk_surface_probe`, `tex_anim_init`, `voices_update`, `car_draw_cb`, `car_visuals_update`, `race_prepare_step`, `rdl_hud`, `rdl_live`: the registry calls listed below).

**Behaviour notes for the test pass.** `trk_surface_probe_at` moves the position by the same four tries as the registry call and leaves it moved (the caller's `v0` is a local not read afterwards). `crash_effect_spawn` in `car_visuals_update` now reads the frame vector the function wrote (the registry call passed an emulated stack address the native code never wrote). The directized `visual_part_show_set` takes `&slot->handle` where the thunk mapped `address + 6`.

**Measured** (`end_state_audit.py` patterns over the 68 files, before 2e353bc3 / after): addr 8 / 5, dispatch 1 / 0, image 34 / 34, macrocall 308 / 296, bridge 466 / 445. `macrocall` counts every call of a function that has a `rom_calls.h` macro, so a direct call of a converted function still counts until L16 deletes the macros; the exact count of registry call expansions (`cc -E` of each file, `pp_call_*(` calls outside the header's own inline definitions) is 102 / 26. Bridge forms outside the thunks (`nat_map_n64`, `nat_map_host`, `nat_local_*`, `nat_ptr`, `nat_obj_at`, `NAT_FRAME_ADDR`, `nat_foreign_add`): 66 / 45. `rom_calls.h` included by 36 / 9 files. Builds (`-j2`, `/tmp/native-rest2-L06`, deleted afterwards): the production port library (`tools/playable/run --build-only`: library and headless runner link) and `make -C game lib` (123 objects) with no error.

**Left, with the reason.**
- `rdl_interp.c`, `rdl_tmem.c`, `rdl_driver.c`, `rdl_hostcull.c`, `rdl.h` (image 17): the display-list interpreter takes a big-endian RDRAM image because a display list names its vertices, matrices and textures by N64 segment address; its consumers are `Rush2049-Mac` (`gcb.c`, the app renderer), `tools/render`, `tools/remaster`. A native renderer input (native display lists with typed object references) is a change of the app bridge and of the Swift renderer, outside this lane's files.
- `rdl_live.c` (image 9, addr 5, dispatch 0, 4 registry calls) and `rdl_hud.c` (2 queue calls): `rdl_live_build` is called by the app bridge (`gcb.c`, line 506) and runs the frame functions through the registry (`pp_lookup`, `pp_hand_table`, `pp_fault_jmp`, stub statistics) on `gc_rdram`; it goes with the registry and the address view in L16.
- Queue calls by address: `rom_osRecvMesg` / `rom_osSendMesg` on 0x80142728 / 0x801427A8 (`car_visuals_update`, `race_prepare_step`) and `osStopThread` / `osStartThread` on the game thread (`setcamview`): the typed platform functions (`nat_platform.h`) are not linked into the game library (`nat_platform.c` duplicates `os_shim.c`, L16) and the queue and thread objects are ROM-address objects with no typed root.
- `voices_update.c` (`list_remove`, `list_insert_before`): the free request list `VoiceReqFreeList` has `u32` head and tail words, which `voices_init.c`, `voice_request_start.c`, `voice_request_surround_pan_set.c`, `snd_cmd_music_fade_handle.c` and `nat_voice.h` (other lanes) read as words; retyping them to pointers breaks those files.
- `trk_surface_probe.c` (9 registry calls) and `car_orient_on_path`'s thunk gathers: `coll_quad_find`, `trk_polylist_decode`, `trk_poly_test`, `trk_road_tube`, `fPathInterp` take the road resource through arguments their thunks gather from heap words (`g_grid_base`, `g_polylists` are `u32` link words; the road resource has no typed members in the model): typed collision data is the track lanes' (L07, L08) change.
- `tex_anim_init.c` (1 call, `tex_dl_image_get` takes a display list gathered by its thunk), `car_draw_cb.c` (1 call, `res_record_find_by_name` takes a string by N64 address and copies 16 bytes of the words that follow `arr_80123418`), `model_part_set.c`, `model_record_f10_get.c`, `car_light_tex_select.c`, `display_list_traverse.c`, `view_fog_update.c`: model, texture and display-list records are loader objects at N64 addresses whose bytes the thunk rebuilds for a state imported from an image; the typed alternative needs those thunks rewritten for the loader structs (`NlModel`) and the display-list address words typed.
- thunk glue (`pp_thunk_*`, `pp_info_*`, `PPArg`, `PPRet`, `nat_ptr`, `nat_map_host` in the thunks): 5 to 11 bridge hits per file; the registry rows (`registry_prod.c`, `ports.mk`, `manifest.tsv`) still name every thunk, and other lanes' files and the overlays still call these functions through the registry; L16 deletes both.
- Empty directories `lib/obj/*` under `$TMPDIR/game-build/lib` (a `make -C game lib` run with the default build directory before the build dir was passed): no files in them, not removed (the removal was refused).
## Rest round 2, lane L07 (branch `native/rest2-L07`, render and track, code only)

Audit counts over the 81 files of the lane (`tools/native/end_state_audit.py` patterns, base `2e353bc3` against this branch): addr 0 / 0, dispatch 0 / 0, image 5 / 2 (the three removed were wording in
`rdl_internal.h` and `rdl_obj.c`; the two left name `gc_rdram` in `rdl_live.h`, whose implementation `rdl_live.c` is outside the lane), bridge 596 / 542, macrocall 320 / 192, name 133 / 134 (the
`heap_800A4CB8_1536` prototype of the direct `pp_voice_request_post` call). Registry macro expansions in the lane's files (preprocessed, `pp_call_*` with the callee's name): 94 before, 20 after.

- Direct typed calls instead of registry calls: the scene-node functions (`scene_node_find_parent` / `find_prev` / `last_sibling` / `free` / `link` / `show` / `hide`, `scene_chain_visible`, `scene_parent_find`), `pp_res_slot_find`,
  `viewport_fullscreen_set`, `view_setup` (with `&viewports[k]` / `&view_rect_*` instead of address words; `view_table_set` takes `Vp16 *` and `Rect16 *`), `pp_text_style_defaults` (typed member pointers), `pp_text_font_set`,
  `pp_text_line_spacing_set`, `pp_text_char_spacing_set`, `screen_fade_set`, `pp_text_draw`, `pp_voice_request_post`, the video options callees (`pp_video_options_exit`, `pp_pause_panel_setup`,
  `pp_menu_input_sound_*`, `pp_update_viewport`, `pp_viDeadlinePassed`, `video_options_draw`, `pp_visual_objects_update`, `pp_ui_boxes_release_all`, `RemoveBlit`, `pp_view_frame_quads_free`),
  `pp_snd_pre_nmi`, `pp_rumble_init_all`, `pp_gfx_frame_begin`, `pp_ui_dl_end`, `path_point_next`, `car_route_marker_init`, the six stats functions of `results_stats_commit_by_mode`
  (which now switches on `game_mode` instead of reading the word through the address macro), `frame_task_submit` from `frame_event_dispatch`.
- Typed interfaces: `scene_node_matrix_get` returns `Xform *` (its thunk maps it back), `coll_quad_find` takes and returns `QNode` pointers and a `s16 *` quadrant and calls `trk_grid_descend` directly (the grid
  gather and the address words are in its thunk; `trk_grid_descend.c` uses the `QNode` of `nat_track_b5.h`), `dl_append` of `frame_task_submit.c` is `gfx_emit(&gfxp, ...)`, `view_table_set` (above).
- Locals instead of emulated frame slots: `view_screen_point_unproject` (the point and world vectors of the `vec3_mul_mat3` call), `xform_alloc` (the identity matrix is a const array; `mat3_copy` through the registry is a `memcpy`),
  `scene_find_by_name` (`strcmp` of the host string against the first 20 bytes of the loader's `NlModel` record in the resource's byte order, instead of a registry `strcmp` on N64 addresses).
- 34 registry macros of `rom_calls.h` that no source expands any more are deleted (the lane's functions and `billboard_yaw_mtx`, `mtx_rot_to_fixed`, `video_options_draw`, `viewport_fullscreen_set`).
- Build: `make -C game/runtime BUILD=/tmp/native-rest2-L07/ported -j2` builds `libgamecore_ported.a` (1,173 port objects, 98 hand adapter objects, 18 shim objects) from clean; `-fsyntax-only` of the 62 sources that
  mention a deleted macro: 0 errors. `regcheck` does not link on this tree for a reason outside the lane (`fe_mode_enabled`, `fe_players_car_taken`, `fe_players_other3/4` undefined in `fe10_menudraw.o`).

Left, with the reason:
- The `os*` libultra services of the frame scheduler (`rom_osRecvMesg` / `rom_osSendMesg` on the queues at 0x8002ECF8 / 0x8002ECC0 / 0x8002E960 and the text lock `arr_801461C0[4]`, `osStartThread` / `osStopThread`
  of the graphics thread, `osViBlack`, `osViGetCurrentFramebuffer`, `osViGetNextFramebuffer`, `apply_display_mode`, `render_adapters.c`): the objects are created by `boot_spine.c` through the registry and shared
  with `audio_task_submit`, `frame_submit_and_poll_inputs` and the text callers of other lanes; they become `nat_platform` objects only together with those creators (kernel lane).
- `rom_vsprintf` in `rdl_text_printf.c`: the formatter reads a big-endian argument area and N64 string addresses (`pp_vsprintf`); no typed formatter exists, and the argument area's phase is that of the harness frame.
- `list_remove` in `snd_cmd_music_fade_handle.c` (the free list header is two address words in the model, not the `ListHead` of the callee), `tex_dl_scroll` / `tex_dl_set_image` in `tex_anim_update.c` (the
  display lists are image bytes behind loader-owned address words of the animation tables).
- Address words that are display-list contents (`gfx_emit(..., nat_map_n64(object))`, `image_addr`, `gfx_frame.mtx_cursor`, the light and vertex addresses of `scene_walk.c` / `render_view.c`) and RSP task words
  (`frame_task_submit.c`): the display list is the renderer's command buffer, its address words are hardware words.
- The link words `g_segs`, `g_grid_base`, `g_vidx`, `g_polylists` (`road_tables_init.c`), `video_options.multiblit`, `route_pts`, `road_graph.branches`, `chase_cam_target`, the transform owners behind `models.obj` (`scene_native.h`):
  each is read by files of other lanes (physics, camera, cars, audio) that treat it as an address; a pointer member type changes all of them at once.
- The thunk, `pp_info_` and `PPArg` / `PPRet` lines (451 of the bridge hits): the registry entry of each function, used by the callers outside the lane that still call by address and by the harness; removed with the registry.
- `game/track/track_collision.c` (class other, 26 macro-name hits): the emulated-memory reference of `game/track/test.sh`; not compiled into the game.
- The 192 macro-name hits that remain are the function's own definition, prototype and thunk lines, for functions whose macro in `rom_calls.h` still has callers in other lanes.
### Rest round 2, lane L08 (files of objects, physics, track; code only, build checked)

Branch `native/rest2-L08` from `native/rest` 2e353bc3 plus the committed plan files. Audit categories over the 86 files of the lane (`end_state_audit.py` patterns, measured on the files before and after):

| | addr | dispatch | image | macrocall (names) | bridge | bridge without thunk tokens | goto | name | lit |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| before | 6 | 5 | 12 | 284 | 674 | 218 | 8 | 188 | 435 |
| after | 6 | 5 | 12 | 291 | 596 | 140 | 5 | 187 | 434 |

The macrocall column counts every occurrence of a `rom_calls.h` macro name followed by `(`, which includes the prototype that a converted call needs, the definition of a function of the same name and the thunk's call of its own port; it only falls when the macros leave `rom_calls.h` (final lane). The real registry macro call sites (files that still include `rom_calls.h` and keep the macro, comments and prototypes excluded) went from 164 to 55; files including `rom_calls.h` went from 50 to 16.

Done: direct typed calls (the C definition of the callee, `#undef` and `rom_calls.h` dropped where nothing else needs it) for the voice, scene node, effect node, matrix, text, view record, blit, sound and ui callees in 55 files; `rotateuv`, `LookInDir`, `text_draw` and `mat3_*` calls with local arrays instead of frame cells and `nat_local_addr`; `car_shadow_quad_update` with its corners and colour word as locals (`poly_record_set` / `poly_record_free` called directly); `trk_poly_test` rewritten on locals (typed `trk_edge_near`, `mat3_mul_vec3`, `pp_trk_poly_mat`, `trk_vidx_decode`; the vertex index stream is a parameter that the thunk supplies; `goto done` removed). Thunks (`pp_thunk_*`, `pp_info_*`) stay: the diffcheck harness runs a function through its thunk and the registry files are the final lane's.

Left, with the reason:
- computed calls (`UpdateActiveObjects` blit callback, `car_effects_update` slot callback, `PhysicsObjectList_Update` node callback, `explosion_flipbook_update` overlay 0x8038A408): the callback words are ROM addresses written by tables and files of other lanes (hud, frontend, render, audio); the native form is a holder type plus serializer row (`dispatch_model_rows.tsv`) and every writer, which no single lane can change.
- message queue calls (`entity_hierarchy_update`, `snd_cmd_post_*`, `hud_time_remaining_clock`), `viGetTimeToDeadline`, `viScheduleTick`, `viDeadlinePassed`: the queue objects at 0x80142728 / 0x801427A8 and the vi scheduler words have no native platform object yet (kernel lane).
- `event_free`, `debris_object_update` (`list_remove`, `list_insert_before`, `pool_node_remove`): the lists and the pool are not records of the model (0x80149808 / 0x80149860 are one byte roots, the node links are u32 words, the typed callees work on `lk_load` shadows).
- `world_raycast`, `pos_pull_toward_target_if_blocked`, `trk_poly_test` thunk, `track_data_release`: the collision grid, polygon lists, vertex index streams and road segments are bytes in the emulated memory (`g_grid_base`, `g_polylists`, `g_vidx`, `g_segs`); `coll_quad_find` takes an output address. A native track data model needs its loader (render / track lanes).
- `view_frame_quads_create`, `attract_state_run` (`NewMultiBlit`, `MBOX_FindTexture_Err`, `prim_alloc`): the blit descriptor tables and texture names are ROM data without a native table.
- `track_prop_sound_init` (`rom_strstr` on the ROM string constants), `pak_note_*` (`pak_note_mark_dirty` / `pak_note_image_free` take note addresses), `target_pickup_collect` (`track_coin_*` gather the profile records), `car_physics_pipeline` (`road`, `forces1`, `forces2`, `antispin`, `torques`, `accelerations`, `velocities`: hand ports on core memory, lane L03).
- `car_engine`, `car_integrate`, `car_prephase` (6 addr): host car struct (`core.h`) cannot share a unit with `native/types.h`; their test links have no native state.
- `nat_obj_at` on global-block members (`LevelObject.ctrl`, `EffectNode.link`, `TexAnimModel.data`, `AnimScene.keys`): import makes target objects only for members of objects, so a member of a global block holds a token until `nat_obj_at`.
- names (`unk_*`, `arr_*`, hex-suffixed): globals named by the generator; a rename changes every file of every lane.

Builds (`-j2`, `/tmp/native-rest2-L08`, deleted afterwards): `game/runtime` library, `game` library, the headless runner link (`tools/playable/run --build-only`), `-fsyntax-only` of `dc_main.c`, `state_native.c`, `state_identity.c` and of every lane file that includes `native/types.h`.
## Rest round 2, lane L09 (physics, race; branch `native/rest2-L09`, code only)

Audit counts for the 74 files of the lane (`tools/native/end_state_audit.py` patterns, before / after): addr 12 / 3, dispatch 11 / 8, image 3 / 1, macrocall 290 / 210, bridge 623 / 564 (414 of the 564 are the registry thunk and `PPPortInfo` lines of the converted functions: `PPRet`, `pp_thunk_*`, `pp_info_*`, `PPArg`).

Done:
- Hand ports on the mirror are native: `phys_phase_c`, `phys_phase_d`, `phys_phase_e`, `phys_phase_g` take the `Car` (members, float runs checked by `_Static_assert`), `phys_ground_speed` takes a `float[3]`, `wheel_contact_frame_build` (`pa_contact_impulse.c`, was `phys_contact_impulse(u32 ...)`) takes `float[3]` / `float[9]` operands and uses the ROM sine and cosine (`gc_rom_sinf`, `gc_rom_cosf`). The accessors (`LDF`, `STF`, `LDW`, `RO_F32`, `PP_FRAME` use) are gone from `physai.h`; `physai_adapters.c` registers the new `pp_info_*` entries of the five files instead of its wrappers. Spec: `CarTuning.rear_blend` (+0x0), `CarTuning.drift_gain` (+0x24), the globals `phys_vel_zero_throttle`, `phys_vel_zero_eps`, `phys_angvel_damping`, `phys_yaw_gain_fast`, `phys_angdrag_airborne`, `phys_angdrag_enabled`, `gravity_gear_scale[3]`, and `ptrfield Car 0x648 CollPoly` (`Car.unk_648`, the face the car pushes against: `phys_wheel_force` stores the pointer, `surface_push_apply` reads it).
- Direct calls with typed arguments in place of registry macros: the eight car spark effect files (`scene_node_show`, `scene_node_hide`, `LookInDir`, `mat3_scale` on the node's own `Xform`; `models[].obj` is the `Xform *`), `drivetrain` (autoshift, engine, transmission, whatslips), `autoshift` (find_best_gear, upshift, downshift), `engine` (enginetorque), `sym` (drivetrain, car_physics_pipeline), `syminit` (initialize, positions), `road` (phys_wheel_pre_pass, phys_wheel_force with a local road point, phys_phase_a_tail), `phys_phase_b` (wheel_contact_frame_build with the wheel position gathered from the three `CarSpec` arrays), `split_views_setup_2p_narrow` (`view_setup` on `&viewports[k]`, `&view_rect_*`), `car_orientation_renormalize` (`pp_vec3_inv_len`), `gate_path_lengths_compute` (`path_point_next`), `hint_line` returns the string pointer (it returned an N64 address).
- Callers in other units of nine of the lane's functions call them directly (`car_effects_update.c`, `players_race_update.c`, `update_game_data.c`, `track_data_release.c`, `view_scene_nodes_create.c`, `venue_placements_spawn.c`, `gfx_frame_begin.c`, `results_menu_input.c`, `race_teardown.c`, `finish_state_alt.c`, `race_prepare_step.c`, `race_load.c`). `rom_calls.h` lost the macros of the 34 functions of the lane that have no registry caller left: autoshift, circuit_code_apply, countdown_player_noop, downshift, drivetrain, engine, enginetorque, find_best_gear, init_collision, init_road, initialize, movcoll_body_set, movcoll_rotate, movcoll_translate, phys_contact_apply, race_hud_and_hint_update, segment_midpoint_store, surface_push_apply, sym, syminit, transmission, upshift, whatslips, wheel_contact_frame_build, wheel_pre_pass, car_reckon_snapshot, car_skids_update, effect_entity_pool_init, game_reckon_all, movcoll_disable_tag, player_xform_table_clear, split_views_setup_2p_narrow, venue_ids_init_and_spawn, wheel_surface_flags_update.

Builds (`-j2`, `/tmp/native-rest2-L09`, deleted afterwards): `game/runtime` library, the headless runner link (`tools/playable/run --build-only`), `game` library (`make -C game lib` with the runtime include path), `-fsyntax-only` of `tools/native/harness/dc_main.c`, `state_native.c`, `state_identity.c`.

Left, with the reason:
- The registry thunks and `pp_info_*` entries of the lane's functions (414 audit hits): the per-function harness (`dc_main.c`, `dc_find`) runs a function through its registry thunk and the registry dispatches by ROM address; the final lane deletes both together.
- The collision callees of `pa_wheel_force.c`, `pa_wheel_pre_pass.c`, `pa_face_contact.c` (`coll_quad_find`, `trk_polylist_decode`, `trk_poly_test`, `trk_road_tube`, `fPathInterp`, `trk_vidx_decode`) take node handles and N64 addresses of loader-owned collision bytes (`g_grid_base`, `g_polylists`, `g_vidx`), and `FRAME()` words carry their outputs: the track lane owns the interfaces. `contact_native.h` (`coll_face`, `coll_vert`) and `movcoll_native.h` (`movcoll_body`) make records with `nat_obj_at` at N64 strides: the tables are game-heap blocks (`pp_heap_alloc`), not typed arrays. `movcoll_items` is an untyped heap pointer.
- Callees without a native function or with address interfaces, still registry calls: `model_part_set` (reads `ModelPartRec` at an address), `pool_linked_list_init` (thunk stands a block in for the node memory), `MBOX_FindTexture_Err`, `obj_pool_alloc`, `pool_node_remove`, `poly_record_set` / `poly_record_free` / `prim_alloc` (handles), `res_record_find_by_name`, `venue_placements_spawn`, `text_width`, `text_draw`, `NewMultiBlit`, `rom_sprintf`, `rom_strcat`, `viScheduleTick`, `viGetTimeToDeadline`, `rom_osRecvMesg`, `rom_osSendMesg`, `pak_note_scan`, `menu_input_sound_play`, `code_bits_begin`, `code_bits_read`, `race_record_begin`, `circuit_session_rebuild`, `rom_crash_detect`; the overlay calls at 0x803914B4 (battle events), 0x803925D0, 0x800D91A0, 0x800B438C; the indirect callbacks of `venue_object_node_activate` (`ObjectModel.callback`, a ROM address from loaded data; no entry in `dispatch_targets.tsv`).
- Functions of the lane whose registry macro stays because a caller in another unit still uses it: `impact_point_record`, `impact_state_reset` (`car_impact_feedback.c`: registry calls inside `sync_out` / `sync_in`), `road_graph_link_build` (`road_data_load.c` calls the zero-argument registry form), `steer_constants`, `tire_constants`, `tire_desc_copy`, `tire_slip_factor_get` (`carsetup.c`: address arguments), `road`, `positions`, `forces1`, `forces2`, `velocities`, `accelerations` (`car_physics_pipeline.c`: address words), `car_orientation_renormalize` (`update_resurrecting_car.c`), `RaceStateMachine_Update`, `controller_missing_ticker` (`boot_spine.c`).
- `physics/test/oracle_physai.c` and `test_physics.c` call the replaced signatures (`phys_phase_*(u32)`, `phys_contact_impulse`, `phys_ground_speed(u32)`): rebuilt in the Test phase.
- Placeholder names (`name` hits, 458): members of the generated `Car` / `CarData` records (`UV_00_2EC`, `gear_3F4`, `magvel_3F0`, `slot_7C6` ...) and globals (`unk_801543A8`, `arr_80161368` ...) are renamed by the naming lane (`rec_fields_rr.tsv`), not here.
## Rest round 2, lane L11 (branch `native/rest2-L11`, from `2e353bc3`; audio, ai, race, cars; code only, build only)

Lane L11 of `tools/native/rest2_plan.json`: 107 files (92 `audio`, 10 `ai`, 3 `race`, 1 `cars`, 1 `physics`). Counting with `tools/native/end_state_audit.py` patterns over those files, `2e353bc3` to now: `macrocall` 241 to 119, `image` 19 to 0, `bridge` 744 to 696 (609 of the 696 are the registry glue of the thunks: `pp_thunk_*`, `pp_info_*`, `PPArg`, `PPRet`), `addr` 5 to 5. Registry call sites that exist after preprocessing (`cc -E`, `pp_call_*(0x...`): 194 to 42. Builds (`-j2`, `/tmp/native-rest2-L11`, deleted afterwards): the runtime library, the runner link (`tools/playable/run --build-only`), `make -C game lib`, `-fsyntax-only` of `gcb.c` and the three harness mains.

- **Direct calls with typed arguments.** `directize.py` now handles zero-argument sites and adds the declaration when the call is the only mention (it matched the call as a declaration): 69 sites in 21 files (`hwEnableIrq`/`hwDisableIrq`, the `hw_*` exits, the text functions, the menu sound and sync callees, `UpdateBlit`, `res_slot_activate`). By hand: the car sound layers (`car_sounds_start`/`stop`/`update`/`engine_sound_update`, `player_conditional_check`, `car_sound_reset`), `snd_free`, `voice_release`, `snd_volume_set`, `entity_hierarchy_update`, `voice_play_3d`, `voice_position_set`, `snd_start_cmd`, `impact_state_reset`, `rf_car_surface_layers`, the gate finders and `race_road_length` (`gate_cross_indices_update`), `effect_node_free`, `scene_node_free`, `path_point_next/prev`, `profile_stats_commit`, `hwInit` (the callees take the address of the frequency word the caller keeps: `&frequency`), `hwKeyOff`, `hwSetVolume`, `hw_env_release` (takes `AudioState`, the voice record), `hwSaveSample`/`hwRemoveSample`, `sndPushGroup`, `osVirtualToPhysical` (`pp_shim_osVirtualToPhysical`), cache operations and `bzero` of the audio buffers.
- **Layer states without addresses.** `audio/snd_layer.h`: `SndLayerRef` names the five members (handle and four values) of one layer of `arr_80140420`, `arr_80140640` or `layers`; `snd_layer_reset` is `snd_layer_state_init` on them. `pp_player_conditional_check` takes a `SndLayerRef`; its registry thunk keeps a window over the five words and writes the reset words into it.
- **Locals instead of the emulated frame.** `update_resurrecting_car`: the difference, position, quaternion and matrix are local arrays (`nt_frame_base` is gone); `interpolate`, `vec3_length`, `make_uvs_from_quat`, `mat3_copy` and `car_orientation_renormalize` are called on them and on the members of the car (static asserts that `raw_660`/`unk_664`/`raw_668` and `UV_00_2EC..UV_22_30C` are consecutive floats). `audio_options_layout_measure`: the string buffer is a local array (`nat_frame_local`/`nat_local_*` removed); `pp_text_strcpy` and `pp_text_width` take host strings.
- **Address interfaces made typed.** `race_passed_checkpoint(Car *, f32)` and `pp_race_record_init(Car *, CarData *)` (their `u32` wrappers are gone; `runtime/hand_adapters.c` converts the address arguments); `ai_path_search`, `ai_steer_target`, `ai_path_nearest` lose their `u32` wrappers (the conversions are in `physics/physai_adapters.c`; `game/physics/test/oracle_physai.c` still calls the removed wrappers and needs the same two-line conversions); `node_point_addr` and the nearest-point address of `respawn.c` are values (`nearest_route_point(x, y, z)`); `respawn.c` gathers the road views its typed callees take (`car_orient_on_path`, `path_nearest_point`, `path_dist_to_section`, `path_pos_advance`) in four small functions, as their registry thunks do; `race.h` loses its description as a mirror header.
- **The mixer on the native block.** `gc_mixer_render_block(GcMixer *, const AudioBlock *, ...)` and `gc_mixer_render_task(GcMixer *, const AudioBlock *, nblocks, ...)` read the `AudioCmd` members (the same offsets as the SFD record); sample bytes and codebooks come through `gc_mixer_sample_bytes`, set by `gc_audio_attach()` to `nat_map_host`. `gc_audio_attach` also registers the mixer as the sink of `nat_audio_task_submit`; `gcb_audio_init` calls it (the app produced no audio because no sink was registered). `audio/audio_sfd.c` (new, in `lib.mk`) reads the SFD blocks of the emulated scheduler path (`gc_audio_submit_sfd`, used by `gc_audio_sp_task_start` and `gcb_audio_submit_task`); `tools/audio/sfd_ram.h` does the same for the recording tools (`mixval.c`, `native.c`; `validate.sh` gets the include paths). `game/Makefile` and `game/CMakeLists.txt` add `runtime/` to the include path (the mixer includes `native/types.h`).

**Left, with the reason.**
- Thunks and `pp_info_*` rows (609 bridge hits): `tools/native/dc.py` finds each function through its `pp_info_<name>` symbol and the registry callers of other lanes use them; they go with the registry in the final lane.
- 42 registry call sites: `osSendMesg` / `osRecvMesg` (21), `osCreateMesgQueue` (2), `osScAddClient`, `osAiSetNextBuffer` (2): the queues (0x80142728, 0x801427A8, 0x80152770, ...) and the scheduler are objects of the emulated kernel at ROM addresses; typed `OSMesgQueue` objects need `nat_platform.c` in the game library (it duplicates `core/os_shim.c`, so the two cannot be linked together) and the boot code that creates the queues, which belong to the kernel lane. `memcpy` (7: `gate_table_load`, `movcoll_restore_tag`, `road_data_load`, `audio_task_submit`): they copy raw big-endian blob bytes into native records (`cp_hdr` with its ten checkpoints, `CollPoly`, `map_net`); each needs a field decoder for the loaded blob (the track blob is loader-owned bytes, plans/native-loaders.md). `road_graph_link_build`, `track_bounds_compute` (4 live sites in `road_data_load`): their typed natives take gathered views of that blob. `car_impact_feedback` (the native takes an `ImpactPlayer` shape that its thunk builds from the impact tables in `input/`), `res_request` (no C definition: the resource request system), `trk_surface_probe` (reads `pos`/`out`/`mat` by N64 address inside), `viGetTimeToDeadline`/`viAddTicks` (the VI clock is in `boot_vi`).
- `bridge` hits other than glue (87): `nat_map_n64`/`nat_map_host` of the road and route point lists, `routes[k].points`, `RoadBranch.pts` (`ai_route.h`, `gate_node_cross_find.c`, `road_data_load.c`, `respawn.c`): the points are big-endian bytes of the loaded track blob; the typed arrays need the blob decoded at load. The musyx `sndBSearch` family (`data*`, `*_compare`): `descriptors`, `records`, the layer table are u32 address words into loaded data (the layer table is read as raw bytes), retyping them is a spec change of `arr_80042230`, `arr_800385A8` and the layer data plus the loaders. `rank_ids[].id` stores the address of a profile handle (a word of the pak profile).
- `addr` 5: `audio_task_submit.c` (3, the scheduler task record at fixed kernel addresses) and `car_models_quads_create.c` (2, `NAT_FRAME_ADDR` of a frame cell handed to `primitive_make`, whose interface takes an address).
- `macrocall` 119: the audit counts every `name(` of a macro of `rom_calls.h`; the 42 live sites above are part of it, the others are text matches that are no registry call here (definitions, declarations and comments of the native function that bears the macro's name: `set_catchup`, `update_resurrecting_car`, `path_point_next`, ...) and go when `rom_calls.h` is deleted.
- Open fault `race.txt`: `native array index out of range 492` is `__LINE__` of `race.c` (`road_node`): `route_pts->pts[i]` with `i` outside 0..815 inside `race_road_length`, called by `gate_cross_indices_update` from `road_data_load`. Not reproduced: the only reproduction is the headless runner on `race.txt`, which the code phase does not run (the auto-mode classifier also denied the one diagnostic run). The finders return 0..`map_net`-1, so `i` leaves the table when `map_net` is above 816 (`RoutePtsBlock` has 816 points: the size of the one block the trace recorded) or when the road is not loaded (`no_hud` branch of `road_data_load`). To be decided in the Test phase by printing `map_net` and the node pair at the fault.
- Names: `unk_*`, `arr_*` and address-suffixed names of the lane's files are not renamed here.
## Rest round 2, lane L12 (branch `native/rest2-L12`, from `native/rest2-plan` 2e353bc3; MusyX files `game/audio/musyx`, 141 files; code only, build only)

Done:
- Registry macro calls: 243 sites in the lane's files before, 4 after (2 `osYieldThread` that are now the real function of `nat_platform.h` and that `end_state_audit.py` counts because `rom_calls.h` defines a macro of the
  same name, 1 `rom_bzero` of the work area, 1 `rom_osWritebackDCache` in the thunk of `hw_stream_loop_pad` that the harness keeps in its call log). 155 sites became direct calls by `tools/native/directize.py`
  (fixed: it treated every call statement as a prototype and so reverted 75 sites, and a call without arguments never matched its arity), 28 by hand (typed `Emitter`, `VoiceState`, `AudioState`, `SequenceNode`,
  `SequenceContext` operands instead of `nat_map_n64`), the rest were mentions in comments (`name()` written as `name`).
- Records added to the spec (`tools/native/heap_types.spec`, regenerated: `types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md`): `ControlSource` / `ControlInput` and `VoiceState.input[9]`
  (replaces 72 scalar members `inputN_controller` .. `inputN_count`; `inpInit` and the nine `inpGet*` read the record, they call `synth_input_eval` on `&voice->input[k]`; `MX_INPUT_ADDR` stays for the lane that still passes
  the address to `synth_input_select`) and `SequenceRequest` (`SequenceContext.request`, `request_result`, `request_pending` replace 19 members with placeholder names such as `valueFE0`, `firstFE4`, `pending_FF4`,
  `request_pad_4046`). `seqCrossFade` copies the request as a record, calls `seqPlaySong` / `sndSeqPlayEx` with the stream pointer and the options record (no frame cell), `seq_track_events_handle` runs the stored request
  with `&CTX->request`. The hand records of `nat_audio_types.h` (`ControlInput`, `ControlSource`) and `nat_seq.h` (`SequenceRequest`) are gone.
- Platform objects: the engine lock and the PI completion queue are `OSMesgQueue` objects (`hw_lock_queue`, `hw_dma_queue`, `musyx_os.h`), created by `hw_lock_init` / `hw_dma_init` and used with `osRecvMesg` /
  `osSendMesg` / `osYieldThread` of `nat_platform.h` in `hwDisableIrq`, `hwEnableIrq`, `hwIRQEnterCritical`, `hwIRQLeaveCritical`, `hw_dma_wait`, `hw_task_wait` (the first five and `hw_dma_init` are lane L11 files: the
  queues of one family had to change together). The interrupt mask around the AI index in `snd_audio_frame` and the cache operations of `hw_sample_cache_init` / `hw_voices_alloc` vanish (one thread runs at a time,
  the cache is host memory); `rom_sqrtf` is `sqrtf`; `os_shim.c` gets `osYieldThread` (no-op, as the hand adapter was) until `nat_platform.c` replaces it.
- Typed interfaces: `hw_task_submit(const AudioBlock *, u16)`, `sndSeqPlayEx(group, item, const u8 *stream, const SequenceOptions *)`, `sndConvertMs(u32 *)` (its seven callers, all in lane L13 files, pass the
  word they already held), `hw_env_attack` / `hw_env_release` / `hw_voice_activate` on `AudioState` (was the heap name `heap_8010FC80_3328`), `hw_voice_activate` and `sndConvertMs` no longer use `LD` / `STR`.
- Builds (measured, -j2, build dirs under `/tmp/native-rest2-L12*`, deleted afterwards): `game/runtime` library (1,173 port objects, 98 hand objects, 18 shim objects), `make -C game lib`, the headless runner link
  (`tools/playable/run --build-only`), `-fsyntax-only` of every lane file and of `tools/native/harness/{dc_main,state_native,state_identity}.c`. No test run.

Measured (`tools/native/end_state_audit.py` counting rules over the 141 lane files), before / after: addr 0 / 0, cpu 0 / 0, dispatch 0 / 0, goto 0 / 0, image 1 / 1, macrocall 243 / 4, bridge 926 / 899, lit 305 / 301, name 171 / 151.

Left, with the reason:
- bridge 899: 835 of them are the registry thunk of each function (`PPRet`, `PPArg`, `pp_thunk_*`, `pp_info_*`) and 36 `nat_ptr` / 14 `nat_obj_at` / 2 `nat_cell` inside those thunks. The thunk is the entry the diffcheck harness
  runs a function through (`tools/native/harness/dc_main.c` finds the function by its registry entry), and 45 of the lane's functions are still called by registry macro from files of other lanes (`rest2_plan.json`
  `hits`: `inpGet*` and `sndConvertTicks` from `synth_voices_update`, `sndPushGroup` / `sndPopGroup` / `sndQuit` ... from `audio_init.c`, `sndRand` from the `synth_mcmd_*` files, ...). They go with the registry in the final lane.
  The other 64 are address views of memory the model does not type: `nat_map_n64` / `nat_map_host` / `nat_obj_at(NAT_SID_AudioBlock, ...)` of the command buffers (`hw.sfd_current`, `hw_frame_begin`, `hw_subframe_build`,
  `hw_voice_build_sfd`, `snd_audio_frame`: the buffers are `mx_alloc` heap blocks whose records are 2584 bytes natively and 2576 on the N64, and `hw.cmd_cursor*` are state words that hold their addresses), the sample cache
  nodes (`hw_sample_cache_init`), and the `MX_ADDR` / `MX_PTR` helpers of `musyx_native.h` that other lanes' files still use.
- macrocall 4: see above. `rom_bzero` of the work area (`hw_voices_alloc`): the area is mixer scratch that the mixer reads from the image; its native form is `AudioBlock.work` as a buffer owned by the mixer (lane L16).
- Resource memory: `mxr_ptr` / `mxr_from` / `mx_ld_u32` (macro command words of `macHandle`, sound group records of `seqPlaySong`, `snd_group_slots`) read sound data through windows of the image. Their native form needs
  `dataGetMacro` / `dataGetLayer` / `sndPushGroup` (lanes L11 and L01: `pp_dataGetFX`, `pp_sndBSearch`, `snd_compare`, `mx_free` are their interface rows) to return pointers to loader-owned buffers first.
- `hw_dma_list_reset` / `hw_dma_list_start` / `hw_codebook_cache_*`: the request list `recs` is passed to `dma_list_start` (lane L15, memory) by its address and the completion queue by `0x800382B0`; the PI
  service takes tokens for cart addresses. `hw_frame_callback_install` / `_remove` register `snd_audio_frame` by its ROM address (`audio_frame_callback_set`, memory lane). These need that service typed first.
- name 151, lit 301: the placeholder names are generated roots and heap records of the state model (`heap_8010FC80_6144`, `head_038358`, `unk_8003835C`, `arr_8004FDA0_t`, `seq_80043EB0`, `unk_2c`, ...), named from address
  by `gen_native.py` from `tools/refactor/names/*.tsv`; a readable name is a change of those tables (all lanes use them), not of the lane's files. 139 of the lit hits are the ROM address of `pp_info_*`, the rest are
  addresses in header comments (state words, queues, tables) and the two callback addresses above.
- Merge notes: `hwDisableIrq.c`, `hwEnableIrq.c`, `hwIRQEnterCritical.c`, `hwIRQLeaveCritical.c`, `hw_dma_init.c` (lane L11) and `synth_mcmd_{portamento,wait,vibrato,panning,setup_lfo}.c`, `synthVolume.c`,
  `synth_volume_ramp_start.c`, `synth_layer_start.c` (lane L13) were edited for the queues and for `sndConvertMs(u32 *)`; `synth_mcmd_*_select.c` keep working through `MX_INPUT_ADDR`.

### Rest round 2, lane L13 (154 files of `game/audio`, branch `native/rest2-L13`, built, not run)

Branch from the plan commit 3d1204a4, with `native/rest2-L12` merged (the `ControlInput` records of `VoiceState.input[9]`). Changes:

- 95 registry macro sites by `directize.py` and 8 pool lookups by hand are direct calls of the native function (`directize.py`: it now unwraps `MX_ADDR(...)` arguments; the pool lookups of `snd_pool_find_*` and `snd_group_insert_*` call the typed functions without `mxr_from`; `snd_cmd_alloc` results are `SndCmdSlot *`, not a truncated `(u32)` of the pointer).
- `sndConvertMs` takes `u32 *` and multiplies in place (it was `LDR`/`STR` on an address); its seven callers use a local word instead of an emulated frame slot (`NAT_FRAME_SLOT`, `mxl_slot`): `synthVolume`, `synth_mcmd_panning`, `_portamento`, `_setup_lfo`, `_vibrato`, `_wait`, `synth_volume_ramp_start`. `synth_mcmd_set_adsr` passes a local `u16[4]` to `pp_hwSetADSR`, `snd_reinit` a local frequency to `pp_hw_reinit`.
- The nine `*_select` commands call `pp_synth_input_select(state, &state->input[k], command, flag)` on the voice's records.
- `snd_handle_lookup` and `snd_priority_calc` are `pp_` functions (the unprefixed names were the registry macros); comments of `musyx_rsp.h` and `rush_lz.h` do not name the memory image.

Audit counts of the 154 files (`end_state_audit.py` patterns), before -> after: addr 0 -> 0, cpu 0 -> 0, dispatch 0 -> 0, image 3 -> 0, macrocall 197 -> 78, bridge 1174 -> 1128, lit 320 -> 320, name 307 -> 307, goto 0 -> 0. Of the 78 macrocall hits 38 are comment text, 18 are `rom_osSendMesg` / `rom_osRecvMesg`, 22 are the calls listed below. Of the 1128 bridge hits 1047 are the `pp_thunk_*` / `pp_info_*` / `PPArg` / `PPRet` boilerplate of the registry entries and 81 are `nat_map_n64` / `nat_ptr` / `nat_obj_at` / `nat_cell` outside thunks (268 before the lane).

Builds (`-j2`, `/tmp/native-rest2-L13`, deleted afterwards): `game/runtime` library, `game` library (`CFLAGS` with `-Igame/runtime`: the default flags of `make -C game lib` do not find `pp_rt.h` for `ai/ai_drive.c` and `ai/ai_path_nearest.c`, unchanged by this lane), headless runner link, `-fsyntax-only` of `dc_main.c`, `state_native.c`, `state_identity.c`.

Left, with the reason:

- `pp_thunk_*` / `pp_info_*` of the 154 files (1,047 bridge hits): the entries are listed in `registry_prod.c`, `game/tests/oracle_musyx/registry.c` and called by ROM address from files of other lanes; the registry is deleted by L16.
- `rom_osSendMesg` / `rom_osRecvMesg` on the queues 0x80142728 (command lock) and 0x801427A8 (sound command queue), 18 sites in `snd_play`, `snd_start_cmd`, `snd_free`, `snd_params_set`, `snd_listener_add`, `snd_listeners_free`, `snd_cmd_music_fade_post`: the queues are created in `boot_gfx.c` and used by files of other lanes (frontend, memory, modes, boot) and by the sound thread; a native `OSMesgQueue` has to replace all of them at once.
- `list_remove`, `list_insert_before`, `pool_node_remove` (`snd_listener_add`, `snd_listeners_free`, `snd_node_requeue_state3`, `skid_marks_fade`) and the u32 head / tail words of `snd_listener_list`, `snd_listener_free_list`, `snd_wait_list`, `list2`: the callees are L15's and take the header through the shadow of `nat_links.h`; the members are read as u32 by `sound_emitters_spatialize.c`, `sound_cmd_thread.c`, `sound_frame_update.c`, `voice_play_3d.c`, `nat_sndnode.h`, `hud/snd_listener_voice_pools_init.c`, `boot_gfx.c` (other lanes); retyping them in `heap_types.spec` breaks those files.
- `dataInsertCurve` / `Keymap` / `Layer` / `Macro` payload addresses (`snd_group_insert_*`), `dataGetCurve` (`synth_mcmd_set_adsr`): L11's callees with an address interface; the resource data has no native model (`mxr_ptr` windows over the residue).
- `hw_stream_loop_pad(arr_8004FA50[i].buffer, ...)`: the stream buffer is a run of the emulated image; `arr_8004FA50.buffer` stays a u32.
- `race_countdown_numbers_draw`, `res_palette_find`, `skid_marks_fade`: `prim_alloc`, `poly_record_set` / `_free`, `vec3_mul_mat3_signed`, `sprintf`, `strcpy`, `bsearch` (with the ROM comparator address), `MBOX_FindTexture_Err` take addresses of locals and tables; the callees belong to render / libc / hud lanes.
- `name` (307 hits): the roots and records are generator names (`snd_engine_8004FA18`, `arr_800504C8`, `heap_800992AC_5440`, `unk_80056208`, `cmd_t.unk_0` ...) used by files of other lanes; a rename needs the names and one rename over all users.
- `lit` (320): the 154 `pp_info_*` ROM addresses and the queue addresses above.
## Rest round 2, lane L14 (branch `native/rest2-L14`, from the plan commit 3d1204a4; code only, build only)

Lane L14 of `tools/native/rest2_plan.json` (99 files: 66 of `save`, 32 of `audio`, `libc/bsearch.c`). Measured with `end_state_audit.py`'s patterns over the 99 files, before -> after: addr 0 -> 0, cpu 0 -> 0, dispatch 0 -> 0,
image 0 -> 0, macrocall 246 -> 95, bridge 851 -> 728, lit 457 -> 383, name 254 -> 237. The macrocall counter matches a native function whose name equals a macro name (`pak_note_flush`, `scene_node_show`,
`snd_handle_lookup`, ...), so 53 of the 95 are direct calls that stay counted; the registry macro uses left are 42. 450 of the 728 bridge hits are the thunk glue of the 99 files (`PPRet` 196, `PPArg` 98,
`pp_thunk_*` 156): the thunks are the registry side of every function and go with the registry (L16).

- Platform queues (`native/nat_host.h`, `nat_host.c`): `nat_snd_lock` / `nat_snd_lock_take` / `_give` (the sound command lock, 0x80142728) and `nat_si_queue` / `nat_si_queue_create` / `nat_si_lock_take` / `_give` (the serial
  interface lock of the pak, controller and rumble code, 0x801497D0, still created under the game flag `siq_created`); the 21 lock sites of the audio units, the SI queue sites of `pak_lock`, `pak_note_flush(_locked)`,
  `pak_port_flush` and the heap lock of `pak_note_image_free` take the queue objects; `pak_note_flush` is called with the handle.
- Voice requests: the request lists are typed list operations on the request nodes in `voice_request_post.c` (`pp_voice_request_post`, `voice_req_free_detach`, `voice_req_find`; `native/nat_voice.h`); the six copies
  of the post routine in `voice_request_start`, `_stop`, `_volume_set`, `_surround_pan_set`, `_doppler_set` (and `_pan_set`) are the direct call. The request node's `next_link` is a `heap_800A4CB8_1536 *` (spec `ptrfield`).
- `native/nat_list.h`: the generic list routines (`pp_list_insert_before`, `pp_list_remove`) called on the typed headers whose layout is that of `NatList` (compile time check `NAT_LIST_CHECK`): the note lists of
  `pak_note_link`, the ghost lists of `ghost_entries_drop`, `pak_note_scan`, `pak_ghost_entry_add`.
- Typed calls: `pp_pak_note_mark_dirty(handle, member, size)` takes the member of the data block (eight profile units, `pak_note_check_repair`; the thunk keeps the address entry `pak_note_mark_dirty_at`);
  `pp_profile_ctrl_config_set(ref, const u8 *)`; `pp_profile_option_set / _get`, `_car_part_set`, `_car_parts_default_set`, `_car_set`, `_view_set`, `_controls_default`, `pak_note_delete`, `pp_pak_note_load`,
  `pp_pak_entry_alloc`, `pp_pak_block_verify`, `pp_pak_note_image_free`, `pp_lang_update`, `pp_update_viewport`, `pp_res_*`, `scene_node_*`, `pp_results_screen_mode_set`, the sound callees of the emitter, frame
  update and play units (`snd_handle_lookup` returns the node; `pp_tree_walk` with a local rank counter), `pp_text_ellipsize_to_width` / `pp_text_draw` on a local buffer.
- libc on typed arrays: `strcmp` / `strncmp` / `memcmp` / `memcpy` / `memset` for the names and control config of the ghost and profile units; `profile_init` clears the slot but its data link and the block with `memset`.
- ROM name strings are model arrays (spec): `pak_note_game_name` (0x801211BC), `pak_ghost_ext_name` (0x801211C8), `profile_cheat_name` (0x801211CC).
- Build: `make -j2 -C game/runtime lib` (1,173 port objects, 98 hand objects, 18 shim objects) and the link of the headless runner (`tools/playable/run --build-only`) pass; no test suite was run.

Not converted, with the reason:
- The sound command queue sends (0x801427A8; 7 sites): the consumer is `sound_cmd_thread.c` (L02) and the queue is a scheduler client; the sends stay registry sends until the consumer takes `OSMesgQueue` objects.
  The other users of the lock and SI queue outside this lane (`boot_gfx`, `boot_spine`, `sound_cmd_thread`, `audio_options_setup`, `pad_init`, `rumble_init_all`, ...) must switch to the same accessors when their lanes are merged.
- Shared u32 link words (`voice_req_free_list.head / tail`, `voice_entity_*_list.head`, `snd_playing_list`, `event_list`, `snd_priority_tree.root`, the blit handles of the ui boxes) have users in other lanes that
  pass them to the registry macros (`pp_ai` casts), so they are not retyped here; `tree_insert`, `snd_node_requeue_state3`, `RemoveBlit` and the entity list calls stay.
- The note image (the heap payload behind `PakNote.enabled`: image bytes plus the dirty bitmap behind the file), `pak_dirty_mark` / `pak_dirty_next` (u32 range addresses), `osPfsReadWriteFile`, `rom_osWritebackDCache`
  (the OSPfs record inside the pak state, a platform object that `boot_pfs.c` (L02) owns), the ghost block and its checksum (`pak_block_verify`, `ghost_load_inflate`: the checksum runs over the raw N64 bytes of a
  typed header and an unmodelled stream), `heap_poison` of the note image header, `bsearch` (u32 element addresses), `pak_state_reset` (clears the 772 bytes of the record, the OSPfs part included).
- The callback and function-address words stored in records (`note->func`, `note->func_arg`, the car slot `cb`: 0x80094C28, 0x800949D4, 0x80093B20) and the ROM data addresses of the sound tables have no function pointer
  members in the spec.
## Rest round 2, L15 (math, memory, inflate, unlocks, libc, save, crash; branch `native/rest2-L15`)

Measured by the lane's counter over the 136 files of the lane (`end_state_audit.py` patterns; before = the plan commit 3d1204a4):

| | before | after |
|---|---:|---:|
| bridge | 993 | 57 |
| macrocall | 201 | 122 (about 100 are the name of a native function that equals a `rom_calls.h` macro name: the file's own prototype or definition, or a direct call; 21 are registry sites) |
| addr | 6 | 4 (the names `pp_memcmp` / `pp_memmove`) |
| dispatch | 2 | 0 |
| image | 3 | 0 |
| goto | 1 | 0 |
| lit | 451 | 225 |
| name | 146 | 139 |

What changed. The `pp_thunk_*` and `pp_info_*` registration glue of the 130 function files is removed together with its registry entries (`registry_prod.c`, the oracle registries under `game/tests`); `crash10_adapters.c` keeps the one entry of `crash_effect_spawn` (its thunk is in `crash_effect.c`, L01). `deflate_thunk.h` stays until `deflate_mem.c` (L01) drops its thunk. Callees with a typed native function are called directly (`gc_rom_sinf` / `gc_rom_cosf`, `pp_atanf`, `mat3_rotate_*`, `car_place_on_path`, `b_803914B4_hit_event`, `b_8039244C_hud_teardown`, `bsp_resource_request`, `res_slot_release`, `pp_ui_box_release`, `pp_results_screen_mode_set`, `poly_record_free`, `pp_res_debug_hook`, `pp_pool_linked_list_init`). The profile and statistics functions take the model's records instead of harness views: `profile_view_get`, `profile_track_option_get`, `stats_totals_accumulate`, `records_merge_player` take a `ProfileRef`; `track_coin_mark_collected(index, bit)` reaches the note block of the default slot or the player's handle; `records_reset()` / `records_tables_clear()` clear `rank_ids`, `rank_weights`, `stunt_stats`, `battle_stats`, `obstacle_stats`, `circuit_stats` and the name tables; the totals are added into those typed globals. `SkidPool` in `heap_types.spec` gained `doubly`, `count`, `size`, `mem` (the four `unk_8015522x` roots are gone from the generated files). `game/native/nat_locks.[ch]` gives the sound, heap and Controller Pak locks as platform queues (`nat_lock_create` / `nat_lock_take` / `nat_lock_give`); `heap_*`, `event_post` and `rumble_thread_main` use them. `unlocks.h` (the layout header of the old hand port) is under `game/unlocks/test/`. `highest_set_bit` has no goto.

Not done, with the reason (each is shared state or a callee owned by another lane):
- Lock queues at ROM addresses still used by files of other lanes (`rom_osRecvMesg(0x80152770u ...)` in `heap_alloc_at`, `heap_free_locked`, `heap_compact`, `deflate_mem`; 0x80142728 in about 60 audio, frontend, race files; 0x801497D0 in `pak_lock`, `pak_note_*`): those sites move to `nat_lock_*` in their lanes; until then a lock taken by address and one taken by id are different queues.
- The heap: payload addresses, the handle tables and their slot words are raw heap words (`nat_peek_u32` / `nat_poke_u32`, `rom_memset` of a slot array, `nat_map_host` of a slot as block owner). `Heap.tbl_slots` / `tbl_next` are read by `heap_free`, `ghost_entry_images_release`, `stat_race_end`, `pak_note_image_free` and `nat_heap.c`, so they cannot change in one lane. The 8 address-interface callees of the lane (`block_alloc`, `heap_block_alloc`, `heap_block_find`, `tbl_slots`, `tbl_next`, two `level_list`, `pfs_of`) wait on that and on the display-list and Pfs records.
- `event_alloc` / `event_post` list calls (`list_remove`, `list_insert_before` on the u32 `event_list` / `event_free_list` heads, used by sound and boot files), the pool functions (`pool_node_remove`, `pool_linked_list_init` walk nodes by the N64 stride `size`; `skid_pool.mem` is a native array of larger elements), `dma_thread_main` (its queue is the completion queue of `dma_list_next`, L01, and `audio_thread`), `rumble_thread_main` scheduler client and OSPfs (`PakState` is not an `OSPfs`), `res_chunks_rebase` / `lookup_with_output` (the chunk tables are bytes of a loaded resource, `ResTab` shadows), `res_load` (`nat_res_fill` on a block address), `pak_note_mark_dirty` addresses in `profile_track_set` / `profile_view_set`, `rank_ids` owner words stored as `(s32)nat_map_n64(handle)` (the member is `s32` for six files of other lanes), `results_boxes[].handle` and `race_hud` blit words as `u32` handles (members used by frontend files).
- `pp_memcmp` / `pp_memmove` are counted as addr by the pattern `pp_mem*`; the names stay because the callers of other lanes use them.
- The oracle registries and `tools/native/proof/tree_walk.c`, `tools/native/tree_test.c` still name `pp_thunk_tree_walk`; `diffcheck` needs a typed entry for the functions whose thunk is gone (code phase only).

Builds (`-j2`, build dirs under `/tmp/native-rest2-L15*`, deleted afterwards): `game/runtime` library, the headless runner link (`tools/playable/run --build-only`), `-fsyntax-only` of the harness files that include `native/types.h`.

## Rest round 2, integration (branch `native/rest2`, from `native/rest2-plan` 2e353bc3; code only, build and one boot)

Merged in order: the plan commit (cherry-picked from `native/rest2-L16`), then `native/rest2-L01` .. `L16`. Conflicts: the plan section and `audit_summary.json` (both kept / regenerated), `directize.py` (the first lane's version kept), `rom_calls.h` (a hunk keeps only the macros both sides kept; a macro either lane dropped stays dropped), the `#undef` / include blocks of about 40 files (the lane that removed `rom_calls.h` wins, the declarations of both are kept), `options_screen_draw.c`, `physai_adapters.c`, the musyx `sndConvertMs` family (L12 reads the frame word with `nt_rd32`, L13 keeps locals), `nat_locks.h` (add / add). The generated files (`types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md`, `native_raw.tsv`) were regenerated with `gen_native.py` after every merge that touched the spec: 12,952 roots, 3,146 structs, 194,212 members at the end.

Things the merges broke that no textual conflict showed, found by the build and the boot, and fixed:
- L15 had removed the `pp_thunk_` / `pp_info_` glue and the registry entry of 130 functions whose registry callers (macros in `rom_calls.h`, `pp_call_*` literals) exist in other lanes: `heap_alloc` returned 0 through the loud stub and the boot crashed in `nat_heap_block_find`. The glue and the 130 entries of `registry_prod.c` are back (count 1,172); the thunks of nine functions whose signature L15 changed were rewritten for the typed signature (`records_reset`, `records_merge_player`, `stats_totals_accumulate`, `track_coin_mark_collected`, `pool_header_init` through `pool_linked_list_init` by address as the ROM does, `rumble_thread_main`, `tree_insert`, `strstr`). This also keeps the diffcheck harness entry (`dc_find` through `pp_info_*`) of these functions.
- L11's `hwInit` took the sample rate by value while `sndInit` (L13) passes the word `hw_ai_init` rewrites; `hwInit` takes `u32 *` again (the AI ring was sized 12,288 instead of 6,144 bytes and `hw_voices_alloc` asserted: the audio voices are the model root at the address the original's allocation order gives).
- `race_replay_step` (L11, `f32 *`) against the `u32` declaration of `race.h`; `snd_handle_lookup` / `snd_priority_calc` renamed `pp_` by L13 and called by the old names from L14 files; `vec3_inv_len` root name (the generator names a root after a free function name: with `helpers.c` gone the root is `vec3_inv_len`); `gc_rom_sinf` / `gc_rom_cosf` (the file went with L03's hand sources) are `nat_rom_sinf` / `nat_rom_cosf` in nine game files and `gcb.c`.
- The font lock: L01 made it the native `nat_text_lock` (created by `game_late_init`) while twelve files of other lanes still took the registry queue 0x801461D0, which nothing creates any more: the game thread blocked in `text_style_reset`. All 12 files take `nat_lock_take(NAT_LOCK_FONT)`; `nat_locks.h` (font, sound, Controller Pak) now sits on the host queues of `nat_host.c` through `nat_lock_ids.h` (`nat_lock_create / take / give` by id: heap, sound, pak, font), the same objects `nat_heap_lock_take`, `nat_snd_lock_take`, `nat_si_lock_take` use, so a lock taken by id and through the inline excludes itself.
- The voice request lists: L14 made the request nodes typed and the post/detach operations native; `voices_update`, `voices_init`, `snd_cmd_music_fade_handle` (L06 / L13 / L14 files) still called the registry `list_remove` / `list_insert_before` on the same lists and the sound thread crashed on a request without a voice. They call `voice_req_release`, `voice_req_free_insert`, `voice_req_free_detach` (`voice_request_post.c`).
- `Rush2049-Mac/Sources/GameCoreBridge/gcb.c`: the hand input and hand physics ports (`game/input/input.h`, `game/physics/car_physics.h`) went with L03; the bridge keeps its pad words (`InContPad` local), the registry ports of `car_controls`, `pad_process` and `process_inputs`, and no hand `car_pre_phase` / `car_integrate` (`GCB_STEP_HANDPHYS` is accepted and ignored; the legacy `GCB_STEP_INPUT` step has no host pad_read stage any more).
- `tools/playable/run` linked the deleted `physics/helpers.c` and `physics_host.c`.

Address view, what went: `nat_mem_snapshot` (no user), `pp_f2i_s64`, `pp_f2i_u64`, `pp_cv_s8`, `pp_cv_u8`, `pp_cv_u16`, `pp_div_s64`, `pp_rem_s64`, `pp_div_u64`, `pp_rem_u64` (no user). Checked by a scan of every `pp_` / `gc_` / `nat_` name declared in `core.h`, `pp_rt.h`, `nat.h`, `nat_host.h`, `nat_thunk.h` against all non-test sources: the rest of the view (`nat_mem_r8` .. `nat_mem_copy`, `nat_attach`, `nat_boot_import`, `nat_export`, `gc_mem_ops`, `gc_r*` / `gc_w*`, `pp_ld_*` / `pp_st_*`, `nat_ptr`, `nat_map_n64`, the residue image) has users: the boot and kernel spine (`boot_*`), the registry thunks, `race_load.c`, the renderer's display-list reader, `gcb.c`. Nothing else could be removed without the lanes' remaining work (the kernel and boot on `nat_platform.c`, the display-list consumer, the registry).

Build (measured, `-j2`, `/tmp/native-rest2`, deleted afterwards): `make -C game/runtime lib` (1,173 port objects, 98 hand, 18 shim), `tools/playable/run --build-only` (runner links), `make -C game lib` with the runtime include path, `-fsyntax-only` of `dc_main.c`, `state_native.c`, `state_identity.c`, `cd Rush2049-Mac && ./build.sh` ("Build complete"). Boot: `tools/playable/run --script scripts/title.txt`: state 1 at field 23, 2 at field 26, title (0x40000000) at field 206, 600 fields, 290 frames, 0 stubs, identical STATE / SUMMARY lines to a run of the base 2e353bc3 built the same way.

`end_state_audit.py` (measured on the merged tree; class prod / header, outside the test class):

| | addr | cpu | dispatch | bridge | lit | name | goto | image | macrocall |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| base + plan, prod | 1,519 | 0 | 96 | 14,058 | | | | 143 | 4,821 |
| base + plan, header | 210 | 0 | 1,210 | 2,413 | | | | 131 | 1,249 |
| merged, prod | 1,138 | 0 | 89 | 13,274 | 6,179 | 5,200 | 46 | 117 | 2,602 |
| merged, header | 199 | 0 | 720 | 1,449 | 2,570 | 2,022 | 0 | 86 | 741 |
| merged, other | 0 | 0 | 0 | 4 | 788 | 211 | 19 | 2 | 28 |
| merged, test | 10,155 | 72,390 | 2,690 | 2,252 | 11,775 | 9,145 | 4,629 | 291 | 24 |

Outside the test class: addr 1,337, cpu 0, dispatch 809, image 205 (124 files). Not zero: addr 742 of the 1,337 are `game/boot` (`boot_pfs` 186, `boot_inflate` 172, `boot_spine` 121, `boot_os` 110, `boot_libultra` 76, `boot_online` 37: the kernel, the boot spine and the PFS / inflate emulation on kernel objects at fixed addresses; their replacement is `nat_platform.c`, which defines the names `core/os_shim.c` defines and is not linked), `race_load.c` 118 (loader words with no spec root), the view itself (`pp_rt.h` 92, `shims.c` 77, `core.c` 46, `native_ser.c` 37, `state.h` / `records.h` 72) and 41 other files with a few hits; dispatch 709 of 809 are the macro definitions of `rom_calls.h` (they leave with the registry); image 205 are the renderer's display-list reader (`rdl*.h`, `rdl_live.c`, `rdl_interp.c`), `core`, `native_ser.c`, `pp_registry.c`, the battle and track memory mirrors. Each of these is a lane's "left" item (L01, L02, L06, L07, L10, L16) and was not attempted in this integration. Test class: untouched.

Not done in the integration: `converted.tsv` (rows of changed files stay NOTRUN until the Test phase; the diffcheck json it is made from does not exist before it), the oracle registries under `game/tests` and `game/physics/test` (`pp_registry_count` of their own tables, `phys_phase_*` signatures: rebuilt in the Test phase), `tools/objects/mutants.sh`.

## Rest round 3, plan (branch `native/rest3-plan`, from `native/rest2` fb8e0cac; code only, nothing run)

`python3 tools/native/rest3_plan.py` (from `rest2_plan.py`; writes `tools/native/rest3_plan.json`) measured the tree exactly as `native/rest2` leaves it. Changes to the tool: a static function has callers in its own file only (a same-named static elsewhere is another function; this removed the false joins between `texture`, `width`, `profile_ref`, `peek_word`), a typed alternative is found through function-pointer parameters (`osCreateThread`), the sound lock users are one unit, and the lanes are assembled by theme. The generated files, `heap_types.spec` and `audit_summary.json` are unchanged by it.

**Audit** (`end_state_audit.py`, identical to the table of the round 2 integration):

```
class               addr       cpu  dispatch    bridge       lit      name      goto     image macrocall
prod                1138         0        89     13274      6179      5200        46       117      2602
header               199         0       720      1449      2570      2022         0        86       741
generated              0         0         0         1     12950   1708340         0         0         0
runtime-other          0         0         0         0         0         0         0         0         0
other                  0         0         0         4       788       211        19         2        28
test                10155     72390      2690      2252     11775      9145      4629       291        24
```

Outside the test class: addr 1,337 (124 files carry addr, dispatch or image hits; 1,164 functions or file-scope units; `hits.by_file` has each by file and function), cpu 0, dispatch 809 (709 are the macro definitions of `rom_calls.h`), image 205. The lane totals reproduce the audit (addr 1,337, dispatch 809, image 205, macrocall 3,371, bridge 14,727).

**ROM / overlay functions with no C definition anywhere in game/** (`rom.no_c_definition`): 51. Of the 1,662 live ROM functions, 59 have no registration and nothing in the game calls them by registry; 8 of those have their C inside a parent definition (`highscore_entry_anim` in `highscore_name_entry_draw`, seven battle functions in `battle_player_hud` / `battle_weapons_update` / `battle_frame`), which leaves 28 `write` (no C anywhere: `osViModeTableGet`, `__osSpDma`, `__osTlbInit`, `osPiGetAccess`, the dispatcher and thread queue functions ...), 19 `folded` (only named by the hand kernel and shim sources: `osViInit`, `__osPopThread`, `__osProbeTLB`, `guOrthoF`, `guPerspectiveF`, `dll_init` ...) and 4 compiler support routines (`__udivdi3`, `__ashldi3`, `__muldi3`, `__floatundisf`: the C operator). The 51 are written in L03 in `game/libultra/`. Fifteen more addresses are served only by the shim table of `runtime/shims/shims.c` (C with address interfaces; they are interface callees of L16).

**A registry call to an address that has no registration** (`rom.reached_without_any_registration`): `crash_detect` 0x800E0B20, called as `rom_crash_detect(addr)` at `game/physics/sym.c:54` (lane L10), has its C in `crash/crash_detect.c` but no `pp_info` since L15 removed the registration glue of the crash files; the macro runs the loud stub and returns 0, so crash detection is skipped in that path. `crash_wreck_timer` 0x800D138C has no registration either and no registry call site (it is called by name). The integration restored 130 registry entries; these two were not among them. L10 replaces the call by `crash_detect(car)`.

**Callees with an N64-address interface** (`iface`): 169 rows (151 functions, 14 with a typed alternative that exists) outside the address view, 112 address-view primitives in `core`, `runtime`, `native`. No callee without a typed alternative has a caller outside its lane. Registry call sites: 2,599 macro sites and 41 literal sites over 394 callees; 600 link-word sites (`nat_map_host` / `nat_ptr*`).

**Lanes** (weight = 3 x (addr + dispatch + image) + 2 x macrocall + bridge / 2 + 8 per address-interface callee; deleted registry files weigh 1; L03 adds 8 per function to write):

| lane | content | files | weight | addr | dispatch | image | macrocall | bridge | iface callees |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| L01 | hub callees, the sound lock, the boot kernel files, and all their callers | 156 | 5883 | 594 | 45 | 15 | 1139 | 2134 | 72 |
| L02 | Controller Pak file system (`boot_pfs.c`) onto the typed OSPfs | 1 | 921 | 186 | 4 | 1 | 21 | 69 | 34 |
| L03 | `race_load` / audio threads / small boot files onto the platform layer; the 51 functions with no C | 15 | 875 | 120 | 2 | 0 | 27 | 110 | 3 |
| L04 | display-list reader, Mac bridge (`gcb.c`, Swift), hand input and modes | 50 | 462 | 5 | 2 | 35 | 85 | 300 | 2 |
| L05 | frontend, hud | 108 | 675 | 0 | 3 | 0 | 112 | 789 | 6 |
| L06 | camera, hud, render | 75 | 672 | 0 | 0 | 0 | 198 | 536 | 1 |
| L07 | render, track | 90 | 673 | 0 | 0 | 1 | 169 | 616 | 3 |
| L08 | objects, track | 67 | 669 | 1 | 4 | 11 | 193 | 471 | 0 |
| L09 | physics, objects | 69 | 672 | 3 | 4 | 0 | 177 | 578 | 1 |
| L10 | race, physics, battle, hud | 69 | 775 | 1 | 9 | 8 | 120 | 578 | 24 |
| L11 | audio, cars, ai, battle | 87 | 674 | 33 | 3 | 3 | 108 | 571 | 7 |
| L12 | audio | 194 | 673 | 0 | 0 | 1 | 20 | 1245 | 1 |
| L13 | audio | 149 | 669 | 0 | 0 | 0 | 46 | 1122 | 2 |
| L14 | save, memory | 93 | 670 | 0 | 1 | 0 | 110 | 718 | 11 |
| L15 | math, memory, inflate, libc | 107 | 580 | 6 | 1 | 0 | 86 | 742 | 2 |
| L16 | address view, registry and platform link-in removal (after every other lane) | 72 | 2832 | 388 | 731 | 130 | 760 | 4148 | 112 |

L01 is one component and cannot be split under the rule that a callee and all its callers change in one lane: the hub callees `pp_text_sprintf`, `pp_scene_node_tex_set`, `scene_node_create`, `heap_free`, `pp_heap_block_use_count_adjust`, `pp_sign_extend_call`, `pp_heap_free_locked`, `mx_free` (callers in 12 to 27 files each, overlapping), the registry callers of `osPiStartDma` (`boot_res_pi_read`: boot_inflate, inflate_io_wait, dma_list_next) which tie the boot kernel files (556 of the 742 address uses of `game/boot`) into it, and the 37 non-final files that take the sound lock 0x80142728 (two queues at this state: the registry queue `boot_gfx` creates and the host queue of `nat_host.c`; after the lane all use `NAT_LOCK_SOUND`). L04 holds `rdl_live.c`, `rdl_interp.c` and the files that the display-list reader joins, with `Rush2049-Mac/Sources/GameCoreBridge/gcb.c` (134 addr, 31 image, 12 dispatch by the audit patterns), the four Swift files that name `GCB_STEP_HANDPHYS` / `useHandPhysics`, and the hand input / modes files. L16 runs after L01..L15 and also rebuilds the oracle registries under `game/tests`, `game/physics/test`, `game/runtime/test` and `tools/objects/mutants.sh`.

## Rest round 3, lane L02 (branch `native/rest3-L02`, from `c8224488`; code only, build only)

Lane L02 of `tools/native/rest3_plan.json`: `game/boot/boot_pfs.c` (addr 186, dispatch 4, image 1, macrocall 21, bridge 69, 34 address-interface callees).

- `boot_pfs.c` is the Controller Pak and Rumble Pak library on typed objects. Entry points have the signatures of `native/nat_platform.h` (`osPfsInitPak(OSMesgQueue *, OSPfs *, s32)`, `osPfsFileState(OSPfs *, s32, OSPfsState *)`,
  `osPfsFreeBlocks(OSPfs *, s32 *)`, `osPfsDeleteFile`, `osPfsReadWriteFile(..., u8 *)`, `osPfsAllocateFile(..., s32 *file_no)`, `osPfsRepairId`, `osMotorInit`, `__osMotorAccess`, plus `osPfsFindFile`, `osPfsChecker`); the helpers are
  `pfs_*` functions on `OSPfs *`, `PfsInode` (the 128 entries of one bank's inode table, host halfwords), `PfsInodeCache`, `PfsPackId`, `PfsDirEntry`, `OSContStatus` and `uint8_t[32]` pak blocks (`boot_pfs.h`).
  Big-endian pak bytes are converted at the block boundary only (`dir_decode` / `dir_encode`, `pfs_pack_id_decode` / `pfs_pack_id_encode`, the inode block pair of `pfs_rw_inode`). The 20 `PP_FRAME` frames are real locals; the
  library state (`__osPfsPifRam`, `__osMotorPifBuf`, the inode cache, `__osPfsLastChannel`) is static native; `m_copy` / `m_zero` / `m_cmp` are `memcpy` / `memset` / `memcmp`. No `pp_ld_` / `pp_st_` / `STR` / `LD` / `ST`, no registry call, no `rom_*`, no address literal.
- The hardware seam is five calls (`boot_pfs.h`, "the port"): `pfs_port_si_access_get` / `_release`, `pfs_port_pif_write` / `_read` (one 64-byte PIF block, native array), `pfs_port_queue_wait(OSMesgQueue *)`, `pfs_port_count`, and the shared
  `__osContLastCmd` (`pfs_port_last_cmd` / `_set_last_cmd`: `boot_libultra.c` reads it, so it stays one variable).
- `boot_pfs_rom.c` (new, in `lib.mk` and the runner source lists of `tools/playable/run`, `tools/loaders/build_runner.sh`, `tools/gate/standalone.sh`, `tools/standalone/equiv.sh`): the port on the emulated kernel (registry calls and the PIF buffers at
  0x80037F60 / 0x80037B30 as DMA source and target) and the 33 ROM-address entries of the library (`boot_pfs_entries`, same addresses, names, signatures and trace lines as before). Each entry reads the `OSPfs`, inode, cache and buffers its
  addresses name into native objects, calls the typed function and writes back what the call changed; queue addresses map to host `OSMesgQueue` objects.
- Behaviour notes (not reachable by a valid controller port or pak): a channel outside 0..3 answers `PFS_ERR_NOPACK` (the ROM wrote past its PIF buffer); a page number of a chain past the 128 table entries reads and writes the table modulo
  128 (the ROM read the stack bytes behind its inode buffer); the free-byte count of `osPfsAllocateFile` starts at 0 (the ROM read a stale frame word when `osPfsFreeBlocks` failed first).

Not done, with the reason:
- The registry callers of the nine osPfs / motor entry points (`save/pak_poll.c`, `save/pak_note_delete.c`, `save/rumble_thread_main.c` L14, `frontend/fe10_ptpak.c`, `L01`, `input/rumble_init_all.c` L04) are files of other lanes; they still pass N64 addresses, so the address entries and the queue / PIF port stay in `boot_pfs_rom.c` until those callers call the typed functions with an `OSPfs` object and a typed `OSMesgQueue` (the lanes that switch them delete the `rom_calls.h` macros of the same names; `boot_pfs.c` defines functions of those names, which the audit's macrocall counter reads until the macros are gone).
- The kernel side of the port (SI access queue, PIF DMA, `osRecvMesg`, `osGetCount`, `__osContLastCmd`) is `boot_os.c` / `boot_libultra.c` (L01) on RDRAM-addressed objects.
## Rest round 3, lane L03 (branch `native/rest3-L03`; code only, build only)

Files: the 15 of `rest3_plan.json` lane L03 (ten `game/boot` callbacks and set-up files, two `game/libultra`, `res_chunks_init.c`, `res_slot_fixup.c`, `race_load.c`) and the new files `game/libultra/os_kernel.h`, `os_hw.c`, `os_thread.c`, `os_exception.c`, `os_dev.c`, `os_cpu.c`, `os_vi.c`.

**Earlier commit of the branch** (`41d5d73d`): `race_load.c` on native members (venue_load, track_res_slots, level, ghost race tables, car option tables), `WorldHdr` / `WorldHdrEntry` records, typed WHDR search, direct calls; `GhostHeader.best_time`; generated files regenerated. Plan counts of `race_load.c` before it: addr 118, dispatch 1, macrocall 20; after: addr 0, dispatch 0.

**The functions with no C** (`rom.no_c_definition`): 44 of the 51 are written in C from the ROM disassembly in the seven new files, on typed objects (the two decisions below cover the other 7). `KThread` has nat_platform's `OSThread` as its first member and adds the queue link, the FPU flag and the saved `KContext` (libultra context layout); `KCpu` is what an exception sees of the processor (registers of the interrupted code, Status, Cause, EPC, BadVAddr); the RCP and PI registers are words of `NatHwReg` (`nat_hw_read` / `nat_hw_write`, address registers hold host pointers, a host hook acts on writes); the cartridge is a `NatCartBus` the host supplies; CP0 and the 32-entry TLB are the host state `KCp0`. Thread queues are NULL-ended (the ROM ends them with a sentinel of priority -1; the walks are the same for priorities >= 0). Written: `__osEnqueueThread`, `__osPopThread`, `__osDequeueThread` (ROM `dll_remove`), `osGetThreadPriority` (`dll_get_priority`), `__osDispatchThread`, `__osCleanupThread`, `__osExceptionPanic`, `__osException`, `__osExceptionPreamble` (cause decode, interrupt priority order IP7 .. IP0, the RCP interrupts in the ROM's order), `__osSendInterrupt`, `__osSpSetStatus`, `__osSpSetPc`, `__osSpDma`, `__osSpDeviceBusy`, `osDpIsBusy`, `__osAiDeviceBusy`, `__osSiDeviceBusy`, `osPiRawReadIo`, `osPiWriteWord`, `osPiReadWord`, `__osPiRawStartDma`, `osPiSetDeviceTiming` (the body is `osEPiRawStartDma`), `__osEPiRawWriteIo`, `__osEPiRawReadIo`, `osPiGetCmdQueue`, `osPiInit`, `osPiGetAccess`, `osPiReleaseAccess`, `__osPiReadDeviceType`, `osSpTaskLoad_full` (the device manager's thread body with the 64DD block loop), `__osSetSR`, `__osGetSR`, `__osSetFpcCsr`, `osCauseGet`, `__osTlbFlush`, `__osTlbInit`, `__osProbeTLB`, `__osSetGlobalIntMask`, `__osResetGlobalIntMask`, `__osTimerServicesInit` (ROM `dll_init`), `osViModeTableGet`, `osViInit`, `osViGetCurrentContext` (ROM `osGetActiveQueue`), `__osViSwapContext`. The ROM table names of a few addresses are not the routine's name (the table calls 0x8000E390 `osPiGetCmdQueue` and 0x8000DDA0 `osPiSetDeviceTiming`; the body of 0x8000DDA0 is `osEPiRawStartDma`); each definition's header lists the table name and address as `ROM:` lines. The 44 rows of `design_decisions.tsv` that said `platform` ("no native caller") say `typed` with the file. The four compiler support rows (`__udivdi3`, `__ashldi3`, `__muldi3`, `__floatundisf`: `c-operator`) were already in `design_decisions.tsv`; `guOrthoF` and `guPerspectiveF` are typed in `native/nat_host.c`, `__write_exponent` is `pp___write_exponent` (static) of the vsprintf port; those three rows are unchanged. The new sources are in `runtime/ports.mk` (built into the production library; nothing calls them yet, so the runner link is unchanged).

Differences from the ROM, all from the missing machine: a register read returns the last value written; `osVirtualToPhysical` does not exist (a DMA or frame buffer address is a pointer); the bulk handler's `a0` argument of the PI interrupt handler (the interrupted `v0`) is 0; the three VI mode records (`k_vi_mode_table`) are filled by the host, not by boot data.

**Small files**: `race_load.c`: the two bsearch comparators call `pp_strcmp` directly (registry `rom_strcmp` call gone); `res_slot_fixup.c`: the unused frame-slot address macros gone; `title_pos_calc.c`: `rom_calls.h` include and the two `#undef` lines gone; comments of the small boot files and `res_slot_fixup.c` / `viewport_setup.c` no longer carry address literals; the blit callbacks name their image record address (`BLIT_IMAGE_*`, an `origin:` comment).

**Measured** (the `end_state_audit.py` patterns over the 15 files): plan (before the lane) -> end of the lane: addr 120 -> 0, dispatch 2 -> 1, macrocall 27 -> 13, bridge 110 -> 117, lit (plan did not count) 79 at the start of this commit -> 44, name 66 -> 63. The bridge rise is the typed WHDR accessors of the earlier commit (3 `nat_obj_at`, 5 `nat_map_host` in `race_load.c`: the chunk and heap addresses the address-based callees return) and the three `nb_*` hits of the name comparator; 100 of the 117 are the `pp_thunk_*` / `pp_info_*` / `PPArg` / `PPRet` lines of the 14 files that keep their registry entry. The seven new files: 0 hits of addr / cpu / dispatch / bridge / name / image; lit 6 (the kseg constants 0x80000000 of the TLB code and the ROM address lines of `os_dev.c` header comments that are not `ROM:` lines) and macrocall 1 (`osYieldThread(` has a registry macro name).

Build (measured, `-j2`, `/tmp/native-rest3-L03`, deleted afterwards): `tools/playable/run --build-only` from a clean directory (the production library with the new sources, the runner link): no error; `-fsyntax-only -Wall -Wextra` of the seven new files and the eight edited boot / memory / race files: no diagnostic. Nothing run.

**Left, with the exact reason**
- `res_chunks_init.c` (nb_get_u32 / nb_put_u32, 14 bridge hits) and `res_slot_fixup.c` (`nat_map_host`, `nat_map_n64`, `nat_word_get` / `nat_word_put`, the `res_word` / `res_word_add` interface callees): the chunk header, the entries' offset words and the texture / palette / object records are bytes of the resource block in the emulated heap, big-endian words that the address-based callees (`res_chunk_find`, `lookup_with_output`, `dl_relocate`, `dl_image_addrs_rebase`, `res_models_mirror_apply`, owned by other lanes) read by address. A native struct cannot be laid over those bytes (the native state is native-endian, the block is big-endian), and the loader that builds these records with absolute pointers (`nl_res`, `nat_res_load`) is not what `res_load` calls yet. The three interface callees keep their address parameters; their callers are all in the lane and read the same words.
- `race_load.c`: 6 macrocall sites are false hits of the audit (`car_effect_pools_init` and `effect_node_pool_init` are direct declarations; the name equals a registry macro) and two real registry calls: `road_tables_init()` and `track_point_list_advance()` (L07 / L08 files whose typed entries take the road header and the point lists that their thunks gather from the memory view); the 5 `nat_map_host` sites take the address `pp_lookup_with_output` / `pp_heap_alloc` return (the same address-based callees as above).
- `boot_overlay.c` (dispatch 1, `pp_unported_call`): the overlay wrapper of the registry; it goes with the registry (L16).
- `osAiSetFrequency.c`: the file is the harness-visible port (`gc_ai_dacrate` / `gc_ai_bitrate`, the MMIO notes of `pp_mmio_note` that the oracle logs); `native/nat_platform.c` has the platform `osAiSetFrequency` but is not linked into the game library (it defines the names `core/os_shim.c` defines; L16 swaps them).
- `dcache_create_dirty_range.c`: its two parameters are the audio engine's N64 high-water addresses stored in model words, whose callers are in the audio lanes.
- The 110 bridge sites in 14 files other than the three above are the `pp_thunk_*` / `pp_info_*` registry glue (`diffcheck` enters a function through it; the registry goes with L16).
- name 63 and lit 44: `unk_*` / `arr_*` / `<struct>_<address>` roots (`unk_801247EC`, `unk_801551EC`, `track_801527A4`, `arr_8017A510`, `arr_8011A924`, `arr_80156D38` ...) and the N64 data addresses of the boot images and the resource records: renaming a root is `tools/refactor/names` + `apply_names.py`, which rewrites every file that uses the name in all lanes; it is a separate pass after the lanes merge. The data addresses (`BLIT_IMAGE_*`, the VI mode table of `viewport_setup.c`) are boot data that no native array holds.
- The harness entry (`pp_info_*` thunk) of the new libultra functions is not written: their arguments are native kernel objects (KCpu, KThread, queues), not memory-view words, and the registry rows (`registry_prod.c`, `manifest.tsv`, `ports.mk` entries) are L16's; the Test phase runs them from a state module that builds those objects.
## Rest round 3, lane L06 (branch `native/rest3-L06`, from `native/rest3-plan` c8224488; camera, hud, render, 75 files; code only, build only)

Lane L06 of `tools/native/rest3_plan.json`: 43 files of `game/camera`, 16 of `game/hud`, 16 of `game/render`. Code phase (owner decision): no diffcheck, mutation, G-ram, run_all.sh or playthrough; the check is that the game library, the native library and the headless runner link.

**Measured first.** The plan's lane totals (addr 0, dispatch 0, image 0, macrocall 198, bridge 536) hide what the lane still contains. Preprocessing every `.c` of the lane (`cc -E`, lines that come from the file itself) finds 13 registry call expansions (`pp_call_*(`): `setcamview` 2 (`osStopThread` / `osStartThread`), `tex_anim_init` 1, `trk_surface_probe` 9, `car_draw_cb` 1. `macrocall` counts every call of a function that has a `rom_calls.h` macro (the pattern is `name(`), so a direct call of a converted function counts until L16 deletes the macros: it cannot fall in this lane. `bridge` is mostly the thunk of each function (`pp_thunk_*`, `pp_info_*`, `PPArg`, `PPRet`, `nat_ptr`, `nat_map_host` on the thunk's arguments): they stay, `dc_find(addr)` -> `PPPortInfo` -> thunk is the entry of the per-function verification, the registry rows go with L16. The forms outside thunks are 41 lines (listed below).

**What changed.**
- `rom_calls.h` and its `#undef` lines are gone from 22 of the 27 files of the lane that included it (each compiles without it: no call of a registry macro was left in them).
- `car_draw_cb`: the car-mines texture lookup is the direct call `pp_res_record_find_by_name(name, 0, bank_count - 1, 0)` with the name as bytes built from the words of the name table (`mines_texture_name`: the first zero byte or 16 bytes, the length the lookup copies); the registry call and its `nat_map_n64` operand are gone.
- Spec (`heap_types.spec`, block "rest3 lane L06"; the generated files regenerated, 12,952 roots / 3,146 structs): `ptrfield camera_list_8013C300_t 0 AnimObj`. `anim_object_start` stores the camera object, `camera_list_clear` stores NULL, `camera_scene_dir_get` reads the pointer (the `nat_obj_at` of an address word is gone); its thunk makes the object for a token pointer of an imported state, as `view_fog_update` does for its region lists. The three files are the only users of the word.

**Measured** (`end_state_audit.py` patterns over the 75 files, `c8224488` / after): addr 0 / 0, dispatch 0 / 0, image 0 / 0, macrocall 198 / 197, bridge 536 / 534, lit 371 / 371, name 349 / 351 (the token-resolve loop in the thunk of `camera_scene_dir_get` and the name bytes of `car_draw_cb` name placeholder members; a name is not invented), registry call expansions (`cc -E`) 13 / 12.

**Left, with the reason.**
- `setcamview` (2 registry calls, `osStopThread` / `osStartThread` on the game thread): the thread is the 12-byte `unk_80034840` of the boot kernel (`boot_os.c`, L01), not an `OSThread`; the typed `nat_platform.h` calls take an `OSThread *` of the platform scheduler, which the game library does not link until L01 / L03 / L16 move the kernel. A typed call needs that object.
- `trk_surface_probe` (9 registry calls and its `nat_local_addr` / `nat_foreign_add` mapping) and `car_orient_on_path`, `cam_path_follow` (`nt_get_points`): the grid, the collision polygons, the polygon lists and the route points are loader-owned bytes behind `u32` link words (`g_grid_base`, `g_polylists`, `g_polys`, `route_pts`, `road_graph`); their other users are in `game/track`, `game/physics`, `game/audio`, `game/race`, `game/cars` (L07, L08, L09, L10, L11, L12), and `coll_quad_find`, `trk_polylist_decode`, `trk_poly_test`, `trk_road_tube`, `fPathInterp` (L07, L08) take them as gathered copies. Retyping the words in one lane breaks the files of the others; it is the track lanes' change.
- `init_camera_on_track` (`nat_local_addr` of two vectors): `pp_pos_pull_toward_target_if_blocked` (L08, `game/objects`) names the vectors by address for `world_raycast` (L08), which takes the same gathered collision data.
- `tex_anim_init` (1 registry call, `nat_obj_at` rows, `nat_map_n64` on resource entries) and its `find_texture`: the animation rows, sequences and items are loader objects made at the addresses of the track data; the resource entries `pp_MBOX_FindTexture_Err` returns are bank data outside the model (words read with `nat_peek_u32`); `tex_dl_image_get` is `game/render/tex_dl_image_get.c` (L07). The `find_texture` interface returns an address because its result is stored into the `u32` `resource` word of the item (a loader object), not because a typed alternative is missing.
- `hud_rumble_insert_prompt`, `hud_laptime_box_anim` (`rumble_box`, `Blit.image`): `rumble_box` is also used by `hud_finish_panel_anim` (L01) and `race_hud_release` (L14), and `Blit.image` by every blit reader (`UpdateBlit` and the frontend files, L05, L04); retyping a shared word in one lane breaks the other lanes' files.
- `display_list_traverse`, `dl_relocate` (`nat_map_host` of display-list address words): a display list names its sub-lists by N64 address; the display-list reader (L04) takes the same words.
- `level_object_pools_init` (`nat_map_n64`, `nat_obj_new` at heap addresses), `camera_native.h` (`anim_scene_key`, `coll_poly`), `car_native.h` (thunk-side helpers), `view_fog_update`, `car_light_tex_select` (token resolve in the thunk): records of heap blocks and loader arrays are made at their N64 addresses (the element stride differs from the native `sizeof`); a typed array needs the loaders (`NlModel`) rewritten.
- Placeholder names (`unk_`, `arr_`, hex suffixes) in the lane's files: no name for them exists in `rec_fields_rr.tsv`; none was invented.
## Rest round 3, lane L07 (branch `native/rest3-L07`, from `native/rest3-plan` c8224488; render, track, 90 files; code only, build only)

Audit counts over the 90 files of the lane (`tools/native/end_state_audit.py` patterns, base c8224488 against this branch): addr 0 / 0, dispatch 0 / 0, image 1 / 0 (a comment in `rdl_hostcull.c` that
said RDRAM), macrocall 169 / 75, bridge 616 / 596, name 158 / 156, lit 281 / 280 (goto 0). `rom_calls.h` defines 687 registry macros instead of 708.

- Direct calls instead of registry calls: `rdl_text_printf.c` formats through `pp_vsprintf` (declared with `NatVa` in the new `native/nat_vsprintf.h`, which `runtime/shims/gen/vsprintf.c` now includes instead of its private copy): the buffer
  and the argument words are locals, `rom_vsprintf`, `nat_frame_local`, `nat_local_bytes` and `nat_local_release` are gone from the file. `snd_cmd_music_fade_handle.c` takes its node with `voice_req_free_back()` (no `nat_map_host` of the tail word, no
  `nat_obj_at` in the thunk, no `rom_calls.h`).
- Typed interface: `gfx_emit_ptr(&cursor, w0, object)` in `native/nat_gbi.h` writes the address word of the object a display-list command names (NULL: 0). The 31 `gfx_emit(..., nat_map_n64(object))` sites of `render_display_list.c`
  (with its address-interface callee `image_addr`, deleted: 19 callers), `render_view.c`, `scene_walk.c` and `scene_node_model_draw.c` call it; the mapping to the N64 address word is made in the one inline function.
- 21 macros of `rom_calls.h` with no expansion left are deleted (`LookInDir`, `asin_acos_kernel`, `dl_vtx_records_mark`, `in_any_enable_get`, `in_stick_dpad_get`, `mat3_rotate_z`, `path_dist_to_section`, `path_nearest_point`,
  `path_point_next`, `path_point_prev`, `path_pos_advance`, `prompt_box_open`, `scene_node_free`, `scene_node_hide`, `scene_node_link`, `scene_node_show`, `screen_fade_set`, `trk_grid_descend`, `vec3_mul_mat3`, `view_setup`,
  `gate_route_cross_find`). Found with a trial that deleted the 41 candidates and syntax-checked the 218 non-test sources that name them (`-Werror=implicit-function-declaration`): the other 20 still have an expander in a file of another lane
  (below). The `#undef` lines of those 21 names in files outside the lane are left (dead, harmless; the owner lane or L16 drops them), the two in the lane's files (`scene_node_model_draw.c`, `text_cmd_queue_replay.c`) are removed.
- Build (`-j2`, `/tmp/native-rest3-L07`, deleted afterwards): `tools/playable/run --build-only` from a clean directory (production library, runner).

Left, with the reason:
- Macros that still have an expander in another lane's file (so the macro-name hits in the lane's definition and prototype lines stay): `coll_quad_find`, `fPathInterp`, `mat3_copy` (`world_raycast.c`, `trk_surface_probe.c`, `pa_wheel_pre_pass.c`,
  `pa_wheel_force.c`), `model_part_set` (six `car_spark_update*` files), `poly_record_free`, `poly_record_set`, `prim_alloc` (`skid_*`, `race_countdown_numbers_draw.c`, `view_frame_quads_*`), `RemoveBlit` (`boot_spine.c`, `boot_online.c`,
  `results_menu_close.c`, `view_frame_quads_free.c`), `scene_node_pose_set`, `visual_part_show_set` (`anim_state_update.c`), `gate_road_cross_find` (`fe10_tracksetup.c`), `path_nearest_point_set` (`car_place_on_path.c`), `road_box_scene_find`
  (`venue_object_spawn_node.c`), `road_tables_init` (`race_load.c`), `view_screen_point_unproject` (`hud_coin_icons_draw.c`), `tex_dl_image_get` (`tex_anim_init.c`), `pak_note_flush_locked` (`pak_ghost_save.c`), `frame_task_submit`
  (`rdl_live.c`), `frame_event_dispatch` (`boot_spine.c`). Each caller is a registry macro site of its own lane's file; the macro goes when the last of them does.
- `frame_event_dispatch.c`, `frame_task_submit.c` (`rom_osRecvMesg` / `rom_osSendMesg` on 0x8002ECF8 / 0x8002ECC0 / 0x8002E960, `osStartThread` / `osStopThread` of the graphics thread, `osViBlack`, `osViGetCurrentFramebuffer`,
  `osViGetNextFramebuffer`, `apply_display_mode`): the queues, the thread and the video state are kernel objects created by `boot_spine.c` / `boot_gfx.c` / `boot_sched.c` (L01) through the registry and shared with the audio, input and save files;
  the nat_platform replacements exist (`osRecvMesg` etc. in `nat_platform.c`) but are not linked, and the scheduler objects cannot change owner without the creators.
- `tex_dl_scroll`, `tex_dl_set_image` in `tex_anim_update.c`: the display lists are image bytes behind the loader-owned address words of the animation tables (`tex_anim_table.row`, `tex_flipbook_table.sequence` stay u32 words: `tex_anim_init.c`
  of camera builds the rows from them by address, and the pointee lists are track data outside the model).
- Link words `g_segs`, `g_grid_base`, `g_vidx`, `g_polylists`, `route_pts`, `road_graph.branches`, `chase_cam_target`, `scene_boxes`, `video_options.multiblit`, `voice_req_free_list.head/tail`, the transform owners behind `models.obj`
  (`scene_native.h`): every one is read or written by files of other lanes (physics, camera, hud, audio, objects, race) that treat it as an address word or build it with `nat_obj_at`; retyping a spec member changes all of them at once, and
  the state import has to make the pointees (the free-list head of `voice_req_free_list` needs the `voice_req_active_prepare` step in every audio thunk). `NewMultiBlit` (the producer of `video_options.multiblit`) has callers in boot, frontend and objects.
- `model_part_set` on `NlModel`: the 88-byte record has the layout of `NlModel` (header 24 bytes, four 16-byte levels: `tex` / `flags` are the part value and flag); the thunk loads the image records into a foreign copy at the list's address, so the
  function reads the copy through `nat_map_host(nat_map_n64(ptr))`; replacing both by the pointer needs the harness state import to point `model_tabs[].ptr` at loader memory, which cannot be checked before the Test phase.
- Display-list address words (`level_list` of `scene_node_model_draw.c`, `dl_patch[-1].w1`, `gfx_frame.mtx_cursor`, `gfx_state.last_texture`, `unk_80156B88.unk_20` / `unk_44`) and the OSTask words of `frame_task_submit.c`: hardware words of the RSP interface.
- `trk_scenery_cull_mirror` in `rdl_hostcull.c`: the copy over a memory dump that `rdl_dump`, `rdl_replay` and the other dump tools link through `game/render/Makefile`; the native `trk_scenery_cull` cannot be linked there.
- The thunk, `pp_info_` and `PPArg` / `PPRet` lines (about 480 of the 596 bridge hits): the registry entry of each function, used by the callers that still call by address and by the diffcheck harness (`dc_find` through `pp_info_*`); removed with the registry (L16).
- The `scene_native.h` / `thunk_words.h` / `rdl_text.h` glue (`nat_map_host(nat_map_n64(obj) + off)`, `nat_cell`, `nat_peek_u32`, `nat_ptr`): the transform owners and the thunk side of the same registry entries.
## Rest round 3, lane L08 (branch `native/rest3-L08-objects-track`, objects and track, code only, build checked)

Audit categories over the 67 files of the lane (`end_state_audit.py` patterns, base `c8224488` against this branch): addr 1 / 0, dispatch 4 / 2, image 11 / 11, macrocall 193 / 185, bridge 471 / 452, goto 8 / 0, name 150 / 149, lit 296 / 294. Registry macro expansions in the lane's files (preprocessed, `pp_call_*` outside the lane's own definitions): 31 before, 16 after.

- Direct calls instead of registry calls: `battle_scorch_place` (explosion_flipbook_update, with `game_car[].pos`), `pp_strstr` (track_prop_sound_init; the three strings and the palette-name table are constants, the name is read as a host string), `res_slot_release` and typed members instead of `memset` on addresses (track_data_release), `pak_note_image_free` (pak_note_image_release; `PakImageObj.image` is a typed `PakNoteHandle` pointer in `heap_types.spec`), `pak_note_mark_dirty_at` (pak_note_block_checksum_update), `track_coin_collected_of_player` / `pp_track_coin_mark_collected` (target_pickup_collect; the first is new in track_coin_collected.c and the thunk uses it), `pp_shim_viGetTimeToDeadline` (hud_time_remaining_clock), `world_raycast_at` (new in world_raycast.c, the thunk uses it) and `pp_vec3_normalize` on a local (pos_pull_toward_target_if_blocked), `visual_part_show_set` (car_anim_slot_update), `MBOX_FindTexture_Err` and `prim_alloc` with a local `f32[4][3]`, texture id and colour word instead of frame slots (view_frame_quads_create), string constants instead of ROM string addresses (video_options_screen_setup).
- `models[].obj` is read as the typed `Xform *` (the `nat_map_host(nat_map_n64(...))` round trip is gone in car_anim_slot_update, car_exhaust_flames_update, explosion_flipbook_update).
- goto: `trk_load_pages` (track_mem.c) and `trk_poly_test` (track_collision.c) are structured. `game/objects/objseq.h` (a fixture loader no file includes) is deleted.
- Build: `MAKEFLAGS=-j2 GC_BUILD_DIR=/tmp/native-rest3-L08 tools/playable/run --build-only` builds the production library and links the runner; no test suite was run.

Left, with the reason:
- `UpdateActiveObjects` (`blit->anim_func`) and `car_effects_update` (slot `cb`): the callback words are written as ROM addresses by files of other lanes (ui_box_create, car_part_slots_init, car_trail_slot_init, battle_hud_attach); a function-pointer or id member changes the writers too.
- `list_remove` / `list_insert_before` (event_free) and `pool_node_remove` (debris_object_update): the callees take list headers and records whose link words are u32 members in the model (`nat_links.h` shadows in their thunks); `unk_80149808` / `unk_80149860` are untyped bytes and `LevelObject` has no `prev` member.
- world_raycast's callees (`coll_quad_find`, `trk_polylist_decode`, `trk_poly_segment_test`, `trk_road_tube`, `fPathInterp`) and the 168-byte frame: the road tables (grid, vertices, vertex index stream, segments, polygon lists) have no typed members; each callee's thunk gathers them from image words by `g_grid_base` / `g_vidx` / `g_polylists` / `g_segs` / `chase_cam_target`, which are read as addresses by physics, camera and input files. `trk_poly_segment_test` is in game/input (L04).
- `frame_event_dispatch` queues, `track_render.c` / `track_mem.c` / `track_collision.c` (emulated-RDRAM track code): the message queues are created by boot_spine (L01); `trk_node_lod_select` / `trk_scenery_cull_mirror` are called by rdl_driver.c (L04), rdl_hostcull.c (L07), gcb.c (L04) and tools.
- Thunk, `pp_info_` and `PPArg` / `PPRet` lines (the bulk of the 452 bridge hits): the registry entries are used by callers of other lanes and by the harness until L16.
- `name` hits are generated member and block names (`unk_`, `arr_`, heap record names); a real name needs the naming lane's rushtherock facts.
## Rest round 3, lane L11 (branch `native/rest3-L11`, from `native/rest3-plan` c8224488; 87 files of audio, cars, ai, battle, race; code only, build only)

Audit counts of the 87 files (`end_state_audit.py` patterns, before -> after): addr 33 -> 0, dispatch 3 -> 0, image 3 -> 3 (comments), macrocall 108 -> 99, bridge 571 -> 545, lit 471 -> 459, name 577 -> 590 (the new uses of `arr_80143A88`, `unk_801407F2`, `unk_80034840` count), cpu 0, goto 0. Registry call sites that are live (read by hand in the files that include `rom_calls.h`): 41 -> 21. Builds (`-j2`, `/tmp/native-rest3-L11`, deleted afterwards): `tools/playable/run --build-only` (the `game/runtime` library and the runner link) and `make -C game lib BUILD=...` after each commit; no test run.

Done.
- `battle_scorch_place`: the corners go to `trk_surface_probe_at` as locals (the frame cells the probe read were never staged since ef148976, so the call read stale cells), the hit point and the road matrix are locals, the unused replay functions and `record_at` / `record_n64` are gone; the probe moves the corner in place, as the original passes the frame cell that holds the corner. `battle_apply_damage` calls `m_800C55E4_kill_credit` directly.
- `race.c`: the hook trampolines and their loud stubs are direct calls: `pp_snd_play`, `pp_event_post` (the laps-to-go banner), `pp_time_to_digits` (the split time text is built in a local of the eight bytes and stored as the two words), `bv_deadline_add`, `pp_shim_viGetTimeToDeadline`, `race_distance_update`, `race_branch_remap`. `race_hooks` stays defined (the hand adapters of runtime/ set it; race.c no longer reads it).
- `audio_init`: `pp_sndSilence`, `pp_sndIsIdle`, `pp_sndPopGroup`, `pp_sndQuit`, `pp_snd_set_hooks`, `pp_sndPushGroup` (resource words through `mxr_ptr`, as `music_start` does) and `race_load_slots_reset` are direct calls. `car_sound_update` calls `car_impact_feedback(Car *)`; `car_place_on_path` calls `car_orient_on_path` and `path_nearest_point_set` on the car and the gathered route lists; `car_model_slot_init` calls `pp_heap_alloc(NULL, 512)`.
- `audio_sfd`: one `nat_bytes_in` of each block, decoded as bytes (`pp_ld_*` gone); `audio_task_submit` stores the task record through the `gc_aud_sctask` members; `car_models_quads_create` and `respawn_node_select` lose the frame-cell arguments and the staging; `road_data_load` decodes the blob header, the vertex count and the route word counts into the members; `update_game_data` names the thread record by its object.

Left, with the reason.
- Kernel objects at fixed addresses (21 registry call sites): `osCreateMesgQueue`, `osCreateThread`, `osStartThread` (audio_init), `osCreateMesgQueue` / `osScAddClient` / `osRecvMesg` (audio_thread_main), `osSendMesg` (audio_task_submit), the input mutex 0x801497A8 (controller_input_state_clear), `osStopThread` / `osStartThread` (update_game_data). The queues and thread records are shared with files of other lanes (0x80152750: `fe10_ptpak.c` L01, `sync_acquire_menu.c` L05; 0x801497A8: `input_init.c`, `pad_process.c`, `controller_poll.c` L04; 0x8002E960: `frame_task_submit.c` L07; the scheduler: boot L01) and the kernel they run on is the emulated one (`core/os_shim.c`, not `nat_platform.c`); the thread entries are ROM addresses. They become `OSMesgQueue` / `OSThread` objects in the kernel lane.
- `res_request` (audio_init, music_start, car_slots_shuffle_load): no C definition (L03 writes it).
- `rom_memcpy` of blobs: `gate_table_load` (cp_hdr and ten 80-byte sections from `track_blob`), `movcoll_restore_tag` (polygon and vertex tables), `audio_task_submit` (the OSTask): the sources are loader-owned big-endian bytes at addresses; a typed copy needs the track blob decoded by `nl_res_route` / `nl_res_road` at load and `track_blob`, `g_polys`, `g_verts` as typed pointers, which is a change of `fe10_tracksetup.c` and the track readers of other lanes.
- Route points (`ai_route.h`, `respawn_node_select`, `gate_node_cross_find`, `gate_cross_indices_update`, `car_place_on_path_model`, `road_data_load`): `routes[k].points`, `RoadBranch.pts`, `route_pts` are tokens into the blob read through `nt_get_*` / `nat_obj_at`; 14 files of camera, race, track, hud and physics read them the same way.
- The MusyX data registry (`pp_sndBSearch`, `snd_compare`, `pp_dataGetFX` and the `dataGet*` callers): the table words are addresses of resource records, and the elements are resolved one by one with `nat_ptr` (a window per element); host pointer arithmetic over them is not equivalent for records outside the model, so they need the loader to own those tables first.
- String tables (`arr_80110D3C`, `arr_8011B3A0`, `arr_8011B404`, `arr_8011B42C`, `arr_80110030`) and `rank_ids[].id`: u32 address words of ROM strings and of a profile handle; the generated blocks have no pointer members and the import has no relocation for them.
- Thunks, `pp_info_*` rows and their `nat_ptr` / `nat_map_host` argument glue (about 480 of the remaining bridge hits): the harness and the registry callers of other lanes use them; L16 removes them.
- `macrocall` 99: 78 are names of native functions that have a macro in `rom_calls.h` (prototypes, definitions, comments, direct calls), the rest are the live sites above.
- Names (`unk_*`, `arr_*`): a rename is a change of the shared name tables and `types.h` of all lanes.
- Open fault `race.txt` (`road_node`, index out of range): not reproduced, the code phase does not run it. Candidates found by reading: `race_road_length` is called with the slot-0 crossing indices of every section, which are -1 when a finder found no crossing (a road not matched with its checkpoints), and `road_node` bounds by the 816 points of `RoutePtsBlock`. Left for the Test phase to print `map_net` and the node pair.
## Rest round 4, lane L01 (kernel; branch `native/rest4-L01`, from `native/rest4-plan` bb3d1bba; boot_os, boot_sched, boot_vi, the platform files and the libultra files; code only, build only)

Audit counts of the 20 lane files (`end_state_audit.py` patterns, before -> after; the files this lane added or took over are listed separately): addr 117 -> 13, dispatch 3 -> 0, image 4 -> 0, goto 4 -> 0, bridge 143 -> 54, lit 262 -> 103, name 37 -> 33, macrocall 57 -> 46. New files: `nat_hw.c` / `nat_hw.h` (macrocall 42: the libultra names of its functions are also names of `rom_calls.h` macros), `nat_cont.c` (macrocall 10, moved out of `nat_platform.c`), `boot_vi.h`. Glue files of the lane: `update_viewport.c` bridge 6, `osScAddClient.c` bridge 8.

Done.
- Kernel: `nat_platform.c` takes the scheduling rules of the boot kernel (a started, re-prioritised or message-woken thread of higher priority gets the processor at once; priorities and FIFO among equals), per-thread hooks (`NatKernelHooks`: the emulated runtime's shadow stack is saved and restored at a switch), `nat_kernel_run` / `nat_kernel_halt`, and the hardware time of the boot kernel: COUNT as a 64-bit value from `nat_clock_set_origin`, the AI buffer FIFO (`osAiSetNextBuffer`), COMPARE, the SP / DP / SI completions and the VI retrace in `nat_hw_step` / `nat_hw_idle`, in the order of the old `hw_step`. A message queue is an `OSMesgQueue` with its slot buffer, a thread an `OSThread` that starts from a function pointer; no queue or thread has an N64 address.
- Devices: `nat_hw.c` is the VI manager (`osCreateViManager`, the `viMgrMain` thread, the two VI contexts, `osViSetMode` / `osViBlack` / `osViSwapBuffer` / `osViSetSpecialFeatures` / `osViGetCurrent|NextFramebuffer`), the RSP task interface (`osSpTaskLoad` / `StartGo` / `Yielded` / `Yield`, `osDpSetNextBuffer`), the PI manager and its DMA (`osCreatePiManager`, `osPiStartDma` on an `OSIoMesg`, `osPiReadIo`), `osInitialize`, `__osSetCompare`, `__osDisableInt` / `__osRestoreInt`, `osSetIntMask`. The state the ROM kept in its data for these (contexts, manager records, queues and slot buffers, event messages, `__osCurrentTime` and its base, the SP task copy, the exception vectors) is private to the file: the audit found no other reader. `osGetTime` is COUNT as 64 bits (the old `curtime + (count - base)` was the same value). The host's view is `NatHwDevices` (present, sp_task, cartridge, timer list, statistics) and `NatHwHost` (retrace, audio); `boot_run` hands the `BootConfig` hooks to them.
- `boot_os.c` is power-on, the shadow stacks, the PIF (`__osSiRawStartDma` on a block pointer) and the host hooks; its registry entry list is empty. `boot_sched.c` makes the scheduler's two queues and its thread as platform objects (`OSSched.interrupt_queue`, `command_queue`, `thread` are pointers to them, `client_list` a pointer to `OSScClient`: spec change, regenerated), the messages are task pointers and the scheduler's own pointer, every libultra call is a direct call, `osScAddClient` is typed. `OSViMode` (and `OSViFieldRegs`) are model records with the tables `vi_mode_table` (20 entries) and `vi_default_modes` (3); `boot_vi.c` and `update_viewport.c` share one builder and `nat_vi`; `viUpdateTime`, `viGetTimeToDeadline`, `viDeadlinePassed` are typed in `boot_vi.c`. The sound command queue is `nat_snd_cmd_queue()` (the font, sound command lock, heap, input and pak locks were host queues already), `nat_snd_cmd_send` posts to it; `nat_mem_free` is `nat_heap_free_locked(void *)`. `osAiSetFrequency` is the one typed definition over `nat_vi_clock` and the AI registers of the platform.
- Build: `MAKEFLAGS=-j2 GC_BUILD_DIR=/tmp/native-rest4-L01 tools/playable/run --build-only` builds the production library and links the runner (it links `nat_platform.c` and `nat_hw.c` instead of `os_shim.c`); `make -C game lib BUILD=/tmp/native-rest4-L01/lib` builds `libgamecore.a`; 1251 files that include `native/types.h` were syntax-checked, two errors found and fixed in this lane's files (`osScAddClient.c`; `options_hud_list_draw.c` fails the same way at bb3d1bba: `rom_calls.h` and `nat_platform.h` both declare `osCreateThread`). No test suite was run.

Left, with the reason.
- The kernel has no registry entries any more: the callers that still reach it by ROM address (`osCreateThread`, `osStartThread`, `osRecvMesg`, `osSendMesg`, `osCreateMesgQueue`, `osSetEventMesg`, `osPiStartDma`, ... in boot_spine, boot_libultra, boot_pfs_rom, audio, frontend, track and race files of other lanes) call nothing until their lane converts them to the typed functions of `nat_platform.h` / `nat_hw.h`. A queue or a thread of the old kernel lived at an N64 address in the mirror; a typed one is an object, so a caller cannot reach both.
- `libultra` typed C (`os_thread.c`, `os_exception.c`, `os_cpu.c`, `os_dev.c`, `os_vi.c`, `os_hw.c`): not connected. It is the real libultra over a processor model (`KCpu` registers, `__osException` entry, `__osDispatchThread` loading a `KContext`, the register file of `NatHwReg`); the platform scheduler switches host threads at calls and has no register file. Its VI swap programs registers from mode records whose boot data is not committed and presents `framep + field origin`, the present hook gets `framep` and the mode.
- Registry edge in boot_sched.c (`bs_thunk_*`, `task_at`, `n64_of`, `nat_ptr`, `nat_obj_at`, the frame words of `bs_thunk_schedule`): `boot_adapters.c` (L02) registers the thunks; the `pp_info_` rows of `update_viewport`, `osScAddClient` and `osAiSetFrequency` are listed in `runtime/registry_prod.c` and `manifest.tsv`.
- Words shared with other lanes: `OSScTask.reply_queue` / `reply_msg` (written by the frame and audio task producers: the reply queue is read through `nat_ptr`), `cur_aud` (read by the audio thread as an N64 address), `pending_fb` / `OSScTask.framebuffer` and the arguments of `osViSwapBuffer` (display addresses until the render lane makes the frame buffers objects), `gViewportStruct.unk_0` and `gViewportOffsetXExtra[3]` (read by `viewport_setup.c`, read through `nat_map_host`).
- `boot_os.c`: the timer list made by `osCreateViManager` is libultra's timer code's (boot_libultra.c, L04) in mirror words (`timers_init`, 8 `pp_ld` / `pp_st`); the cartridge goes through `boot_res_pi_read(u32 rom, u32 dst, ...)` (the contract of L05, typed there) with `nat_map_n64` of the destination; `cart_read_word` reads through a shadow-stack word; `boot_os_stack_high_water` reads the shadow stacks; the host hooks of `BootConfig` (tools/playable/run.c, tools/sbs, tools/standalone) keep their N64 address arguments (`nat_map_n64`), and `boot_os_set_host_pri(u32 t, ...)` takes the address word the sbs tool holds.
- `nat_pak_lock_take(u32 message_addr)`: the operand is unused; the callers are in other lanes. `nat_heap_free_locked` calls `nat_heap_free(u32, ...)` through `nat_map_n64` until L07 types it.
- Tests that need the new wiring in the Test phase: `platform_test` (links `nat_cont.c`; the preemption rule changed: the check that a wake does not preempt now expects the woken thread to run), programs that link `os_shim.c` and `boot_os.c` (tools/standalone/equiv.sh builds the old loader against the new scheduler; the gate scripts and `tools/loaders/build_runner.sh` were changed to link the platform files).
- `macrocall` 46 (and the new files' 54): names of typed functions that have a macro in `rom_calls.h`; they go when the macros do. `unk_80000300` is the TV type word of the boot info, a generated name.

## Rest round 4, lane L03 (branch `native/rest4-L03`, from `bb3d1bba`; queues and threads that converted units name by literal address, boot_gfx, boot_online; code only, build only)

Files: the 17 of `rest4_plan.json` lane L03, the new `game/native/nat_queues.h` / `nat_queues.c`, and the callers of the changed interfaces (`memory/dma_list_start.c`, `audio/musyx/hw_dma_list_start.c`, `musyx_hooks.h`, `input/fe_screen_dispatch.c`, `native/nat_locks.h`, `runtime/Makefile`).

**Typed handles (`nat_queues.h`).** Every queue is an `OSMesgQueue` with its own slot buffer (`nat_queue(NAT_Q_...)`, made with `nat_queue_create`), every thread an `OSThread` (`nat_thread(NAT_T_...)`) started from a function pointer with `osCreateThread` / `osStartThread` of `nat_platform.h` (the stack argument is NULL: the host thread has its own). Queues: audio reply, audio client, AI event, DMA, sound command, SI event, rumble, frame request, frame reply, loader lock, loader request. Messages are pointers: `NatSchedMsg` (the scheduler's retrace / pre-NMI record, kind in the first s16), `SndCmdSlot` (id -1), `NatFrameMsg`, NULL. `OSScClient` and `nat_sched_add_client` / `nat_sched_clients` are the scheduler client list; `nat_pfs(channel)` is the `OSPfs` of a port (platform object); `nat_snd_cmd_posted_hook` is the post hook of the host that steps the sound thread (`gc_sound_cmd_attach`). The header saves and restores the `rom_calls.h` macros that clash with the typed prototypes (`osCreateThread`, `osStartThread`, `osContInit` ...); a file that includes both undefines the macros it replaces by the typed call.

**Converted.** `audio_init` (audio queue, DMA and audio threads), `audio_thread_main`, `sound_cmd_thread` (queue, scheduler client, `musyx_sound_cmd_handle(OSMesg)`), `audio_task_submit` (typed `AudioTask`: hands the task to `nat_audio_task_submit` and posts the reply to the audio queue; the scheduler task record and its two sends are gone), `hw_ai_init` / `hw_ai_thread` (AI queue, `osSetEventMesg` with the event byte object, thread), `dma_thread_main` / `dma_list_next` (typed DMA queue; the PI read is the loaders' cartridge read, the completion message the request record; `dma_list_start` takes the completion `OSMesgQueue *` and stores it in `dma_list_done`, `hw_dma_list_start` passes `&hw_dma_queue`, which `hw_dma_wait` waits on: the old call passed an address that was not that queue), `pad_init` (SI queue, `osContInit` on a static `OSContStatus[4]`, the two model bytes per port copied back), `rumble_thread_main` (rumble queue, scheduler client, typed `osMotorInit` / `__osMotorAccess` on `nat_pfs`), `pak_system_init` (the thread from `rumble_thread_main`), `frame_submit_and_poll_inputs` (frame request / reply queues, `NatFrameMsg` local), `playgame_state_change` (the two loader queue sites of its `res_request` copy), `audio_thread.c` (the driver functions on the typed queues: retrace post, thread step, AI step, DMA step, sound command step / drain / attach; the register-level wrappers of osSendMesg / osJamMesg are the two hooks), `nat_locks.h` (`nat_snd_cmd_send` posts the command pointer to `NAT_Q_SND_CMD`, `NAT_SND_QUEUE` gone). `boot_gfx` (`bg_gfx_init`): every word is a member of the model (`snd_manager`, `snd_manager_80146200`, `unk_80149410`, `arr_80142DD8[].used`, `unk_80110274`, `snd_sources`, `snd_priority_tree`, `snd_cmds`, `snd_handle`, `events`, the five list headers as the pieces the model holds), the pools are `pp_heap_alloc(NULL, size)` blocks addressed as the `SndNode` / `heap_800992AC_384` records, the sound command thread is a platform thread, `list_head_init` and the frame local are gone. `boot_online`: the dispatcher is no longer hooked by the ROM address 0x800FD238 (`pp_lookup_generated` + `pp_hand_add`): `fe_screen_dispatch` calls the two hooks `fe_online_frame_pre` / `fe_online_frame_post` that `boot_online_install` sets (NULL: the original dispatcher), the follow speeds are a typed `f32[2]` (`follow(f32 *spd, ...)`), `snd_side` and the input clear are direct calls.

**Measured** (`end_state_audit.py` patterns over the 17 files, `bb3d1bba` / after): addr 85 / 50, dispatch 12 / 0, image 1 / 0, macrocall 80 / 47, bridge 127 / 95, lit 251 / 89, name 126 / 149 (`boot_gfx` names the five list-header pieces the model holds, `unk_80149808` ... `list2`: placeholder names that are the model's own), goto 0 / 0. Per file after: `audio_thread.c` addr 14, `boot_online.c` addr 36 / macrocall 13, every other file addr 0 dispatch 0 image 0.

**Build** (`-j2`, `/tmp/native-rest4-L03`): `make -C game/runtime lib` builds the production library with the new sources: no error. `-fsyntax-only` of every edited file: no new diagnostic. The runner does not link from the committed tree alone: `nat_platform.c` (`osCreateThread`, `osStartThread`, `nat_post_event`) is not in the runner or the library, which still link `core/os_shim.c`; the link is the kernel lane's (L01) / L16's switch. Checked with a temporary link (not committed): `nat_platform.c` compiled with the nine names that `boot_pfs.c` also defines renamed, `os_shim.c` with its nine queue / event / time names renamed, the rest of the runner as `tools/playable/run` builds it: links, no undefined symbol. Nothing run.

**Contracts for the other lanes.** The kernel lane's scheduler must walk `nat_sched_clients()` and send `NatSchedMsg` records (kind 1 retrace, 4 pre-NMI) to each `msgQueue`; `boot_sched.c`'s `__sc*` code does not see the clients registered here. `boot_spine.c` (L02) creates the frame and loader queues by address: `NAT_Q_FRAME_REQUEST` (0x8002ECF8), `NAT_Q_FRAME_REPLY` (0x8002ECC0), `NAT_Q_LOADER_LOCK` (0x80035440), `NAT_Q_LOADER_REQUEST` (0x80156BB0) are the handles; `frame_event_dispatch`, `frame_task_submit`, `race_load_slots_reset`, `boot_spine` still use the emulated queues at those addresses and must switch to the handles with this branch. `sync_acquire_menu` takes `unk_80152750` (the old audio reply queue address) as a lock: it needs its own lock or `NAT_Q_AUDIO_REPLY`. `unk_80153F1C` (the old completion queue word) is no longer written. `snd_cmd` senders other than `nat_snd_cmd_send` (none found) would still post to the old address.

**Left, with the exact reason**
- `audio_thread.c`, 14 addr: `gc_audio_sp_task_start(u32)`, `complete_task(u32)` and `gc_audio_sched_audio_tasks` read the OSTask / OSScTask records and drain the scheduler's task and interrupt queues (`GC_AUD_SCHED + 0x78 / + 0x40 / + 0x274`) by address; their callers are `Rush2049-Mac/Sources/GameCoreBridge/gcb.c` (L11) and `tools/audio`, and the queues belong to the scheduler L01 writes. The typed form is `gc_audio_sp_task_start(const AudioTask *)` once the scheduler holds typed task records.
- `boot_online.c`, 36 addr, 13 macrocall: the host page at 0x807E0000 holds the records the callees take by address (`scene_node_create(s, r + 0xC, ...)`, `mat3_turn_z` / `mat3_tilt_x` / `mat3_scale` on `r + 0xC`, `results_cell_box_draw` on the colour bytes, `title_pos_calc` writing `H_XY`, `text_draw` / `text_width` on string addresses, the colour word copied into the scene node table); those interfaces are owned by L07 (hub: `scene_node_create`, `pp_scene_node_tex_set`) and the frontend / math lanes. The draw callback is a pseudo address (`H_CB`) that the UI element reader calls through the registry (`pp_hand_add`).
- `boot_gfx.c`: `list_insert_before` (the sound lists hold their head and tail as `u32` words of the model, so `pp_list_insert_before` on `NatList` does not apply), `pp_heap_block_use_count_adjust(u32)` and the pool words `snd_sources.table`, `snd_priority_tree.nodes`, `events.pool` (`u32` members written and read by `voice_manager_shutdown` and the sound lanes), `unk_80143F58.cmp` (the comparison's code address, a callback id).
- `dma_list_next.c`: `boot_res_pi_read(u32 rom, u32 dst, u32 len)` takes the destination as an N64 address (contract of L05) and `PiRequest.dst` is a `u32` word filled by the MusyX cache code.
- `audio_init.c`: `res_request` has no C definition (registry macro), `pp_snd_set_hooks(mxr_ptr(SOUND_HOOKS))` reads the hook table of the image.
- `playgame_state_change.c`: the private copies of the overlay loader and resource slot code (macrocall 8, `heap_alloc` / `heap_handle_alloc` registry macros, `nat_map_n64` of text page words) are not queue code; their callees (`heap_alloc_at`, `pp_heap_block_size`, hub L07) have no typed interface yet.
- `hw_ai_thread.c`: `osAiSetNextBuffer` takes the ring buffer's N64 address (heap block of `mx_alloc`); the platform has no AI buffer call.
- `pak_system_init.c`: `pak_insert_poll()` is a registry macro (its C is in the pak lane, L04); `frame_submit_and_poll_inputs.c`: `viUpdateTime()` is the registry glue function of L01. Of the 47 remaining `macrocall` hits, 13 are the typed platform calls whose names equal a registry macro (`osCreateThread`, `osStartThread`, `osMotorInit`, `__osMotorAccess`): the audit pattern counts a name, not an expansion.
- Placeholder names (`unk_*`, `arr_*`, hex suffixes) stay: a rename is the naming pass over all lanes.

## Rest round 4, lane L04 pak (branch `native/rest4-L04`, from `bb3d1bba`; code only, build only)

Files: the 25 files of lane L04 in `tools/native/rest4_plan.json`. What changed: `boot_libultra.c` is typed C (OSContStatus / OSContPad / OSTimer, a 64-byte PIF block, native globals `lastcmd`, `maxcont`, `timercnt`, SI access through the kernel port) with registry entries only for the functions the emulated runtime calls by address; the kernel port (`kport_*`, `boot_pfs.h` / `boot_pfs_rom.c`) is now the only place that names an emulated queue, the SI DMA or the clock by address; `PakState` has its OSPfs members and the file names (`heap_types.spec`, regenerated), so `pak_poll`, `pak_note_delete`, `pak_note_flush`, `pak_note_load` call the typed osPfs functions through `save/pak_pfs.h`; ghost header bytes are `ghost_header_encode / decode` (`nat_ghost.h`); `pak_note_block_checksum_update` works on the ProfileBlock bytes.
Audit counts over the lane files (`end_state_audit.py` patterns): addr 132 to 74 (boot_libultra 76 to 16; the rest is the adapters of `boot_pfs_rom.c`), dispatch 5 to 0, macrocall 143 to 64 (definitions and #undef names of the library functions), registry call sites after preprocessing 104 to 15 (all in the kernel port). Build (-j2, `/tmp/native-rest4-L04`): runtime library and game library build; the runner link fails on `nl_sample_bank` (`nl_samplebank_global.c` is in no build list at `bb3d1bba`, unrelated to this lane).
Left: the heap hub (`heap_free`, `pp_heap_handle_alloc`, `pp_heap_block_size`, note image payload bytes read through `NatWin`) waits for the L07 typed interface; `pfs_queue_word` / `kport_*` and the registry entries of `boot_pfs_rom.c` wait for the typed kernel (L01); the unconverted callers of osPfs* in `fe10_ptpak.c` (L13) and `rumble_init_all.c` keep the integer entries.

## Rest round 4, lane L05 (branch `native/rest4-L05`, from `native/rest4-plan` bb3d1bba; resources; code only, build only)

Done. Registration glue (`pp_thunk_*` / `pp_info_*`) removed from `res_load`, `res_slot_fixup`, `res_chunks_init`, `res_models_mirror_apply`, `res_slot_activate`, `res_ensure_active`, `resource_alloc_init` and `game_load_overlay`, with their rows in `registry_prod.c`, `tests/oracle/registry.c` and `tests/oracle_loop/registry.c` (all callers already called the `pp_` functions directly). `game_load_overlay` calls `bsp_inflate` and `pp_shim_bzero` instead of the registry macros; `race_load_venue` calls `road_tables_init` with the road header it holds (`unk_801526D8.unk_4`) instead of the registry call whose thunk read the word from the state (macro dropped from `rom_calls.h`). `boot_res_load_by_rom` and `boot_res_pi_read` (contracts owned) take a host buffer; the N64-address forms stay as `boot_res_load_by_rom_n64` / `boot_res_pi_read_n64` (the callers in `boot_os.c`, `boot_spine.c` and the two boot test files use them) until the callers hold buffers. The loader headers no longer name RDRAM in comments.

Measured (audit patterns on the 15 files of the lane): addr 13 -> 14, image 9 -> 4, macrocall 5 -> 1, bridge 100 -> 47 (audit hits addr + cpu + dispatch + image: 22 -> 18).

Left, with the reason.
- `boot_res.c` addr 14 / image 4: the power-on image (`load_sections`, `boot_res_power_on`, `boot_res_load_code`) is the memory the native state is imported from (`nat_boot_import`); the integer entries `_n64` write through `gc_write`. Both go when `nat_boot_import` takes the boot sections from the resources folder and the OS emulation of L01 / L02 / L03 holds destination buffers.
- `nat_res_fill.c` (`nat_mem_write`, `nat_map_n64`): the block's words are what `lang_text_parse`, the road, placement and route readers of other lanes still read; the typed `NlRes` of those formats is not yet what they read.
- `res_slot_fixup` / `res_chunks_init`: the relocation of the block's words (chunk table, PTHD records, display lists, `dl_vtx_records_mark_at`) is read by `venue_native.h` (`AnimScene` over the PTHD words), `venue_placements_spawn` and the lookups of other lanes; dropping it changes what those read. The dl thunks of `render/dl_relocate.c` and `objects/dl_image_addrs_rebase.c` are called directly (their window helpers are not mine).
- `race_load.c` `track_point_list_advance()`: L19 owns the callee; its typed form takes the twelve s16 point lists, which are program-data tables named by `arr_801173D8` addresses with no typed member.
- `race_load.c` `nat_obj_at` / `nat_map_host` (WHDR records of the venue block, comparators called by address from `libc/bsearch.c`): the venue chunk file's words are the block's.
- Names (`unk_*`, `arr_*`): a rename changes the shared spec, `types.h` and every lane's files.
## Rest round 4, lane L07 (branch `native/rest4-L07`, from `native/rest4-plan` bb3d1bba; heap and scene-node hub callees; code only, build only)

Files: the 19 files of lane L07 of `tools/native/rest4_plan.json`, plus `memory/heap_find.c`, `memory/heap_block_find.c` and `memory/heap_poison.c` (callees of the heap functions). Code phase (owner decision): no diffcheck, mutation, G-ram, run_all.sh or playthrough; the check is that the game library, the native library and the runner link build and that the harness files pass `-fsyntax-only`.

**Typed interfaces (same exported names; the registry thunk of each keeps the integer entry and maps the address words with `nat_map_host` / `nat_map_n64`).**
- A payload is `void *` (the host pointer of the payload's N64 address; a handle slot is accepted where a payload is, the lookup follows it). `heap_free(void *payload, s32 tag)`, `pp_heap_free_locked(void *)`, `heap_free_locked_tail(void *)`, `pp_heap_block_size(const void *)`, `pp_heap_block_use_count_adjust(void *, s32)`, `pp_heap_block_relocate(void *)`, `pp_heap_block_resize(void *, u32)`, `heap_alloc_at(void *at, u32)` returning the payload, `heap_block_alloc(Heap *, u32, void *owner, s32)` returning the payload, `pp_heap_find(const void *)`, `heap_block_find(Heap *, const void *, s32)`.
- `nat_heap.h`: `nat_heap_find(const void *)`, `nat_heap_block_find(Heap *, const void *, s32)`, `nat_heap_free(void *, s32)`, `nat_heap_block_size(const void *)`, `nat_heap_alloc_at(void *, u32)` returning the payload; new `nat_heap_block_payload(const Block *)` and `nat_heap_payload_move(void *dst, const void *src, u32)` (the payload move of compaction and relocation, as words of the state). `block_alloc` of `nat_heap.c` takes the owner as a pointer and returns the block; `nat_heap_default` reads `heap.default_heap`, not the word at 0x801527C8.
- Scene nodes: `scene_node_create(s32 id, Xform *object, s16 parent, s32 flags)`, `pp_sign_extend_call(s32 id, Xform *object, s32 index, u32 flags)`, `scene_node_create_for_views(s32 parent, Xform *model, s16 view, s32 mask, s32 flags)`, `pp_scene_node_tex_set(s16 node, NlTexture *tex, s32 word)`, `scene_node_fields_1a_1c_set(s32 index, s32 halfword, NodeLights *light)`. The node index stays the node's handle (a pool index, not an address).
- Registry macro sites gone: `heap_poison` (now `heap_poison_range(void *, u32)` of `heap_poison.c`), `rom_memset` (`heap_init`, `heap_handle_alloc`: the zeroed slot words), `rom_memmove` (`heap_compact`, `heap_block_relocate`: `nat_heap_payload_move`). `rom_calls.h` is no longer included by any of the lane's heap or scene files. `heap_find.c` and `heap_block_find.c` are the one implementation of `nat_heap.c` (their private copies of the walk are gone).
- Out-of-lane callers were not changed, except the four that the shared header breaks at compile time (`nat_host.c`, `nat_res.c`, `res_load.c`, `res_slot_fixup.c`: `nat_map_host(address)` at the `nat_heap_free` / `nat_heap_block_size` calls) and the call sites of `tools/native/heap_test.c`, `res_test.c`. The direct callers in other lanes declare the old integer prototypes locally (`grep -rnE "^(extern )?(void|s32|u32) +(heap_free|pp_heap_free_locked|pp_heap_block_size|pp_heap_block_use_count_adjust|heap_alloc_at|heap_free_locked_tail|pp_heap_block_relocate|pp_heap_block_resize|pp_scene_node_tex_set|pp_sign_extend_call|scene_node_create|scene_node_create_for_views|scene_node_fields_1a_1c_set)\(" game`); each of those lanes calls the typed prototype above (iface.contracts), and until the integrator has merged them an old integer call of a typed function is wrong. Registry callers are unaffected.

**Measured** (`end_state_audit.py` patterns over the 19 files, bb3d1bba -> now): macrocall 7 -> 0, addr 0 -> 0, dispatch 0 -> 0, image 0 -> 0, name 0 -> 0, bridge 121 -> 138 (outside the `PPRet pp_thunk_*` blocks 17 -> 19: the typed boundary moved into the thunks, which `nat_map_host` / `nat_map_n64` the address words of the integer entry; they go with the registry), lit 32 -> 33 (comments). Builds (`-j2`, `/tmp/native-rest4-L07`, deleted afterwards): `tools/playable/run --build-only` (production library and runner link), `make -C game lib` (113 objects), `-fsyntax-only` of `dc_main.c`, `state_native.c`, `state_identity.c`: no error.

Left, with the reason:
- The allocator answers N64 addresses (`nat_heap_alloc`, `nat_heap_alloc_top`, `pp_heap_alloc*` return `u32`; block headers are at N64 addresses, `block_n64`): the blocks of the state model are fixed by address and about twenty files of other lanes keep the returned address; not a hub callee of this lane (not in `contracts_owned`).
- The handle tables (`heap_handle_alloc`: `tbl_*` helpers, slot words by `nat_peek_u32` / `nat_poke_u32`; `Heap.tbl_slots` / `tbl_next` stay `void *`): later tables and every slot array are untyped heap blocks; a typed `HandleSlot *` / `HeapHandleTable *` would make the importer build one object at the first slot of an array of slots (`HandleSlot` is 4 bytes on the N64 and 8 native). Typing them needs array objects for heap blocks, a generator change beyond this lane.
- `nat_map_n64` of a payload pointer inside the heap lookups (`payload_n64`) and the `nat_poke_u32` of the owner slot in `heap_free`: the lookups compare an address with block ranges and the owner is a handle slot word.
- The thunk, `pp_info_*` row and `PPArg` / `PPRet` glue of the lane's files: the integer entries serve registry callers of other lanes and diffcheck until the integrator step.

## Rest round 4, lane L08 (branch `native/rest4-L08`, from `native/rest4-plan` bb3d1bba; battle overlay, code only, build only)

Assignment: the battle overlay (`game/battle`): the RDRAM mirror accessors of `bx_mem.h`, the ROM-address call gate `bx_ext`, and the 21 files of the lane. **Written to the end-state form, not tested** (no diffcheck, mutation, G-ram or other suite ran; the per-function check is the test pass).

**What changed.**
- `bx_mem.h`, `bx_mem.c`, `bx_ext.h`, `prod/bx_ext_pp.c` and the oracle harness `battle/test` (the R4300 interpreter against `bx_mem`) are deleted. The nine overlay sources (`battle_core`, `battle_weapons`, `battle_update`, `battle_main`, `battle_main2`, `battle_rules`, `battle_hud`, `battle_hud2`, `battle_hud3`) are native C: players are `CarData` of `game_car[]`, cars `Car` of `cars[]`, projectiles `WeaponRec` of a pool, effects `FxNode` / `Particle` / `TrailSeg` / `DecalNode` / `Casing`, the HUD `HudIcon` / `CoinIcon` / `StuntIcon` / `BattleHud` / `BattleLock`; every `u32` record address is a typed pointer, every scratch frame a local, the stack words the ROM carried between calls (`battle_status_icons`, `battle_weapon_icons`) two named statics. The functions have readable names (`battle_fx_create`, `battle_radial_damage`, `battle_bomb`, ...) and typed signatures; `battle_adapters.c` only holds the registry thunks of the callers outside the overlay (they turn the N64 words into typed pointers).
- Every `ext_*` call is a direct call of the native function (`battle_calls.h` lists them with their file): pools are `nat_pool_alloc` / `nat_pool_node_remove` on the overlay's own pool headers (`NatPool` layout), the text calls take typed strings and `RdlArg` lists, `world_raycast_at`, `trk_surface_probe_at`, `prim_alloc`, `poly_record_*`, `scene_node_*`, `mat3_*`, `view_screen_point_unproject`, `pp_blast_effect_spawn`, `pp_venue_object_spawn_node` (the mine's name is a local `AnimScene`), `voice_play_3d_checked`, `pp_sfx_play`, `pp_car_sfx_play_at`. The seven overlay entry points that other lanes' files called by their old names (`race_frame`, `race_load`, `race_prepare_step`, `race_hud_release`, `venue_placements_spawn`, `crash_detect`, `race_car_object_hit_test`) call the renamed functions; `hud_icons_task` calls `battle_icons()`; `battle_round_text_draw` uses the typed text sprintf (`"CONTROLLER %d %s"`, `"%s %s"`) and no staging frame.
- Model (`heap_types.spec`, regenerated; 1,250 files that include `native/types.h` syntax-check clean): the six pools with their node records (`weapon_pool` / `weapon_recs`, `fx_pool` / `fx_nodes`, `particle_pool` / `particles`, `trail_pool` / `trail_segs`, `decal_pool` / `decal_nodes`, `casing_pool` / `casings`), `shield_bubble`, `weapon_offset`, `battle_mount` count 8 (the weapon rows), `pick_tab` with `PickSlots` (heap record), `bomb_slots`, the pickup and mine members of `LevelObject`, `BombState` (heap record behind a bomb object's `ctrl` word), `fx_res` / `hud_res` / `team_frame` / `icon_frame`, `wall_decal_sprite`, `hit_event_next`, `hud_loop_sound`, `stunt_bonus_timer`, `HudIcon` / `StuntIcon` rings, `HealthColor` / `HealthBar`, the layout tables (`battle_score_pos`, `battle_health_pos`, `stunt_box_pos`, `stunt_text_pos`, `ammo_pos`, `status_icon_pos`, `view_mask`), the two HUD scripts (`battle_hud_blits`, `stunt_hud_blits`), `stunt_box_words`, and the marker transforms of `BattleHud` / `BattleLock`. Constants the ROM loads from image-B data (floats, the string names, the weapon sound ids, the flash table) are written into the code.

**Measured** (the patterns of `end_state_audit.py` on the raw lines of the 21 files, base bb3d1bba to now): addr 1 to 0, dispatch 2 to 0, image 11 to 0, cpu 0 to 0, goto 0; the literal N64 addresses in code 780 to 96 (the remaining ones are ROM comments, `0x8038....` thunk registrations and the entry address constants of the five own-file ports), placeholder names 306 to 30, bridge 57 to 51 (thunk glue). The audit's `macrocall` pattern matches names, so it reads 7 to 39: the new matches are direct calls of functions whose name equals a `rom_calls.h` macro (`rom_calls.h` is not included by any of the files, the preprocessed battle translation unit holds no `pp_call_` use).

**Left, and why.**
- `battle_scene_create` / `battle_node_texture_set` (`battle_calls.h`) hand `nat_map_n64` words to `scene_node_create` (`u32 object`) and `pp_scene_node_tex_set` (`s32 value`): those callees belong to the render lane and still take an address; the wrappers are the only two places. `battle_player_name` (profile note string) uses `nat_map_n64` / `nat_peek_u32` / `nat_map_host` because the profile record has no type; `battle_healthbar` stores `nat_map_n64(&health_bar[p])` in `Blit.image` (a `u32` word the blit draw reads); `battle_pickup_setup` allocates the slot array with `pp_heap_alloc` (an address) and makes its record with `nat_obj_new` (the heap allocation keeps the game's addresses).
- The thunks of the five own-file ports and of `battle_adapters.c` (`pp_thunk_*`, `pp_info_*`, `nat_ptr`) stay until the registry goes (L16).
- `voice_play_3d_checked` takes the constant word 0x801141B0 as its (unread) second argument in the ROM; the call passes 0.
- `battle_pickup_handler`, `battle_mine_trigger` and the bomb entity: `race_car_object_hit_test` holds a `Target *` of the same pool entry and reaches the `LevelObject` of the model with `nat_ptr(nat_map_n64(obj))`; the two record types of one pool (`Target`, `LevelObject`, `AnimObj`) are an open modelling item of the objects lane.
- A weapon kind above 8 in `battle_player_hud` / a particle type above 3 read a stack word the ROM never wrote: both stop with `pp_fault`; indexes past a table (`PickSlots` 16 slots, the 3 stunt rings the original overruns at 4 viewports) are faults.
- `battle_round_text_draw`: the width of the string is now always measured (the converted source measured it only for the buffer, leaving it uninitialised for the two language-table strings); to be checked in the test pass.
- `converted.tsv`, `callee_interfaces.tsv` and `schedule.tsv` rows for the new names (`battle_*`) are not regenerated here; the test pass has to run every function listed in the commit (all new, none verified).
Files: the 25 files of lane L04 in `tools/native/rest4_plan.json`. What changed: `boot_libultra.c` is typed C (OSContStatus / OSContPad / OSTimer, a 64-byte PIF block, native globals `lastcmd`, `maxcont`, `timercnt`, SI access through the kernel port) with registry entries only for the functions the emulated runtime calls by address; the kernel port (`kport_*`, `boot_pfs.h` / `boot_pfs_rom.c`) is now the only place that names an emulated queue, the SI DMA or the clock by address; `PakState` has its OSPfs members and the file names (`heap_types.spec`, regenerated), so `pak_poll`, `pak_note_delete`, `pak_note_flush`, `pak_note_load` call the typed osPfs functions through `save/pak_pfs.h`; ghost header bytes are `ghost_header_encode / decode` (`nat_ghost.h`); `pak_note_block_checksum_update` works on the ProfileBlock bytes.
Audit counts over the lane files (`end_state_audit.py` patterns): addr 132 to 74 (boot_libultra 76 to 16; the rest is the adapters of `boot_pfs_rom.c`), dispatch 5 to 0, macrocall 143 to 64 (definitions and #undef names of the library functions), registry call sites after preprocessing 104 to 15 (all in the kernel port). Build (-j2, `/tmp/native-rest4-L04`): runtime library and game library build; the runner link fails on `nl_sample_bank` (`nl_samplebank_global.c` is in no build list at `bb3d1bba`, unrelated to this lane).
Left: the heap hub (`heap_free`, `pp_heap_handle_alloc`, `pp_heap_block_size`, note image payload bytes read through `NatWin`) waits for the L07 typed interface; `pfs_queue_word` / `kport_*` and the registry entries of `boot_pfs_rom.c` wait for the typed kernel (L01); the unconverted callers of osPfs* in `fe10_ptpak.c` (L13) and `rumble_init_all.c` keep the integer entries.

## Rest round 4, lane L13 fea (branch `native/rest4-L13`, from `bb3d1bba`; frontend files of part 1, 24 files; code only, build only)

Merged into the branch before the work (their typed interfaces are what the callers call): `eb401d75` (L07 hub: typed heap payloads, `Xform *` / `NlTexture *` / `NodeLights *` scene-node interfaces) and `native/rest4-L04` (typed `OSPfs` interface, `save/pak_pfs.h`).

What changed:
- Registry macro sites: `res_request` (4 sites) is `bsp_resource_request(id, 0, 0, 0, NULL)` of the spine; `gate_road_cross_find` takes `route_pts->pts` and `map_net`; `profile_track_get` is the byte of the profile block (`profile_track`: +76 / +96 / +112 / +132 by mode, through `pb_at`); `profile_option_get` / `_set` / `profile_track_set` take `ProfileRef *`; `text_draw`, `ui_box_create`, `NewMultiBlit`, `ui_box_move` (`pp_ui_box_move_record`), `osSendMesg` / `osRecvMesg` (pak lock `nat_lock_give(NAT_LOCK_PAK)`, heap lock inside `pp_heap_free_locked`), `rom_memset` / `rom_memcpy` (`memset`, a local) are direct calls. The Controller Pak note open works on the typed `OSPfs` of the port record (`pak_pfs_load` / `pak_pfs_store`, `pak_free_blocks`, `pak_file_state`, a local `pak_file_allocate`) and the file name and extension of an entry (`PakState.file_text`). No file of the lane includes `rom_calls.h` any more (`fe10_ptpg.c` and `fe10_ptres.c` get it through `fe10_pt_text.h`, shared with L14's `fe10_ptu.c`); `cc -E` of the 24 files shows no `pp_call_*(0x...)` site.
- Typed interfaces: scene-node create / texture / lights calls pass `Xform *` / `NlTexture *` / `NodeLights *` (hub contracts of L07), `pp_heap_free_locked(void *)`, `pak_error_box_show` with the typed retry and abort flags, `osViSetMode(const OSViMode *)` and `osViSetSpecialFeatures(u32)` as declared in `frontend_platform.h` (the signatures of the kernel lane's `nat_hw.h`; `frontend_platform_pending.c` holds weak definitions that stop with the name of the missing piece until `nat_hw.c` is in the program, listed in `lib.mk` and `NATIVE_LIB_DEPS`).
- Spec (`heap_types.spec`, regenerated): pointers `fe_ovl_t` track blit and the two venue sound blits, `unk_8011AD60_t` the two adjust boxes, `audio_options_t.title_box`, globals `records_box`, `records_blit` (+ `records_blit_desc`, the descriptor `NewMultiBlit` read from the image), and the string tables `records_row_names`, `cir_model_names`, `cir_trophy_names`, `cir_trophy_text_names`, `car_stat_format` as `u8 *` arrays.
- Harness-only code removed: the `replay_*` / `mat_n64` helpers and `stack_residue` (a frame cell nothing in the native code read), `TextRef.n64` and the frame slots of `fe10_cardraw.c` (`NAT_FRAME_ADDR`, `pp_call_v` text replay), `nat_local_addr` / `nat_local_release` of text buffers, the two frame slots of `options_menu_anim.c` (a local `old_y`; the two button texture names are the literals "BUTTON_SELECT" / "BUTTON", the strings at 0x80121048 / 0x80121058).

Audit counts over the 24 files (`end_state_audit.py` patterns, bb3d1bba to now): addr 8 to 1, dispatch 6 to 0, image 0 to 0, cpu 0, macrocall 169 to 146 (the remainder is the prototypes and calls of native functions whose names are also macros of `rom_calls.h`, e.g. `mat3_tilt_x(`, `title_pos_calc(`), bridge 549 to 423 (about 390 are the `pp_thunk_*` / `pp_info_*` glue), lit 346 to 337 (comments), name 424 to 421. Address uses outside the thunks (`nat_map_n64`, `nat_map_host`, `nat_ptr`, `nat_obj_at`, `nat_local_*`, `NAT_FRAME_*`, `NAT_CALL`): 173 to 31. Builds (`-j2`, `/tmp/native-rest4-L13`, deleted afterwards): `game/runtime` library, `tools/playable/run --build-only` (runner link), `make -C game lib`, `-fsyntax-only` of `dc_main.c`, `state_native.c`, `state_identity.c`: no error.

Left, with the reason:
- The thunks, `pp_info_*` rows, `PPArg` / `PPRet` of the 24 files: the registry (`ports.mk`, `registry_prod.c`, the `*_adapters.mk` HAND_SRCS lists, `manifest.tsv`) names them; removing them is the integrator's registry step.
- Shared words of other lanes' files: `unk_8011AD60` is typed, but `arr_803B9AA0` / `unk_803B9A8E` (the transform owner table, also read by `save/scene_node_create_owned.c`), `arr_8011A8D8`, `arr_8011EAD0`, `car_name_strings`, `arr_80110030` (string address tables also read by `fe10_ptu.c`, `text_native.h`, `ui_palette_set.c`, `audio_options_slide_draw.c`, `ai/audio_options_layout_measure.c`), `GhostRefA/B.id` and `PakNote.func` (the `PakNoteHandle` words, 6 `save/` files) stay address words; `note_in_port`, `owner_table_set` and the `nat_map_host` string reads follow them.
- `pp_init_state_begin(nat_profile_owner_view(nat_map_n64(...)))` (`fe10_track.c`) and `pp_unl_recompute(owners)` (`fe10_ptpg.c`): the callee takes a `ProfileOwner` snapshot view parsed from the note image; a native builder from `ProfileRef` needs the profile block as big-endian bytes, which `ProfileBlock` is not (its scalars are native-endian). `fe10_carsetup.c` casts `players[].handle_48` to `ProfileOwner *` for the same callee (as in the base).
- Display lists and vertex blocks (`fe10_trackframe.c`, `fe10_tracksetup.c`): the command words hold N64 addresses the RSP reads (`nat_map_n64(track_vertex_block)`), and the venue blocks are host buffers registered at the address `pp_heap_alloc` answers (`nat_foreign_add`; the allocator answers addresses, L07's left item). `NewBlit(owner)`, `Blit.image` and the `pp_RenameBlit` name are address words of the blit renderer.
- `fe10_ptpak.c` heap image of a note: `pp_heap_handle_alloc` answers a handle slot address (L07); `note->enabled`, `nat_peek_u32(image)` and `nat_obj_at(NAT_SID_ProfileData, image)` follow it. `note->func` / `func_arg` carry registry addresses (`pp_info_ghost_entries_drop.addr`), a function identity word of the pak lane's `PakNote`.
- `c_identity` is passed as the transform of the trophy text node (`fe10_ptcir.c`): it is a ROM constant the model holds as 4 native bytes; the node reads 48 bytes at it. It needs a typed 48-byte constant shared with `scene_node_create_owned.c`.
- `fe_md_name` (`fe10_menudraw.c`): the registry entry reads the player from the caller's stack word; its native callers pass it.
- Placeholder names (`unk_*`, `arr_*`): a rename changes the shared name tables of all lanes.

## Rest round 4, lane L14 feb (branch `native/rest4-L14`, from `native/rest4-plan` bb3d1bba; frontend part 2 and the frontend ports of `game/boot`, 24 files; code only, build only)

Files: `boot/boot_frontend.c`, `boot_menu.c`, `boot_mode.c`, `boot_players.c` and 20 files of `game/frontend` (`options_*`, `pak_error_box`, `pause_panel_clear`, `postrace_screen_draw`, `profile_*`, `results_*`, `snd_listener_vectors_set`, `sync_acquire_menu`, `text_font_set`, `text_native.h`, `ui_frame_draw`).

**What changed.**
- Registry macros: `rom_calls.h` and its `#undef` lines are gone from 22 of the 24 files (`sync_acquire_menu.c` still includes it for `rom_osRecvMesg`; `ui_frame_draw.c` no longer needs it). The calls are direct: `RemoveBlit`, `pp_NewMultiBlit` on the typed descriptor tables (`startup_blits`, `title_blit`, `after_title_blits`, `main_menu_blit`, `mode_select_blit`, `options_list_blit`, `options_page_blit`), `bv_deadline_set` for `viScheduleTick` (9 sites), `bsp_resource_request` for `res_request` (`text_font_set`; the arena word `unk_80114740` is a constant 0 in the data), `pp_results_cell_box_draw` / `pp_text_ellipsize_to_width` / `pp_text_draw` / `pp_text_width` with typed arguments (`results_standings_stunt_draw`: the three frame locals and their `nat_frame_local` addresses are plain arrays; `results_standings_text`: the player name is `ProfileRef.slot->name`, the title is `nat_str_entry`), `pp_pak_note_image_release((PakImageObj *)arg0->slot)`, `pp_ui_box_move_record`, `pp_circuit_code_build` (with the owner view of the current player's profile), `nat_sprintf` / `nat_strcpy` on the slot name arrays and a per-record `memset` (`profile_slots_init`), the sound command lock `nat_snd_lock_take` / `nat_snd_lock_give` instead of the emulated queue `0x80142728` (`snd_listener_vectors_set`; the ROM's `node_hook_noop` on the node has no effect and is not called). The parenthesised `(name)(...)` forms that bypassed a macro are plain calls.
- Hub callees (L07's contract): the call sites use the typed interfaces `scene_node_create(s32, Xform *, s16, s32)`, `pp_sign_extend_call(s32, Xform *, s32, u32)`, `pp_scene_node_tex_set(s16, NlTexture *, s32)`, `pp_heap_block_use_count_adjust(void *, s32)` (the row's `Xform`, the `NlTexture` a name lookup answers, the payload object). They compile against `native/rest4-L07` eb401d75 (merged into a scratch branch for the build check), not against the plan base.
- Spec (`heap_types.spec`, block "rest4 lane L14"; the generated files regenerated, 12,965 roots / 3,147 structs): `startup_jingle`, `title_music`, `after_title_music`, `mode_screenobj`, `menu_obj` are `Blit *` (the music / jingle chains `pp_NewMultiBlit` answers; `boot_frontend`, `boot_mode`, `boot_menu` store and remove them without `nat_map_host`); `menu_row_names`, `mode_names`, `row_names` are `u8 *[]` (the row names a lookup takes: no `nat_map_host` of a word); `options_row_names` (was the placeholder `arr_801164E8`), `options_tex_cursor`, `options_tex_b1`, `options_tex_button_title` (the texture names `options_menu_setup` looked up at literal ROM addresses; 8, 4 and 16 bytes of the data segment), `fmt_player_slot` (the default slot name format), `options_list_blit` / `options_page_blit` (the two descriptors that lay inside `options_menu_rows[14..31]`, which is now 14 rows), `options_menu_t.title_box` is `arr_80116DE4_t *`.
- `nat_local_addr` / `nat_local_release` of buffers that only typed text functions read are gone (`boot_menu` 2, `boot_frontend` 1); `profile_ref(u32)` of `boot_players` is inlined into its thunk; `postrace_screen_draw`'s `width()` is `string_width_px`.

**Measured** (`end_state_audit.py` patterns over the 24 files, base bb3d1bba / after): addr 0 / 0, dispatch 1 / 1, image 0 / 0, macrocall 115 / 87, bridge 255 / 200, lit 242 / 235, name 279 / 275. Registry call expansions (`cc -E`, lines of the file itself) 33 / 2 (`sync_acquire_menu` 1, `ui_frame_draw` 1). The 87 `macrocall` are names of native functions that still have a macro in `rom_calls.h` (`RemoveBlit`, `mat3_scale`, `mat3_tilt_x`, `mat3_turn_z`, `mat3_copy`, `stat_race_update`, `title_pos_calc`, `rom_osRecvMesg`): they fall when the macros are deleted. The 200 `bridge` are the thunks and `pp_info_*` of the files' ports (6 each) plus `nat_map_host` / `nat_ptr` glue in the thunks.
Build: the game library, `game/runtime` library and the syntax check of the 23 sources and of the three other users of the changed globals (`options_screen_draw`, `options_menu_anim`, `options_menu_input`), `native_layout.c`, `native_ser.c`, with `native/rest4-L07` merged (see the build note above).

**Left, with the reason.**
- `sync_acquire_menu` (`rom_osRecvMesg` on `unk_80152750`): that queue is the audio task reply queue, created by `audio_init` (`rom_osCreateMesgQueue`) and posted by `audio_task_submit` on the emulated kernel by address (L03 / L01); there is no platform `OSMesgQueue` object for it, and a queue of its own would never receive a message. The function has no native caller.
- `ui_frame_draw` (`pp_call_v` of a sprite callback, `nat_map_host` of the sprite `tex` / `pal` words, `nat_map_n64(viewport_ptr)` in the lights of the display list): the `tex` / `pal` words of `input_buffer` are shared u32 words written by `hud/ZOID_AddBlit.c`, `input/blit_slot_*.c` and read by `native/nat_render_glue.h`; they hold a texture record, a colour, or a callback address and its argument. Retyping them changes files of other lanes (L11, L18); the callback targets have no table in `nat_dispatch.h`. The viewport lights go into display-list words as addresses, which the display-list reader (L04) takes.
- `profile_progress_erase`: `pp_records_remove_owner` is given the address of the profile reference as the owner id (`rank_ids[].id` holds ROM-address words of name rows and profile references; the writers are `GetHighScoreName.c`, `name_table_find_or_add.c`, `records_merge_player.c`: other lanes).
- `results_flow_update`: `pp_circuit_code_build` takes the code string buffer as an address word and the `ProfileOwner` view built from the profile slot (`nat_profile_owner_view`): L04's callee; the call is direct but keeps `nat_map_n64`.
- Thunks, `pp_info_*` and the overlay registration (`boot_frontend_install`, `boot_overlay_add_from`): `fe_screen_dispatch` calls the screens directly, but the registry entries serve the oracle and the registry callers of other lanes, and the overlay table is L02's; L16 removes them.
- `pak_error_box(u32 box, ..., u32 a4, u32 a5, u32 a6)` keeps its address interface: `fe10_ptpak.c` (another lane) calls it with the flag words and the poll routine's ROM address; the typed `pak_error_box_show` has no other caller yet.
- `pp_pak_system_init((s32)pak_error_roms[...])` keeps the ROM address of the pak error callback (an id table in `nat_dispatch.h`; the callee is L-save's).
- Placeholder names (`unk_`, `arr_`, hex suffixes) in the files: no names for them in `rec_fields_rr.tsv`; none invented.
### Rest round 4, lane L16 (audio and MusyX, part 2) -- code phase

17 audio files lose their `pp_thunk_` / `pp_info_` glue and their entries in registry_prod.c and the three oracle registries (every caller was already a direct C call). Typed replacements: frame slots and `rom_memcpy` / `rom_memset` / `rom_strcpy` in audio_options_anim, res_palette_find (search over the loader's `NlPalette` records), voices_init (per-slot and per-node clearing), gate_table_load (field-wise decode of the track blob through `audio/track_blob.h`, shared with road_data_load); `snd_listener_add` links its nodes on their typed `next` / `prev` members; the heap hub callees are called with payload pointers (L07 interfaces); `video_options.title_box` is a typed `arr_80116DE4_t *` (spec `ptrfield`), `Checkpoint.tail_bytes` a spec `extend`. Left: `road_graph_link_build` / `track_bounds_compute` stay registry macros (their typed arguments are gathered by thunks in L21 / L19 units); the stream buffer of hw_stream_loop_pad and the track blob are still read by address (no typed owner yet); CarSlot callback words stay ROM addresses (read by car_visuals_hide).

## Rest round 4, lane L22 (branch `native/rest4-L22`, from `native/rest4-plan` bb3d1bba; 23 files of ai, cars, crash, inflate, input, memory, save; code only, build only)

**Measured** (`tools/native/end_state_audit.py` patterns on the 23 files; live registry macro = a rom_calls.h macro called by a file that includes the header and does not `#undef` it): addr 5 -> 1, dispatch 1 -> 0, image 0 -> 0, cpu 0 -> 0, macrocall 39 -> 34 (28 of the 34 are names of native functions that have a macro: prototypes, definitions, direct calls), live registry macro uses 11 -> 6, bridge 140 -> 117, lit 105 -> 98, name 217 -> 210. Build: `tools/playable/run --build-only` (`-j2`, build dir under /tmp, deleted afterwards) and `make -C game lib` link; every converted file passes `-fsyntax-only` with `native/types.h`.

**Done.** `obj_pool_alloc` takes a `PoolHdr` (`pool_node_remove` already did) and `crash_effect_spawn` calls it on `entity_pool` (layout asserted), takes the entity by pointer and gives `scene_node_create` / `scene_node_tex_set` the matrix and texture record by pointer. `audio_options_setup` calls `res_record_find_by_name` and the texture lookup directly; the twelve resource and texture names are string literals (the data segment's strings, read from the dump, not committed as data). `blast_effect_spawn` used `(u32)effect_node_alloc()` and then `nat_ptr`: the typed function returns the node, the cast through a 32-bit integer is gone. `scene_node_create_owned`: `pp_xform_alloc`, one shared identity `Xform` (the ROM's `c_identity` is split over several 4-byte roots natively, an `Xform` over it read other roots), the table word mapped once. `inflate_io_wait`: two host windows and a synchronous `gc_pi_read` (no queue, no DMA call; the ROM function is never called by the game, `bsp_lzss_decode` reads the resources folder). `deflate_mem` calls `pp_heap_free_locked` on the block's payload instead of its own static `pp_heap_free_locked` / `pp_mem_free`. `pad_homes.h` / `pad_process.c`: pad 3's word is the integer it is in the overlapping pointer member of car_model_slots (no `nat_map_*`). `prompt_box_update`: the dead `poll_call` (the live copy is in pak_error_box.c) and the unused `N()` macro removed. `profile_chain.h` (included nowhere) removed.

**Left, with the reason.**
- `update_game_data` (`osStopThread` / `osStartThread` of the sim thread 0x80034840, the same two calls as setcamview and car_model_appearance_set): the end state is `osStopThread(OSThread *)` of nat_platform.h on the handle the main thread's creation code makes; the thread is created in boot_spine (spine lane) and nat_platform.c is not linked before the integrator step (os_shim.c defines the same message-queue names; there is no osStartThread / osStopThread outside the registry). Stop and start cannot be dropped: osStartThread of the priority-7 thread preempts the caller.
- `rumble_init_all` (`osMotorInit`, `__osMotorAccess`): the typed functions are in boot_pfs.c, but their `OSPfs` is assembled from the PakState members by `boot_pfs_rom.c` (pak lane); a copy of that marshalling here would be the seam again.
- `event_alloc` / `event_post` (`list_remove`, `list_insert_before`): the list header at 0x80149808 / 0x80149860 is a `u8` root plus `event_free_list.head` / `event_list.head` (u32) in the model, not a `NatList`; a typed header root renames or drops those members, which event_free.c, sound_cmd_thread.c, sound_emitter_schedule.c and boot_gfx.c read.
- `slot_deactivate` (`ResSlot.p0C`), `race_hud_release` (`race_hud.blit_main` / `blit_standard`), `records_merge_player` (`rank_ids[].id`), `EffectNode.unk_14` callbacks of blast_effect_spawn: address words in shared model members that other lanes' files read and write as `u32`; the typed pointer is a spec change all of them have to follow.
- The calls of `deflate_mem`, `slot_deactivate`, `audio_options_setup`, `crash_effect`, `blast_effect_spawn`, `scene_node_create_owned` to `pp_heap_free_locked` / `pp_heap_block_use_count_adjust` / `scene_node_create` / `pp_scene_node_tex_set` pass pointers, as `iface.contracts` says the owner lane (L07) defines them; until that lane is merged the old integer entries receive a truncated pointer (the declarations are local to each file).
- `dm_finish` of deflate_mem (`NAT_FRAME_ADDR`): the thunk side puts the original's stack address back into the freed state record for the harness.
- Thunks, `pp_info_*` rows, `nat_map_host` / `nat_obj_at` argument glue (the rest of the 117 bridge hits), the frame aliases of prompt_box_update (`nat_frame_local`): registry and harness glue of the integrator step.
- Names (`unk_*`, `arr_*`, hex-suffixed members) and address literals: members and roots of the shared model (Car, CarData, audio_options, car_model_slots, ...) read by other lanes' files; a rename is a change of the shared name tables and `types.h`.

## Rest round 4, integration (branch `native/rest4`, from `native/rest4-plan` bb3d1bba; code only, build and one boot)

Merged in order: `native/rest4-L01` .. `native/rest4-L22` (22 merges, 93 commits over the base, 466 files changed). Conflicts were in generated files (`types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md`: taken from one side and regenerated at the end), `plans/native-conversion.md` and `tools/native/heap_types.spec` (both sides kept, every conflict was two appended blocks), and in code: `nat_locks.h` / `nat_host.c` (L01 and L03 each made the sound command queue: L03's `nat_queue(NAT_Q_SND_CMD)` stays, L01's `nat_snd_cmd_queue` is gone), `boot_os.c` / `boot_spine.c` (L05's renamed boot_res entries against the L01 and L02 rewrites: the rewrites stay, the integer entries are `boot_res_load_by_rom_n64` / `boot_res_pi_read_n64`), `heap_free_locked` payload pointer (L01 and L07), `race_load.c` (`battle_scorch_reset`), `Makefile`s and `core_tests.sh` (L10's library sources), `render/Makefile` (L09 and L11), `snd_listener_add.c` and `musyx_hooks.h` (L16 against L15 and L03), `oracle_loop/registry.c`, `finish_state_alt.c` (L19 against L22).

**Regenerated.** `tools/native/gen_native.py` (`types.h`, `native_layout.c`, `native_layout.tsv`, `native_model.md`) and `tools/native/unblock.sh` (`callee_interfaces.tsv`, `opaque_*.tsv`, `pointer_*`, `schedule.tsv` / `schedule.md`). Not regenerated: `converted.tsv` (needs a diffcheck run, Test phase) and `design_decisions.tsv` (written by hand; the rows of the interfaces the lanes changed are not updated).

**Spec changes of the integration** (each one because two lanes made the same object two different ways):
- `OSScTask` is 128 bytes with every member of the RSP task record (`task_flags`, `ucode*`, `dram_stack*`, `data_ptr`, `data_size`, `yield_data_*`, `commands`, `reply_kind`, `next_framebuffer`), `reply_queue` is `ptr ext:OSMesgQueue`, `reply_msg` is `ptr s16`, and the two frame task records of the display list are the root `taskrec` of that type (L02's frame task submit and L01's scheduler were working on two views of the same 128 bytes: `taskrec_t` and `OSScTask`). The words after the records are `unk_80156CE0` (`unk_0` the slot counter of `model_bbox_vertices`, `unk_C` the frame buffer of `game_late_init`). The frame done message is `taskrec[i].reply_kind` (kind 2), as the word at +92 was.
- `cur_aud` is `OSScTask *`; `PakState` word +16 (the queue of the record's OSPfs) is `ext:OSMesgQueue` (`pak_pfs_load` / `pak_pfs_store`).

**Code of the integration.**
- Scheduler clients: `nat_sched_add_client` is `osScAddClient` on the root `sched` (L03 kept a second client list that the scheduler of L01 never walked). The frame request, frame reply, loader lock, loader request and SI event queues of the spine are the platform queues of `nat_queues.h` (`boot_frame_queue()` etc. return them); the SI event message is a native `s16` (L03's `pad_init` stored two big-endian bytes that L02's pad read compared as a native `s16`: the pad read waited forever).
- `frame_event_dispatch`, `frame_task_submit`, `race_load_slots_reset`, `sync_acquire_menu`, `audio_thread.c` (host drivers), `rumble_init_all`, `update_game_data`, `car_model_appearance_set` call the typed platform (queues, `sched.thread`, `sched.command_queue`, `boot_game_thread()`, `pak_pfs_load` / `store`); `osContInit`, `osContStartQuery`, `osContGetQuery`, `osContStartReadData`, `osContGetReadData` are the names of L04's functions in `boot_libultra.c`; the kernel port of `boot_pfs_rom.c` (`kport_*`, `pfs_port_*`) is on the platform queues, `osGetTime`, `osGetCount`, `__osSetCompare` and `__osSiRawStartDma(dir, block)`. `boot_platform_pending.c` and `frontend_platform_pending.c` (L02's and L13's weak stubs) are deleted: L01 and L04 define the calls.
- The heap and scene-node hub contract (L07) was not followed by more than 30 files of other lanes that declare the old integer prototypes locally (they compile and are wrong at run time: the first boot died in `pp_heap_block_use_count_adjust(buffer_a)`). Their prototypes are the typed ones and their calls pass `nat_map_host(address)` (what the registry thunks do). A text check of every non-static function declaration against its definition (pointer against integer parameter or result) finds no mismatch left outside tests; the same check found `bs_create_scheduler`, `bsp_inflate`, `bsp_resource_request` (arena), `pp_circuit_code_build` (name), `pp_heap_poison`, `boot_res_pi_read` (dma_list_next), all fixed.
- 136 registry macros of `rom_calls.h` that no source expands are deleted (189 -> 52 macros): the libultra, VI and Controller Pak macros (their functions are typed C in `nat_platform.c`, `nat_hw.c`, `boot_vi.c`, `boot_pfs.c`), `viScheduleTick` / `viAddTicks` (`bv_deadline_set` / `bv_deadline_add`), and every macro that only a `#undef` kept alive. `tools/native/drop_dead_macros.py` reports 0 dead now.
- Build set: `nat_platform.c` and `nat_hw.c` are in the production library (`NATIVE_LIB_DEPS`); `core/os_shim.c` is no longer in `game/lib.mk` (it is the reference kernel of the oracle programs: `tools/native/core_tests.sh`, `tools/audio/*`, `game/unlocks/test.sh`, `tools/race/mutate_check.sh`, `tools/port2/*`, `Rush2049-Mac/scripts/make_snapshots.sh` link it); its cartridge mapping and address conversion (`gc_pi_map_file`, `gc_pi_read`, `gc_pi_dma_to_rdram`, `osVirtualToPhysical`, `osPhysicalToVirtual`) moved to `core/pi_map.c`, which `lib.mk` lists and those programs link next to it. Two stale names (`physics/helpers.c`, `physics_host.c`, deleted before the base) are out of two link scripts. L10's `NATIVE_LIB_SRCS` patsubst was wrong (the library target had no rule): fixed.
- `tools/native/end_state_audit.py` PROD set follows the new build set.

**Builds (all from a clean build dir, `-j2`, `/tmp/native-rest4`, deleted afterwards).** `tools/playable/run --build-only` (production library 1179 port + 98 hand + 19 shim objects, and the runner link), `make -C game lib` (libgamecore.a), `Rush2049-Mac/scripts/build_gamecore.sh` (1366 objects into `libgamecore_app.a`) and `swift build` (Build complete), `tools/loaders/build_runner.sh` and `tools/gate/standalone.sh` (built; standalone run for 300 fields: state 0x40000000, no stub). `-fsyntax-only` of the 1323 sources that include `native/types.h`, `rom_calls.h`, `pp_rt.h` or `boot.h` outside the test class: 0 errors; in the test class one file does not compile, `game/race/rftest/oracle_rf.c` (it did not at the base either).

**Boot (once the code built, the owner's check).** `tools/playable/run --resources <resources folder> --fields 400`: state 1 at field 23, state 2 (start-up screen) at field 26, title (0x40000000) at field 206, 180 fields after state 2 as `references/boot-and-threads.md` has it for the console; 400 fields, 189 graphics tasks, 765 AI buffer ends, 391 controller reads, 12 threads, 0 stubs, exit 0. The summary fields `audio` (0) and `pi` (0) count scheduler audio tasks and PI DMAs: the audio tasks go to `nat_audio_task_submit` and the resources load through the typed loaders now, so those two counters stay 0. Not run: any script, playthrough or test suite.

**Address view: nothing of it could be removed.** Users that remain, outside tests: `nat_mem_*` (`native_ser.c`, `nat_res_fill.c`: the loader block bytes, L05 left), `nat_residue` (`nat_thunk.h`, `musyx_native.h`, `native_ser.c`: the sample and resource bytes of the mixer, L11 left), `gc_mem_ops` (`core.c`, `boot_res.c`: the power-on image that `nat_boot_import` reads, L05 left), `nat_ptr` / `nat_map_n64` / `nat_map_host` (231 and 128 production files: the address words of the shared model, each lane's left list), the harness (`state_native.c`, `dc_main.c`, the oracle programs: the diffcheck contract is an address image). They go with the lanes' left items and with the Test phase.

**Audit (`python3 tools/native/end_state_audit.py .`, after the integration).**

| class | addr | cpu | dispatch | bridge | lit | name | goto | image | macrocall |
|---|---|---|---|---|---|---|---|---|---|
| prod | 295 | 0 | 16 | 8938 | 4479 | 5201 | 9 | 82 | 528 |
| header | 192 | 0 | 62 | 460 | 1096 | 1992 | 0 | 48 | 60 |
| runtime-other | 0 | 0 | 0 | 44 | 15 | 0 | 0 | 0 | 8 |
| other | 0 | 0 | 0 | 5 | 32 | 21 | 22 | 0 | 22 |
| test | 10118 | 72221 | 2698 | 1465 | 10688 | 8486 | 4626 | 266 | 6 |

(dispatch of the headers was 198 before the macro deletion.) Not zero, hit by hit:
- addr (prod 295, header 192), image (prod 82, header 48): the address view itself (`pp_rt.h` 92 + 13 image, `core.c` 44 + 13, `core.h` 14 + 17, `native_ser.c` 37 + 21, `nat.h` 11 + 9, `state.h` 36 and `records.h` 36 (the old address-named field macros; included by `boot_online.c`, `boot_res.c`, `boot_pfs_rom.c`, `pp_registry.c`, `fill_color_set.c`, `state_change_preprocess.c`, `rand_float_max.c` and the test class), `pi_map.c` 2 + 9) and the registry glue that reads a caller's N64 records or frame (`shims.c` 71, `boot_pfs_rom.c` 52 + 1 and `boot_libultra.c` 16: the ROM-address entries of the Controller Pak and controller code, called by address only by `tools/gate/pak_selftest.c` and the diffcheck harness; `NAT_FRAME_ADDR` in `deflate_mem.c`, `fe10_menudraw.c`, `fe10_carfns1.c`, `pak_ghost_save.c`: the thunk reads an argument the registry caller left in the emulated frame). `pp_registry.c` 16 image + 8 addr: the registry's own image hooks. 13 files of `shims/gen` and 8 more files with image 1: the hit is the word RDRAM or `nat_residue` in a comment or in the `nat_thunk.h` switch.
- addr of `boot_online.c` (36), `boot_res.c` (13 + 4), `boot_os.c` (11), `nat_res_fill.c` (1): the online screens' host page (new feature, not original code), the power-on image build, the shadow stacks of the host hooks and the `BootConfig` hook arguments (N64 addresses for `tools/playable/run.c`, `tools/sbs`, `tools/standalone`), the loader block bytes.
- dispatch (prod 16, header 62): `rom_calls.h` 53 (the 52 macros that remain), `pp_rt.h` 8 and `pp_registry.c` 8 (the definition and lookup of `pp_call_*`), `pp_fallback_stub.c` / `pp_shim_fallback.c` (the loud stub of an unported address), `hand_adapters.c` (the hand adapter of `event_post` for the race hooks) and six real sites whose callee is a ROM address word of a shared record: `Blit.anim_func` (`UpdateActiveObjects.c`, `NewMultiBlit.c`: 21 targets, six of them static callbacks in `fe10_cardraw.c`, `fe10_trackdraw.c` and the battle overlay), `CarSlot.cb` (`car_effects_update.c`: 15 targets), the sprite callback word of `ui_frame_draw.c`, and the overlay entry table of `boot_overlay.c`. A function-pointer member for each needs the targets exported from three lanes' files and the shared records retyped.
- cpu 0 outside the test class.

**Left, with the reason.**
- The 52 live registry macros (about 60 expansion sites outside tests: `boot_online.c` 13, `trk_surface_probe.c` 9, `pak_ghost_compress.c` 7, `playgame_state_change.c` 7, `pak_ghost_save.c` 4, `road_data_load.c` 4, `hand_adapters.c` 3 and 20 files with one or two): the callee is typed C already for `pak_block_checksum`, `pak_entry_alloc`, `pak_note_image_release`, `records_merge_player`, `ghost_record_insert`, `deflate_mem`, `pak_insert_poll`, but the call sites pass N64 buffer addresses of the note image and ghost stream (L04's heap hub: no typed byte arrays yet); `rom_memcpy`, `rom_memmove`, `rom_bzero` copy between model members through an address window (a host pointer to a member boundary is not a contiguous buffer); the list calls (`list_insert_before`, `list_remove` in `event_*`, `boot_gfx`, `sound_cmd_thread`, `snd_listener_voice_pools_init`, `coin_object_update`, `debris_object_update`) work on `u32` head and tail words of the model, not on `NatList`; the road and collision calls of `trk_surface_probe.c` take gathered copies of loader-owned bytes. Each is one of the lanes' own left items.
- The snapshot path of the Mac bridge (`gcb.c` without `RUSH_BOOT=1`) calls the libultra queues through the registry on an emulated kernel that no longer exists in the app (the app links `nat_platform.c`); the app sets `RUSH_BOOT=1` itself, so the shipped path is the boot path, and the snapshot path is dead until it is removed with the start-image loader (L11's left list).
- Test phase wiring: the oracle programs that link `os_shim.c` or call the removed kernel entries by address (`game/boot/test/oracle_boot.c`, `mutate_boot.py`, `tools/standalone/equiv.sh`, `tools/audio/boot/bootaudio.c` (`gc_audio_sp_task_start` takes an `OSScTask *` now), `shim_oracle.c`, `platform_test`), `converted.tsv`, `design_decisions.tsv`.
- Behaviour that the code phase cannot confirm and the Test phase must: the scheduler task records (`taskrec` as `OSScTask`: every word the frame task submit writes is a member now, `rdp_size` points at a zero `OSScSize` where the ROM pointed into the inflate window), the audio task path (no scheduler task), `osAiSetNextBuffer` takes a host pointer (the 8 KB alignment flag it keeps is computed from the host address and nothing reads it), the controller power-on wait on a local queue, `heap_alloc_at(nat_map_host(OVL_A_START))`.

## Rest round 5, plan (branch `native/rest5-plan`, from `native/rest4` 0c4856cb; code only, nothing run)

`python3 tools/native/rest5_plan.py --doc` (from `rest4_plan.py`; writes `tools/native/rest5_plan.json`) measured the tree exactly as `native/rest4` leaves it. The generated files and `heap_types.spec` are unchanged by it.

**Audit** (`end_state_audit.py`):

```
class               addr       cpu  dispatch    bridge       lit      name      goto     image macrocall
prod                 295         0        16      8938      4479      5201         9        82       528   files: addr=15 dispatch=9 bridge=939 lit=1033 name=649 goto=6 image=23 macrocall=119
header               192         0        62       460      1096      1992         0        48        60   files: addr=7 dispatch=3 bridge=45 lit=58 name=24 image=11 macrocall=3
generated              0         0         0         1     12871   1699140         0         0         0   files: bridge=1 lit=1 name=2
runtime-other          0         0         0        44        15         0         0         0         8   files: bridge=1 lit=1 macrocall=1
other                  0         0         0         5        32        21        22         0        22   files: bridge=3 lit=6 name=7 goto=1 macrocall=6
test               10118     72221      2698      1465     10688      8486      4626       266         6   files: addr=57 cpu=44 dispatch=14 bridge=25 lit=59 name=14 goto=6 image=58 macrocall=2
```

Outside the test class: addr 487, cpu 0, dispatch 78, image 130 in 53 files (`hits.by_file` has each by file and function). By file (function addr/dispatch/image):

- `game/audio/musyx/musyx_native.h` (L07): mxr_ptr 0/0/1
- `game/boot/boot_libultra.c` (L03): status_load 3/0/0; status_store 3/0/0; t_cont_init 2/0/0; t_get_rd 8/0/0
- `game/boot/boot_online.c` (L03): hstr 1/0/0; hfix 1/0/0; gstr 1/0/0; gcopy 1/0/0; cell 4/0/0; proj 4/0/0; texture 3/0/0; obj_new 4/0/0; obj_show 1/0/0; obj_alpha 3/0/0; obj_free_all 2/0/0; screen_build 2/0/0; row_pill 1/0/0; online_frame 1/0/0 ...
- `game/boot/boot_os.c` (L01): boot_os_stack_high_water 1/0/0; timers_init 10/0/0
- `game/boot/boot_overlay.c` (L02): ovl_thunk 0/1/0
- `game/boot/boot_pfs_rom.c` (L03): (file scope) 0/0/1; ld_bytes 1/0/0; st_bytes 1/0/0; st_bytes_changed 1/0/0; pfs_open 11/0/0; pfs_close 3/0/0; inode_open 1/0/0; inode_close 1/0/0; cache_open 1/0/0; cache_close 1/0/0; t_find_file 2/0/0; t_file_state 6/0/0; t_release 1/0/0; t_alloc_file 2/0/0 ...
- `game/boot/boot_res.c` (L05): (file scope) 3/0/2; put_res 3/0/0; load_sections 1/0/0; boot_res_power_on 1/0/2; boot_res_load_code 2/0/0; boot_res_pi_read_n64 3/0/0
- `game/core/core.c` (integrator): (file scope) 1/0/5; gc_rdram_init 0/0/4; gc_rdram_clear 0/0/1; gc_ptr 0/0/2; gc_r8 3/0/0; gc_r16 3/0/0; gc_r32 3/0/0; gc_r64 3/0/0; gc_rs8 2/0/0; gc_rs16 2/0/0; gc_rs32 1/0/0; gc_rf32 2/0/0; gc_w8 3/0/0; gc_w16 3/0/0 ...
- `game/core/core.h` (integrator): (file scope) 0/0/3; (file scope declaration) 14/0/14
- `game/core/pi_map.c` (integrator): (file scope) 0/0/1; gc_pi_read 0/0/4; gc_pi_dma_to_rdram 2/0/0; osVirtualToPhysical 0/0/4
- `game/frontend/fe10_carfns1.c` (L03): t_ff04 1/0/0
- `game/frontend/fe10_menudraw.c` (L09): t_name 1/0/0
- `game/frontend/ui_frame_draw.c` (L10): sprites_draw 0/1/0
- `game/hud/NewMultiBlit.c` (L15): pp_NewMultiBlit 0/1/0
- `game/inflate/deflate_mem.c` (L22): dm_finish 1/0/0
- `game/native/nat.h` (integrator): (file scope) 11/0/9
- `game/native/nat_buf.h` (integrator): (file scope) 0/0/1
- `game/native/nat_host.h` (L01): (file scope) 1/0/0
- `game/native/nat_links.h` (integrator): (file scope LkSlot) 0/0/1
- `game/native/nat_res_fill.c` (L05): nat_res_fill 1/0/0
- `game/native/nat_stage.h` (integrator): (file scope) 1/0/0; #define NAT_FRAME_ADDR 1/0/0
- `game/native/nat_thunk.h` (integrator): nat_bytes_view 0/0/1
- `game/native/nat_thunk_b6.h` (integrator): (file scope) 0/0/1
- `game/native/native_ser.c` (integrator): (file scope) 2/0/5; nat_import 0/0/3; import_roots 0/0/3; nat_export 0/0/4; obj_create 0/0/2; dorm_view 0/0/1; nat_peek_u32 1/0/0; nat_poke_u32 1/0/0; (file scope g_mem_ops) 10/0/0; nat_attach 0/0/2; nat_attach_enable 1/0/0; nat_residue 1/0/1; nat_mem_r16 1/0/0; nat_mem_w16 1/0/0 ...
- `game/objects/UpdateActiveObjects.c` (L17): UpdateActiveObjects 0/1/0
- `game/objects/anim_path_reset.c` (L08): (file scope) 0/0/1
- `game/objects/car_effects_update.c` (L17): pp_car_effects_update 0/1/0
- `game/render/tex_dl_set_image.c` (L07): (file scope) 0/0/1
- `game/render/tex_tlut_load.c` (L07): (file scope) 0/0/1
- `game/runtime/hand_adapters.c` (integrator): (file scope) 0/0/2; fwd_hud_message 0/1/0
- `game/runtime/pp_fallback_stub.c` (integrator): pp_unported_call 0/1/0
- `game/runtime/pp_registry.c` (integrator): (file scope) 6/0/5; pp_rt_init 0/0/3; pp_p_slow 0/0/4; pp_run_port 2/0/0; pp_ovl_dispatch 0/1/0; call_full 0/2/0; pp_call_v 0/1/0; pp_call_i 0/1/0; pp_call_f 0/1/0; pp_call_d 0/1/0; pp_call_l 0/1/0; pp_trace_rec 0/0/1; pp_trace_alloc 0/0/1; cr_word 0/0/2
- `game/runtime/pp_rt.h` (integrator): (file scope) 17/8/10; pp_p 1/0/2; pp_ld_u32_ 1/0/0; pp_st_u32_ 1/0/0; pp_ld_u8_x 1/0/0; pp_ld_s8_x 1/0/0; pp_ld_u16_x 1/0/0; pp_ld_s16_x 1/0/0; pp_st_u8_x 1/0/0; pp_st_s8_x 1/0/0; pp_st_u16_x 1/0/0; pp_st_s16_x 1/0/0; #define pp_ld_u8 1/0/0; #define pp_st_u8 1/0/0 ...
- `game/runtime/records.h` (integrator): #define LDR 6/0/0; #define STR 6/0/0; #define LDA 6/0/0; #define STA 6/0/0; #define LDR_IX 6/0/0; #define STR_IX 6/0/0
- `game/runtime/rom_calls.h` (integrator): (file scope) 0/1/1; #define inflate_decompress 0/1/0; #define rom_memset 0/1/0; #define rom_sprintf 0/1/0; #define rom_memcpy 0/1/0; #define rom_bzero 0/1/0; #define rom_sinf 0/1/0; #define rom_sqrtf 0/1/0; #define mat3_scale 0/1/0; #define vec3_length 0/1/0; #define mat3_copy 0/1/0; #define vec3_normalize 0/1/0; #define list_insert_before 0/1/0; #define list_remove 0/1/0 ...
- `game/runtime/shims/gen/guLookAtF.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/gen/guMtxF2L.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/gen/guMtxIdent.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/gen/guMtxIdentF.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/gen/guOrtho.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/gen/guPerspective.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/gen/memchr.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/gen/memcpy.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/gen/memset.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/gen/modff.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/gen/osGetThreadId.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/gen/osSetEventMesg.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/gen/strlen.c` (integrator): (file scope) 0/0/1
- `game/runtime/shims/pp_shim_fallback.c` (integrator): pp_unported_call 0/1/0
- `game/runtime/shims/pp_shims.h` (integrator): (file scope) 0/1/1
- `game/runtime/shims/shims.c` (integrator): pp_shim_bzero 1/0/0; pp_shim_sprintf 5/0/0; pp_shim_viUpdateTime 17/0/0; pp_shim_viGetTimeToDeadline 2/0/0; pp_shim_mq_create 6/0/0; wake_waiter 2/0/0; pp_shim_mq_send 9/0/0; pp_shim_mq_jam 9/0/0; pp_shim_mq_recv 10/0/0; pp_shim_post_event 2/0/0; pp_shim_osPiStartDma 8/0/0
- `game/runtime/state.h` (integrator): (file scope) 0/0/2; #define LD_1 6/0/0; #define LD_3 6/0/0; #define LD_4 6/0/0; #define ST_2 6/0/0; #define ST_4 6/0/0; #define ST_5 6/0/0
- `game/save/pak_ghost_save.c` (L04): pak_ghost_save 1/0/0

**ROM / overlay functions with no C definition anywhere in game/** (`rom.no_c_definition`): 5, none of which needs C (__floatundisf, __udivdi3, __ashldi3, __muldi3, highscore_entry_anim). Of the 319 addresses that game code reaches and no registration serves, 294 have a function of the ROM name, 25 have their C under a rest4 name (boot spine, VI manager, SI and timer routines) and 0 have none. 99 functions have their only C in registry glue (`rom.only_c_in_removed_glue`, each assigned to the lane of its file) and 54 have typed C that nothing calls (`rom.typed_c_exists_but_nothing_calls_it`: libultra and battle inside-parent functions).

**Callees with an N64-address interface** (`iface`): 62 callees outside the address view (3 are contracts: callers in more than one lane), 93 primitives inside it. **Address words in real code** (`address_view_users`): 745 uses in 251 files outside a registry thunk (`nat_map_n64` 348, `nat_map_host` 165, `nat_obj_at` 109, `nat_ptr*` 43); 568 more uses are inside registry thunks, and 854 files define `pp_thunk_*` / `pp_info_*` (the integrator removes them mechanically). Registry: 52 macros, 562 macro sites and 1 literal sites over 47 callees.

**Early test pass** (`tools/native/early_test.json`, branch `native/early-test`, pass on `fb8e0cac`): failing functions mapped to files by ROM address: callee-replay 254, callseq 75, fault 37, link 45, music 3, nocases 272, nosource 11, overrun 4, perturbed 128, value 14. Files of the categories fault, value, overrun, music and perturbed (190 fix rows) are lane files and each lane lists its rows (`lanes[].early_test_fixes`); the callee-replay, link, no-source and call-sequence failures are the harness lane's to re-triage (`early_test.recheck_after_harness`); the named failures have their lane in `early_test.not_function_failures`.

**Lanes** (24 of at most 24; no lane over 25 files or 150 audit hits (addr + cpu + dispatch + image)):

| lane | key | content | files | hits | macrocall | iface | address words | early fixes | glue functions |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|
| L01 | kernel | kernel: threads, message queues, timers, scheduler and the PI / SP / VI devices as native platform code (nat_platform, typed handles), the boot spine, | 24 | 12 | 2 | 3 | 20 | 1 | 8 |
| L02 | spine | boot spine: main, idle / game / render / loader thread entries, game_init, the ROM-address callbacks and frame callbacks, and the converted units that | 25 | 1 | 80 | 6 | 37 | 1 | 55 |
| L03 | paka | Controller Pak / SI / PIF path as native platform code (boot_libultra, boot_pfs_rom, boot_pfs, boot_pak), the pak callers, the rumble and pak system t | 25 | 106 | 90 | 16 | 84 | 1 | 32 |
| L04 | pakb | Controller Pak / SI / PIF path as native platform code (boot_libultra, boot_pfs_rom, boot_pfs, boot_pak), the pak callers, the rumble and pak system t | 25 | 1 | 17 | 1 | 42 | 11 | 0 |
| L05 | resources | resource parsing (race_load, boot_res, res_slot_fixup, res_chunks_init) onto game/native/loaders with typed records | 25 | 18 | 5 | 9 | 60 | 8 | 0 |
| L06 | music302 | the field-302 audio chain: music_start / pp_sndSeqPlayEx N64-address-vs-host-pointer bug, hw_sample_cache_resolve 4-entry overrun, the PI DMA of the s | 25 | 0 | 0 | 0 | 6 | 21 | 0 |
| L07 | image | memory-image readers: display-list reader, mixer, Mac bridge (gcb.c and the Swift files) | 25 | 3 | 0 | 2 | 14 | 1 | 0 |
| L08 | crash | first-race crash: the NaN in the AnimObj matrix that scene_mtx_instance reads (find the writer, fix the cause) | 25 | 1 | 8 | 4 | 54 | 5 | 0 |
| L09 | ss01 | subsystem lane: registry call sites, address words and early-test failures of frontend (25) | 25 | 1 | 96 | 1 | 37 | 2 | 0 |
| L10 | ss02 | subsystem lane: registry call sites, address words and early-test failures of frontend (18), audio (7) | 25 | 1 | 17 | 0 | 29 | 11 | 0 |
| L11 | ss03 | subsystem lane: registry call sites, address words and early-test failures of audio (25) | 25 | 0 | 0 | 1 | 16 | 11 | 0 |
| L12 | ss04 | subsystem lane: registry call sites, address words and early-test failures of audio (25) | 25 | 0 | 1 | 0 | 12 | 16 | 0 |
| L13 | ss05 | subsystem lane: registry call sites, address words and early-test failures of audio (22), render (3) | 25 | 0 | 5 | 2 | 59 | 8 | 0 |
| L14 | ss06 | subsystem lane: registry call sites, address words and early-test failures of render (25) | 25 | 0 | 11 | 1 | 19 | 16 | 0 |
| L15 | ss07 | subsystem lane: registry call sites, address words and early-test failures of render (1), camera (15), hud (9) | 25 | 1 | 27 | 1 | 35 | 13 | 0 |
| L16 | ss08 | subsystem lane: registry call sites, address words and early-test failures of hud (10), track (15) | 25 | 0 | 38 | 1 | 23 | 11 | 0 |
| L17 | ss09 | subsystem lane: registry call sites, address words and early-test failures of track (3), race (18), objects (4) | 25 | 2 | 43 | 1 | 26 | 8 | 0 |
| L18 | ss10 | subsystem lane: registry call sites, address words and early-test failures of objects (18), physics (7) | 25 | 0 | 35 | 0 | 23 | 10 | 0 |
| L19 | ss11 | subsystem lane: registry call sites, address words and early-test failures of physics (23), cars (2) | 25 | 0 | 30 | 0 | 29 | 8 | 0 |
| L20 | ss12 | subsystem lane: registry call sites, address words and early-test failures of cars (5), ai (4), input (6), modes (10) | 25 | 0 | 10 | 0 | 12 | 14 | 0 |
| L21 | ss13 | subsystem lane: registry call sites, address words and early-test failures of unlocks (1), memory (15), native (9) | 25 | 0 | 2 | 10 | 65 | 9 | 0 |
| L22 | ss14 | subsystem lane: registry call sites, address words and early-test failures of native (4), inflate (2), save (3), math (6), libc (1), boot (1), battle  | 25 | 1 | 39 | 3 | 43 | 4 | 0 |
| L23 | harness | diffcheck harness: build and run against the switched tree out of the box (callee interposition by symbol, link needs, reference tree), infrastructure | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| L24 | gates | gates: regcheck, run_all build and link failures, oracle program wiring, gram.py message, design_decisions rows | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

The integrator (not a lane) runs last: it deletes the address view, the registry, the thunks and `core/os_shim.c` (`integrator.job`; `integrator.files` has its files with their hits: addr 353, dispatch 73, image 121).

## Rest round 5, lane L04 pakb (branch `native/rest5-L04`, from `0ee8b820`; Controller Pak callers part 2, 25 files; code only, build only)

- `pak_ghost_save` / `pak_ghost_compress`: no registry macro and no frame address left. The note is opened with the typed `track_process_main_port` (name buffer, `ghost_note_ext`, size, company, game), the ghost buffer is released with `pp_ghost_record_insert` on the encoded header bytes and the stream window, the ghost block is copied into the note image as header members plus a stream window, `free_locked` takes the payload. Spec: `ghost_note_ext` (4 bytes at 0x801211F4); two placeholder tables renamed (`pak_ports_scanned`, `rumble_patterns`). The generator (`gen_native.py`) renames `OSScTask` to `OSScTask_n` in this environment; the generated files were kept at `OSScTask`.
- Early-test fixes: `profile_view_get` took a `ProfileRef` while its thunk and its caller (`steady_move_cam`) hand a `ProfileOwner` (the 58/58 crash), it now reads the `NlProfile` of the owner; `profile_car_part_get` reads on into the next car entry for option >= 12 as the ROM does; `pak_str_decode` stages the 72 free bytes of the ROM frame (a fault only above that); `rumble_thread_main` returns when its client-queue wait is answered without a message instead of running the motor pass again and again. Not code bugs of these files: `option_default_get` (a selector above 40 returns the caller's stale v0 in the ROM), `profile_options_sync` (the viewport buffer toggles on the word 0x8002B014, `nat_vi.current` is a host variable the harness state does not set: `update_viewport.c` / `boot_vi.c`), `profile_car_set` / `profile_init` (mark_dirty of a pointer into the profile block: the callee-log replay), and the perturbed pak_free_notes_count / pak_notes_close_all / pak_dirty_next / pak_port_dirty_refresh (a port or file index outside the tables reads the neighbouring words in the ROM; faults here).
- `records_merge_player` and `pak_ghost_entry_add` are `pp_records_merge_player` / `pp_pak_ghost_entry_add` (their names were macros of rom_calls.h); `fe10_ptrec.c` follows.
- Builds (`-j2`, `/tmp/native-rest5-L04`, deleted afterwards): `tools/playable/run --build-only`, `make -C game lib`: no error. Audit patterns over the 25 files: addr 1 to 0, macrocall 17 to 0, name 31 to 29, bridge 223 to 221 (the `pp_thunk_*` glue and the heap-object accessors), image 0, dispatch 0.

## Rest round 5, lane L05 (branch `native/rest5-L05-resources`, from `0ee8b820`; resources; code only, build only)

Done: `boot_res_load_by_rom_n64` and `boot_res_pi_read_n64` take a block pointer (callers pass `nat_map_host(...)`; the cartridge log gets the address through `nat_res_log_addr`, the write goes through `nat_res_write` in `nat_res_fill.c`); `pp_game_load_overlay` takes the area and the bss as blocks with lengths (the unused name and ROM-start words are gone); `pp_res_chunks_init` takes the header block. Build (`-j2`, `/tmp/native-rest5-L05`): production library and runner link, no error.
Audit patterns over the 25 lane files (addr + cpu + dispatch + image): 18 -> 13 (addr 14 -> 9, image 4 -> 4).
Left: `res_word` / `res_word_add` / `section_points_set` / `track_blob_set_word` (the words of the chunk table, PTHD / OBHD records and the road blob are N64 addresses in the file format that `venue_native.h`, the placement and route readers of other lanes read; typed records need those readers and the serialized state to change together); `boot_res.c` power-on image (`load_sections`, `boot_res_power_on`, `boot_res_load_code`) is what `nat_boot_import` reads; the 8 early-test rows were not changed (reading `res_record_find_by_name` against the ROM found the same search, comparator and result as the code; the cause needs a run, which the Test phase does).

## Rest round 5, lane L17 (ss09: track 3, race 18, objects 4)

Branch `native/rest5-L17` from `0ee8b820`. Code phase: library (`make -C game/runtime lib`, 1,179 port objects), `make -C game lib` (113 objects), the runner link (`tools/playable/run --build-only`) and `-fsyntax-only` of the three harness sources pass; nothing was run.

Audit counts of the 25 files (tools/native/end_state_audit.py patterns, per-file): before addr 0, cpu 0, dispatch 2, image 0, macrocall 43, bridge 192; after addr 0, cpu 0, dispatch 1, image 0, macrocall 39, bridge 182.

What changed.
- `stat_race_end` frees the car model buffer through the typed `heap_free` (it carried a private copy of heap_find / heap_block_find / heap_free with `nat_map_n64`, `nb_put_u32` and a poison writer): 109 lines gone, the lock around it stays; `dc-direct` names heap_free and heap_poison.
- `car_effects_update`: the slot callback word (set only by car_scene_slots_init, car_trail_slot_init, car_anim_slot_init, car_part_slots_init, car_models_quads_create, car_slot_nodes_init and battle_hud_attach, so a closed set of 13 addresses) is looked up in a table of the native callbacks (`CarSlotFn`) and called with the slot pointer; no registry call, no `nat_map_n64`. A word outside the set is a fault.
- `race_teardown` calls `ghost_race_setup_port` (the function behind 0x800D510C) directly; the registry macros `ghost_race_setup` and `stat_race_update` are dropped from `rom_calls.h` (no user left). The stale `rom_calls.h` includes and `#undef` lines of 15 files are removed.
- `race_frame`: the second operand of `pp_voice_play_3d` (never read) is 0, not the address of `unk_801141B0`.
- `LevelObject.ctrl` is an `AnimCtl *` (`heap_types.spec`; the three generated rows of `types.h`, `native_layout.c`, `native_layout.tsv` edited by hand: a full `gen_native.py` run on this base renames `OSScTask` to `OSScTask_n`, so it is not run here); `anim_object_sound_update` reads `f10` / `f14` of it and its thunk makes the object (the import holds a token) under the same guard the function reads it under.
- Early test `race_car_reset_check` (recorded-case fault, 45 of 66): the function calls `race_road_next`, which reads `road_graph.branches` through the typed pointer; the thunk now makes the table object first (`nat_road_table`), as `pp_thunk_race_road_next` does. Not run.

Left, with the reason.
- `UpdateActiveObjects` (dispatch 1, macrocall 2 are declarations of RemoveBlit): the callback word of a Blit is written by `NewMultiBlit` from descriptor words of the ROM data, by `ui_box_create`, `fe10_ptpak` and `fe10_cardraw`, and its targets include 21 observed addresses of which six are front-end overlay callbacks that exist only as `static` functions with registry thunks in `game/frontend/fe10_*.c`: no closed set a table in this lane can name. It is solved where the word is stored (an id or a function pointer in `Blit.anim_func`, set by the hud and frontend lanes).
- The track data reads (`nt_get_*` of route_pts, road_graph.branches points, routes[].points, g_polys, g_verts, g_segs, g_polylists, the grid): the arrays are big-endian bytes of the image that `audio/road_data_load.c` points typed members at; a typed read needs the loader (L05, `NlRoad` / `NlRoutePt8`) to hand out host arrays. Files: respawn, race_car_reset_check, world_raycast, trk_road_tube, trk_scenery_cull (`scene_boxes` word).
- `rank_ids[].id` words (race_stats_commit, race_stats_commit_mode2, records_merge_player, GetHighScoreName, name_table_find_or_add, records_remove_owner, results_standings_text) and `nat_profile_owner_view(addr)` (race_state, modes, track, frontend): the member is an address-valued word of the 22-session state, shared by seven files of five lanes; it changes in one step with all of them.
- `replay.c` stream bytes (`nat_peek_u32` of `GhostHeader.offset`): the stream buffer is a payload of the pak ghost records (L03 / L04).
- Early test, perturbed only (out-of-domain index, the ROM writes or reads next to the array): `player_mode_set` and `player_state_set` (player < -1: the ROM stores at base + player, the native index check faults), `player_state_get`, `OverlapTarget`, `munge_gLink_data`, `race_all_finished_check`; a stray store next to a typed array is not representable. `race_record_begin` (recorded case, `nat_map_n64` 0x8013A71C = profile_bodies[0].rec): the cause is in how the harness state makes the ProfileBlock object; it needs a run.

## Rest round 5, lane L19 (branch `native/rest5-L19`, from `native/rest5-plan` 0ee8b820; physics and cars, code only, build only)

**Changed.**
- `movcoll_native.h`: `movcoll_item(i)` is the one reader of the moving-collision item table; `movcoll_disable_tag`, `movcoll_rotate` and `movcoll_translate` take their items from it and their faces / vertices from `coll_face` / `coll_vert` (`contact_native.h`), no longer building N64 addresses themselves (6 `nat_map_n64` and 6 `nat_obj_at` uses in the three files gone).
- `movcoll_translate`: the native body read `g_verts` as an array of decoded vertices, which holds only under the thunk's gather (a direct caller, `fe10_attract.c` or `anim_object_start.c`, passes a token); it now edits the `CollVert` records and the thunk only reads the offset vector. `rom_calls.h` is no longer included by `movcoll_rotate.c` and `movcoll_translate.c`; the unused `harness_*` words of `movcoll_rotate` are gone.
- `race_hud_t.blit_main` / `blit_standard` are `Blit *` (`heap_types.spec` `ptrfield`, generated files regenerated; `gen_native.py` on this base renames `OSScTask` to `OSScTask_n`, which was reverted by hand in the four generated files): `race_hud_and_hint_update` and `race_hud_release` (save, two sites) no longer map addresses.
- `wheel_surface_flags_update` indexes `cars[]` with bound 6 (was 9, past the 6 records of the array).
- `model_node_tree_create` passes a zero position to `venue_object_spawn_node` instead of NULL (the original passes address 0 there; the callee reads the position when the parent is -2).

**Left, with the reason.**
- The 30 `macrocall` hits are direct calls of typed C functions that share a name with a `rom_calls.h` macro (`mat3_copy`, `mat3_scale`, `coll_quad_find`, `trk_*`, `fPathInterp`, `road_graph_link_build`); none of those files includes `rom_calls.h`. They leave the audit when the integrator deletes the macros.
- `pp_thunk_*` / `pp_info_*` and the `nat_ptr` / `nat_obj_at` / `nat_ld_*` in thunks: integrator job (`left_items`).
- `contact_native.h` / `movcoll_native.h` element readers, `coll_native.c` gathers (grid, polygon lists, vertex index stream, segments, road header): the road block and the item / body tables are bytes in the image; typed arrays come from the producers (`road_tables_init` L05, `venue_placements_spawn` L08, `movcoll_restore_tag` L11), which are not in this lane.
- `effect_entity_pool_init` (six ROM texture-name strings), `race_hud_and_hint_update` `width()` (hint strings): ROM data with no native home; `skid_segment_update` handle (poly record address read by `skid_marks_fade`, L11) and colour address (caller `car_skids_update`, another lane).
- Early-test rows: `car_model_build` and `model_node_tree_create` were compared instruction by instruction with the ROM and match; the signal 11 is not found by reading (rerun in the Test phase). `surface_push_apply` likewise matches the ROM (constants checked in the dump). `car_mass_scale_calc`, `movcoll_body_set`, `impact_point_record`, `player_xform_table_clear` are perturbed inputs outside the tables (the ROM reads or writes the neighbours of the table, the native code faults by design, `nat_idx.h`).

**Measured** (`tools/native/end_state_audit.py` patterns over the 25 files of the lane): addr 0 / cpu 0 / dispatch 0 / image 0 before and after; bridge 219 -> 201; macrocall 30 -> 30; name 131 -> 130; lit 116 -> 116.

## Rest round 5, integration (branch `native/rest5`, from `0ee8b820`; the 24 lanes merged; code only, build only)

Merged in lane order L01 to L24 (branch names as pushed: `native/rest5-L02-spine-25`, `native/rest5-L16-ss08-hud-and-track`, ...). Conflicts:
- `plans/native-conversion.md`, `tools/native/heap_types.spec`: both sides kept (each lane appended its own block).
- Generated files (`game/native/types.h`, `native_layout.c`, `tools/native/native_layout.tsv`, `native_model.md`): taken from one side and regenerated from the merged spec (`gen_native.py`: 12874 roots, 3223 structs, 193233 members).
- `game/memory/dma_list_next.c`: L06's rule for a source word that names no cartridge address, with L05's `boot_res_pi_read_n64(rom, void *dst, len)`.
- `game/audio/sound_cmd_thread.c`, `game/boot/boot_gfx.c`, `game/hud/snd_listener_voice_pools_init.c`, `game/modes/playgame_state_change.c`, `game/audio/text_font_tables_refresh.c`: L13's typed sound lists (`NatList`, `owner_list` as a list pointer) replace the address-word list helpers of L02 / L01 / L16. `boot_gfx.c` links the event slots with `event_list_insert_before` of `nat_event.h`.
- `game/native/nat_profile_view.h`: L16 (`ProfileView`, `nat_profile_view_of`) and L20 (`nat_profile_owner_of`, checksum words written big-endian into the image) both added the header; one header holds both.
- `Rush2049-Mac/Sources/GameCoreBridge/gcb.c`: L01's typed `bh_sp(const struct OSScTask *)`; the task address word comes from `nat_bridge_sched_task_address` (gcb.c cannot include `native/types.h`: its global `clock` clashes with `<time.h>`).
- `game/runtime/Makefile`, `game/boot/test/oracle_stubs.c`, `tools/audio/boot/bootaudio.c`: L24's regcheck link; typed task and block pointers of L01 / L05.

Fixes the merge needed: `heap_types.spec` names the tire mark colour bytes `skid_mark_rgba` (0x80117438; L04 had renamed the 8-byte table `arr_80117434` to `pak_ports_scanned` for its first four bytes); `gen_native.py` no longer takes an `extern` declaration for a global the game defines (L24's `lzss_check.c` made `gLzssToggle` / `gLzssSrc` come out as `_n`); the os shims use the unrenamed `__osShutdown` / `__osRunningThread` (L01 deleted the libultra files that defined them).

`UpdateActiveObjects` runs a blit's callback through `blit_anim_run` (no registry call left there).

Removed because nothing calls it: 41 registry call macros of `rom_calls.h` (34 by `drop_dead_macros.py`, seven more after `event_free` took the `nat_event.h` helpers, the race hooks of `hand_adapters.c` called `pp_snd_play`, `pp_event_post`, `pp_time_to_digits` directly and `blit_native.h` dropped its `#undef` lines), 12 static helpers of headers in game/native, game/race, game/save, 14 frame-sync accessors of `nat_bridge`, `bv_empty`, `fe10_carfns2_pending`, `regcheck_boot_stub.c`, two stale `regcheck_allow.txt` lines.

Builds (`-j2`, `/tmp/native-rest5`): `make -C game/runtime lib` (1173 port objects, 97 hand objects, 19 shim objects), `make -C game lib`, `tools/playable/run --build-only`, `make -C game/runtime regcheck` (0 errors), `BUILD_ONLY=1 tools/native/core_tests.sh` (8 programs), `Rush2049-Mac/build.sh` (Swift app, `Build complete`), `tools/native/syncheck.sh` on all 1275 `.c` files that include `native/types.h` (0 errors). Boot: `tools/playable/run --fields 900`: state 0x40000000 (the title) at field 206, `stubs=0`, 440 frames, exit 0.

Audit (`python3 tools/native/end_state_audit.py .`, after this integration):

```
class               addr       cpu  dispatch    bridge       lit      name      goto     image macrocall
prod                 173         0        13      8630      4189      4976         8        82        81   files: addr=9 dispatch=6 bridge=919 lit=1016 name=639 goto=5 image=22 macrocall=33
header               191         0        21       329      1017      1994         0        48        12   files: addr=6 dispatch=3 bridge=47 lit=58 name=26 image=11 macrocall=2
generated              0         0         0         1     12872   1698860         0         0         0   files: bridge=1 lit=1 name=2
runtime-other          0         0         0        44        15         0         0         0         2   files: bridge=1 lit=1 macrocall=1
other                  0         0         0         5        32        21        22         0        12   files: bridge=3 lit=6 name=7 goto=1 macrocall=4
test               10118     72220      2698      1493     10703      8486      4626       266         6   files: addr=57 cpu=44 dispatch=14 bridge=34 lit=59 name=14 goto=6 image=58 macrocall=2
```

Outside the test class the address view is still there, so the result is not 0. Per file (addr / dispatch / image hits of prod and headers; each is the thing itself, not a caller of it):
- `core/core.c`, `core/core.h`, `core/pi_map.c` (addr 60, image 39): the emulated RDRAM, `gc_mem_ops` and the cartridge map. `pp_ld_*` / `pp_st_*` in `runtime/pp_rt.h` (addr 92) route to them, and `runtime/state.h`, `runtime/records.h` (addr 72) are the typed address macros built on them. Callers left: `runtime/shims/shims.c` (71: the pp_shim_* entries of libc / libultra functions served through the registry), `runtime/pp_registry.c` (addr 8, image 16, dispatch 8: the registry itself), `boot/boot_res.c` (addr 7, image 4: `load_sections` / `boot_res_power_on` / `boot_res_load_code` fill the memory image that `nat_boot_import` reads), `native/nat_res_fill.c` (2: `nat_mem_write` of a resource into a block that is still addressed by its N64 word), `frontend/fe10_menudraw.c` and `frontend/fe10_carfns1.c` (1 each: `NAT_FRAME_ADDR` of a registry thunk reads its argument from the caller's emulated frame).
- `native/native_ser.c`, `native/nat.h` (addr 48, image 30): the composer of the N64 image from the native state (`nat_compose`, `nat_mem_*`, `nat_residue`) that the diffcheck harness and the G-ram adapter read, and the `gc_mem_ops` view that the callers above need. They go when the last of those callers does.
- dispatch (13 prod, 21 header): `ui_frame_draw.c` (`pp_call_v(e->tex, ...)`: the HUD callback slot holds a ROM function address of the front end overlay: `Blit.info` / `anim_func` / `BlitDescriptor.animfunc` and the overlay data tables hold u32 words), `hud/NewMultiBlit.c` (`blit_anim_run` fallback for the callbacks that are static thunks in the front end and battle files), `boot/boot_overlay.c` (the overlay wrapper), `runtime/pp_registry.c`, `runtime/pp_fallback_stub.c`, `runtime/shims/pp_shim_fallback.c`, and in `runtime/rom_calls.h` / `pp_rt.h` the declarations of the call functions and the six wrappers that only test programs use (`rom_memset`, `rom_sprintf`, `rom_sinf`, `rom_sqrtf`, `vec3_length`, `mat3_copy`) plus three that `road_data_load.c` and `race_load.c` still reach through arguments the thunk gathers from the native state (`road_graph_link_build`, `track_bounds_compute`, `track_point_list_advance`: their typed functions take the road tables and point lists that those loaders do not hold as typed members yet).
- cpu 0.
- The thunks (`pp_thunk_*` / `pp_info_*`, bridge 8630) are what the diffcheck harness links by symbol and what the registry serves; removing them removes the harness' entry points, so they go after the Test phase.

## Rest round 6, plan (branch `native/rest6-plan`, from `native/rest5` daae55d8; code only, nothing run)

`python3 tools/native/rest6_plan.py --doc` (from `rest5_plan.py`, `rest4_plan.py`, `rest3_plan.py`; writes `tools/native/rest6_plan.json`) measured the tree exactly as `native/rest5` leaves it. The generated files and `heap_types.spec` are unchanged by it.

**Audit** (`end_state_audit.py`):

```
class               addr       cpu  dispatch    bridge       lit      name      goto     image macrocall
prod                 173         0        13      8630      4189      4976         8        82        81   files: addr=9 dispatch=6 bridge=919 lit=1016 name=639 goto=5 image=22 macrocall=33
header               191         0        19       322      1013      1994         0        48        10   files: addr=6 dispatch=3 bridge=47 lit=58 name=26 image=11 macrocall=2
generated              0         0         0         1     12872   1698860         0         0         0   files: bridge=1 lit=1 name=2
runtime-other          0         0         0        44        15         0         0         0         2   files: bridge=1 lit=1 macrocall=1
other                  0         0         0         5        32        21        22         0        12   files: bridge=3 lit=6 name=7 goto=1 macrocall=4
test               10118     72220      2698      1493     10703      8486      4626       266         6   files: addr=57 cpu=44 dispatch=14 bridge=34 lit=59 name=14 goto=6 image=58 macrocall=2
```

Outside the test class: addr 364, cpu 0, dispatch 32, image 130 in 44 files (`hits.by_file` has each by file and function). Files that lanes own (function addr/dispatch/image):

- `game/audio/musyx/musyx_native.h` (L10): mxr_ptr 0/0/1
- `game/boot/boot_os.c` (L02): #define STACK_REGION_BASE 0/0/1; boot_os_stack_high_water 0/0/1
- `game/boot/boot_overlay.c` (L01): ovl_thunk 0/1/0
- `game/boot/boot_res.c` (L07): (file scope) 0/0/2; put_res_boot 3/0/0; load_sections 1/0/0; boot_res_power_on 1/0/2; boot_res_load_code 2/0/0
- `game/frontend/fe10_carfns1.c` (L05): t_ff04 1/0/0
- `game/frontend/fe10_menudraw.c` (L03): t_name 1/0/0
- `game/frontend/ui_frame_draw.c` (L01): sprites_draw 0/1/0
- `game/hud/NewMultiBlit.c` (L01): blit_anim_run 0/1/0
- `game/native/nat_res_fill.c` (L08): nat_res_fill 1/0/0; nat_res_write 1/0/0
- `game/objects/anim_path_reset.c` (L11): (file scope) 0/0/1

The other 34 files (addr 353, dispatch 29, image 122) are the address view, the registry and the thunk machinery themselves and belong to the integrator, which deletes them after the lanes and the Test phase: `core/core.c`, `core/core.h`, `core/pi_map.c`, `native/nat.h`, `native/nat_bridge.c`, `native/nat_buf.h`, `native/nat_links.h`, `native/nat_stage.h`, `native/nat_thunk.h`, `native/nat_thunk_b6.h`, `native/native_ser.c`, `runtime/hand_adapters.c`, `runtime/pp_fallback_stub.c`, `runtime/pp_registry.c`, `runtime/pp_rt.h`, `runtime/records.h`, `runtime/rom_calls.h`, `runtime/shims/pp_shim_fallback.c`, `runtime/shims/pp_shims.h`, `runtime/shims/shims.c`, `runtime/state.h`, `runtime/shims/gen/*.c` (13 files).

**ROM / overlay functions with no C definition anywhere in game/** (`rom.no_c_definition`): 0 that game code reaches. The wider inventory of live functions with no function of their name has 49 entries (c-operator 4, native-platform 44, tail-inside-parent 1), 0 of them reached by anything; none needs C: No function that game code reaches lacks C (count 0), so the split rule of at most 10 functions per lane has nothing to split. Of the 49 live ROM functions with no function of their name, none is reached by any call, address, registry entry or observed session edge. 4 are libgcc routines (__floatundisf, __udivdi3, __ashldi3, __muldi3): the C operator is the native form (design_decisions.tsv rows). 44 are libultra internals that the native platform replaces as a whole (design_decisions.tsv rows with decision `platform`, owner decision: hardware-only libultra pieces become platform equivalents): thread queues and dispatch (nat_platform.c), TLB, CP0 and interrupt-mask registers (nat_hw.c osSetIntMask, no CPU registers), the PI / SP / DP / AI / SI device routines (nat_hw.c, nat_platform.c, boot_os.c: DMA served at once, no device registers), the VI contexts (nat_hw.c); rest5 deleted their typed C of game/libultra on KThread / KCpu / NatHwReg because nothing called it, and no second implementation of a ROM routine is kept. 1 (highscore_entry_anim 0x80104A58) is the tail of highscore_name_entry_draw (0x80104704) whose instructions are inside that function in fe10_ptend.c. The wheel special-surface block of entity_update (0x800C6AA0, a loud STUB in the host mirror tools/track/mirror/track_collision.c) is written in C in game/physics/pa_wheel_force.c; the Test phase verifies it against 0x800C6F20..0x800C7018. The functions whose only C is registry glue (`only_c_in_removed_glue`, 68) and the reached addresses whose C has another name (`reached_unserved_addresses.renamed`, 29) are not missing: they are tasks of the lane of their file (`glue_functions`).

Of the 334 addresses that game code reaches and no registration serves, 305 have a function of the ROM name, 29 have their C under another name (boot spine, VI manager, SI / timer routines), 0 have none. 68 functions have only registry glue as C (`rom.only_c_in_removed_glue`): the lane of their file writes the end-state definition under the ROM name (`lanes[].glue_functions`).

**Callees with an N64-address interface** (`iface`): 38 callees outside the address view (0 are contracts), 94 primitives inside it. **Address words in real code** (`address_view_users`): 557 uses in 199 files outside a registry thunk (`nat_map_n64` 229, `nat_map_host` 141, `nat_obj_at` 80, `nat_ptr*` 36); 566 more inside the registry thunks of 852 files. **Registry call sites**: 9 macros defined, 96 sites, 0 literal sites, 4 callees.

**Member families** (`member_families`: u32 address-word members that become typed pointers or function pointers, edited by one lane across files): sound (owner L09, 13 files); rank_ids (owner L12, 8 files); blit (owner L01, 18 files).

**Early test pass** (`tools/native/early_test.json`, branch `native/early-test`, pass on `fb8e0cac`): failing functions mapped to files by ROM address: callee-replay 254, callseq 75, fault 37, link 45, music 3, nocases 272, nosource 11, overrun 4, perturbed 128, value 14. Files of the categories fault, value, overrun, music and perturbed (190 fix rows) are lane files and each lane lists its rows (`lanes[].early_test_fixes`); the callee-replay, link, no-source and call-sequence failures were the harness work of rest5 and are the Test phase's to re-triage (`early_test.recheck_after_harness`).

**Lanes** (24 of at most 24; no lane over 25 files or 150 audit hits (addr + cpu + dispatch + image)):

| lane | key | content | files | hits | macrocall | iface | address words | early fixes | glue functions |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|
| L01 | fnptr | function-pointer members: the callbacks held as ROM address words (Blit.anim_func and the procedural-blit function of Blit.info, the sprite callback o | 24 | 3 | 2 | 2 | 35 | 2 | 3 |
| L02 | kernel | kernel: threads, message queues, timers, scheduler and the PI / SP / VI devices as native platform code (nat_platform, typed handles) and the converte | 17 | 2 | 0 | 2 | 10 | 1 | 8 |
| L03 | feports | front-end ports of game/boot (boot_frontend, boot_menu, boot_mode, boot_players: fe_menu_*, fe_players_*, fe_mode_*, fe_startup_*, fe_after_title_*, f | 5 | 1 | 2 | 0 | 6 | 0 | 28 |
| L04 | spine | boot spine: main, idle / game / render / loader thread entries, game_init, the ROM-address callbacks and frame callbacks, and the converted units that | 16 | 0 | 3 | 5 | 31 | 1 | 25 |
| L05 | paka | Controller Pak / SI / PIF path as native platform code (boot_libultra, boot_pfs_rom, boot_pfs, boot_pak), the pak callers, the rumble and pak system t | 23 | 1 | 2 | 3 | 64 | 2 | 0 |
| L06 | pakb | Controller Pak / SI / PIF path as native platform code (boot_libultra, boot_pfs_rom, boot_pfs, boot_pak), the pak callers, the rumble and pak system t | 22 | 0 | 0 | 0 | 37 | 10 | 0 |
| L07 | resourcesa | resource parsing (race_load, boot_res, res_slot_fixup, res_chunks_init) onto game/native/loaders with typed records (part 1 of 2) | 13 | 11 | 4 | 3 | 29 | 4 | 0 |
| L08 | resourcesb | resource parsing (race_load, boot_res, res_slot_fixup, res_chunks_init) onto game/native/loaders with typed records (part 2 of 2) | 12 | 2 | 1 | 3 | 37 | 4 | 0 |
| L09 | music302 | the field-302 audio chain: music_start / pp_sndSeqPlayEx N64-address-vs-host-pointer bug, hw_sample_cache_resolve 4-entry overrun, the PI DMA of the s | 25 | 0 | 0 | 0 | 6 | 21 | 0 |
| L10 | image | memory-image readers: display-list reader, mixer, Mac bridge (gcb.c and the Swift files) | 25 | 1 | 0 | 0 | 9 | 1 | 0 |
| L11 | crash | first-race crash: the NaN in the AnimObj matrix that scene_mtx_instance reads (find the writer, fix the cause); the unsafe LevelObject cast of the bat | 23 | 1 | 8 | 4 | 50 | 4 | 0 |
| L12 | ss01 | subsystem lane: registry call sites, address words and early-test failures of frontend (25) | 25 | 0 | 10 | 0 | 24 | 10 | 0 |
| L13 | ss02 | subsystem lane: registry call sites, address words and early-test failures of frontend (1), audio (24) | 25 | 0 | 0 | 1 | 16 | 11 | 0 |
| L14 | ss03 | subsystem lane: registry call sites, address words and early-test failures of audio (25) | 25 | 0 | 0 | 0 | 7 | 20 | 0 |
| L15 | ss04 | subsystem lane: registry call sites, address words and early-test failures of audio (10), render (15) | 25 | 0 | 6 | 0 | 22 | 13 | 0 |
| L16 | ss05 | subsystem lane: registry call sites, address words and early-test failures of render (11), camera (13), hud (1) | 25 | 0 | 0 | 3 | 21 | 21 | 0 |
| L17 | ss06 | subsystem lane: registry call sites, address words and early-test failures of hud (11), track (13), race (1) | 25 | 0 | 10 | 0 | 15 | 12 | 0 |
| L18 | ss07 | subsystem lane: registry call sites, address words and early-test failures of race (12), objects (13) | 25 | 0 | 11 | 0 | 19 | 13 | 0 |
| L19 | ss08 | subsystem lane: registry call sites, address words and early-test failures of objects (5), physics (20) | 25 | 0 | 18 | 0 | 20 | 11 | 0 |
| L20 | ss09 | subsystem lane: registry call sites, address words and early-test failures of cars (7), ai (3), input (5), modes (9), unlocks (1) | 25 | 0 | 4 | 0 | 9 | 17 | 0 |
| L21 | ss10 | subsystem lane: registry call sites, address words and early-test failures of memory (13), native (12) | 25 | 0 | 0 | 10 | 69 | 8 | 0 |
| L22 | ss11 | subsystem lane: registry call sites, address words and early-test failures of native (4), inflate (2), save (1), math (3), libc (1), boot (1), battle  | 16 | 0 | 13 | 2 | 21 | 4 | 0 |
| L23 | harness | diffcheck harness: the rest5 harness (callees run for real through trampolines, link needs from the undefined symbols, reference tree) and the native/ | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| L24 | gates | gates: build-only mode for the 19 run_all suites and their build / link failures, the tools that call the removed gcb bridge API, oracle program wirin | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

The integrator (not a lane) runs last: it deletes the address view, the registry, the thunks and `core/os_shim.c` after the Test phase (`integrator.job`; `integrator.files` has its files with their hits: addr 353, dispatch 29, image 122).

## Rest round 6, lane L09 music302 (branch `native/rest6-L09`, from `8c46e8a5`; the field-302 audio chain, the sound member family; code only, build only)

**Member family `sound`** (this lane owned it): `snd_sources.table`, `snd_priority_tree.nodes`, `events.pool`, `voice_req.pool` and the head / tail words of `voice_req_free_list` are typed pointers (`ptrfield` lines of `heap_types.spec`; `snd_voices.table` and the active list already were). The two event lists are one record, `EventList` (spec struct, globals `event_free_list` and `event_list` at the list headers: flag bytes, count, head, tail), so `nat_event.h` lost its word helpers (`event_node_at`, `event_list_insert_before`, `event_list_remove`) and the event and voice request code calls the game's list routines (`pp_list_insert_before`, `pp_list_remove`) on `(NatList *)&list`; `voice_request_post.c` lost its own copy of the list code (`voice_req_node_at` and the `which` switch are gone). Member lines edited in files of other lanes: `boot/boot_gfx.c`, `audio/sound_cmd_thread.c`, `audio/sound_emitter_schedule.c`, `audio/sound_frame_update.c`, `audio/voice_manager_shutdown.c`, `audio/voices_init.c`, `audio/voices_shutdown.c`, `native/nat_snd.h`, `native/nat_voice.h` (new accessors `voice_slot_any`, `voice_req_pool_node`), `memory/event_post.c`, `memory/event_alloc.c`, `objects/event_free.c`.

**PI DMA of the sample directory word.** `dma_list_next.c` reads the request's source word as a `SampleSource` (`nl_sample_source_from_word(&nl_sample_bank, src)`): a bank offset is served at the bank's cartridge base plus the offset, any other word (0x100, the codebook of sample 0, whose directory word never received the bank's base) names no byte of the bank, no device answers and the destination is zero-filled; no cartridge-range test of the top nibble and no fatal on a range outside the manifest. `nl_samplebank.c` and `nl_samplebank_global.c` are in `NATIVE_DEPS` / `NATIVE_LIB_DEPS` of `game/runtime/Makefile` (they were in no build list: `hwInitSamplePlayback.c` and this unit reference `nl_sample_bank`).

**Field 302.** `music_start.c`, `sndSeqPlayEx.c`, `seqPlaySong.c`, `seqStartPlay.c` were re-read against the original port (`main`) and each other: the stream and options are typed (`const u8 *`, `const SequenceOptions *`) in all four, the group, program and bank offsets, the 64 track streams, the master stream and the program map match the original word for word; the resource data words still reach them through `mxr_ptr` (L10 owns the reader). `hw_sample_cache_resolve.c` keeps the ROM frame's overlapping piece tables (a sixth piece is the ROM's overwrite of its own result pointer and is a fault).

**Readable names.** Spec globals replace the state map's placeholders: `pi_requests`, `pi_request_count`, `dcache_hint_counter`, `codebook_nodes / buffers / cache_handle / active / free`, `sample_cache_buffers / lines / oldest / newest / free`, `pi_list` (`PiList`), `dma_work_size`, `sample_cache_lines_per_voice`, the dma and sfd scale constants, `audio_configuration` (`AudioConfiguration`), `audio_text`, `music_state` (`MusicState`), `sample_bank_rom_offset`, `audio_groups_data`, `audio_records_data`, `music_disabled`, `music_song_data`, `voice_handle_state` (`VoiceHandleState`), `priority_tree` (`SndPriorityTree`), `voice_priority_links` (`VoicePriorityLink`), `synth_global_variables`, `track_volume_scale`; record fields `buffer` (cache line, codebook node) and `previous` (codebook node) in `rec_fields_rr.tsv`; aliases `VoiceReq`, `VoiceSlot`, `SndPriorityNode`, `CodebookNode`, `SampleCacheLine`.

**Audit counts** (`end_state_audit.py` patterns, the 25 files of the lane, before to after): addr 0 to 0, cpu 0 to 0, dispatch 0 to 0, image 0 to 0, macrocall 0 to 0, bridge 6 to 2, lit 47 to 0, name 157 to 9. Over the 58 game files the lane touched: bridge 124 to 105, lit 117 to 68, name 441 to 185.

**Not done in this lane**, with the reason: (1) `dma_list_next.c` still resolves the PI request's destination (`nat_map_host(request->dst)`, 2 bridge hits): the destination is a codebook node buffer or a sample cache line buffer, which the mixer's commands (AudioPieces.ram, the SFD blocks, L10) name by address word. (2) `priority_tree.cmp` is still the ROM address word 0x8009539C that `bg_gfx_init` stores: a typed function-pointer member needs the function-pointer member kind of the spec (L01). (3) `music_start.c` and `audio_init.c` pass the resource data through `mxr_ptr` (`nat_residue`): the resource slots hand out no typed byte run yet (L10). (4) hwIRQEnterCritical / hwIRQLeaveCritical: the engine lock is the platform queue `hw_lock_queue`; the early-test rows compare the old queue words of the image, which no native state holds: the Test phase maps them. (5) `hw_sample_cache_take_line`, `hw_codebook_fetch` with every node busy: the original stores through address 0 (stray writes at 0x80000004 .. 0x80000180 in the perturbed variants), native dereferences NULL; no recorded case reaches it. (6) Placeholder names left in the lane files: `snd_engine_8004FA18` (12 files outside the lane), `arr_8005043D`, `unk_8004F804`, `lfo_vj_period_16C`, `unk_801526D8` with its member `unk_0` (shared with race_load.c): 9 hits.

## Cleanup step 1: names (branch `native/clean-names`, from `native/clean-prune` `f3252168`, the six lanes `native/clean-namelane-1..6` merged; code only, build only)

The placeholder names of `game/native/types.h` (an address, an allocation size or an offset in the name) are replaced by real names, centrally. `tools/native/names/README.md` describes the pipeline.

- **One table.** `tools/native/names_merge.py` merges the six lane files and `names/extra.tsv` (names for the model-only placeholders no lane had) with `names/decisions.tsv` (the collisions) into
  `names/rename.tsv`, the only table `gen_native.py` reads. `apply_names` runs after the model is built and before the prune pass, renames members, struct types (`NAT_SID_<type>` with them) and globals, renames the
  struct `<old>_t` of a renamed global `<new>_t`, merges a second block over the same record (`arr_80150F88` into `rank_weights`, `arr_80151410` into `stunt_stats`, `arr_801543D8` into `circuit_schedule`) and a type of identical layout
  (`cmd_t` into `MacroCommand`), and refuses a name that is a macro, a C or game identifier, or a second use of a name in its struct. `names/applied.tsv` lists what every old name is now. `placeholder_names.py` calls `heap_` and `arr_` placeholders only in their address forms
  (`heap_lock_created`, `heap_len` are real names); the prune pass finds a name under the name it has now and under the one it had before.
- **Sources.** `tools/native/names_rewrite.py` renames every use by the libclang use table of `placeholder_refs.py` (file, line, column, declaration): 4,977 identifiers in 650 files (members 2,540, globals 2,067, types 350, struct ids 20; a member is renamed
  by its struct, never by its spelling); the 118 uses inside macros were renamed in the 50 macro bodies; 16 typedef / define lines that already gave a type or global the new name were removed (`typedef heap_800992AC_5440 SndNode;`, `#define current_player unk_801543D4`) and the other spellings of the same thing
  (`SndEventSlot`, `SndSource`, `paint_colours`, `player_text_colours`) became the new name; the comments of 262 files follow (`<old global>[i].<old member>` too).
- **Collisions** (names/decisions.tsv, 11 rows): 11 old names were proposed by two lanes, 4 of them with the same new name (taken once), 7 with two different names (the better-evidenced one stays: `countdown_color`, `audio_options_row_data`, `shadow_color_r/g/b/rg`, `respawn_pos_y`); names that would be used twice: `fov` / `fov_bits` (the float and
  the u32 view of one word), `VenueSceneBlock` (lane 6 wanted `AnimScene`, but the 1,194,272-byte block is not a 36-byte element), `explosion_node` (a trailing `_0` equal to the member's own offset reads as a placeholder). The three second blocks and `cmd_t` merged.
- **Measured.** Names of `types.h` that are placeholders (placeholder_names.py), before to after: globals 517 to 0, struct types 205 to 0, members 321 to 0 (`naming_worklist.tsv`: 858 names used by code, all covered by a lane, to 0). The table holds 917 renames: globals 517
  (behavior 457, neutral 38, rushtherock 11, state_map 5, zlib 6), members 324 (behavior 206, rushtherock 99, neutral 12, alias 7), struct types 76 (behavior 35, neutral 32, alias 9) and 130 struct types derived as `<new>_t` from their global; 206 `NAT_SID_` follow their types. Left neutral (82 table rows) with the reason in the evidence column:
  the 32 `HeapRecord<size>` types (a heap block whose role the code does not show; the allocation site address is gone from the name), 13 kernel thread / queue records (`thread_record_k` x6, `queue_record_k` x7: which of the boot threads and queues they are does not show in the code that names the native state; `game_thread_record`, `sound_cmd_thread_record`, `audio_thread_record`, `dma_thread_record`,
  `decompress_lock_queue`, `loader_idle_queue` are named from the code and the reference), constants and overlay words, `word0` / `word1` of the viewport slots (one meaning does not cover all slots).
- **Functions and file-local names that carried an address.** `fe_cir_str_908 / 988 / a28 / ae0` are `fe_cir_points_text`, `fe_cir_standing_text`, `fe_cir_races_left_text`, `fe_cir_race_number_text` (every table of `tools/` that spells them follows); the 39 file-local adapters and entries of `fe10_carfns1.c`, `fe10_ptcir.c`, `fe10_ptend.c`,
  `fe10_ptrum.c` (`t_0498`, `e_800B438C`, `c_B908` ...) are named by the function they register; `unk_8015978C` is `bbox_vertex_596_high_byte`; `NAT_OH_ROM_8010D3C0 / 8010C7F4` are `NAT_OH_BATTLE_PICKUP_HANDLER` / `NAT_OH_BATTLE_MINE_TRIGGER`. The functions of `game/frontend/test/mirror` keep their ROM address names: they are the reference translation the frontend tests compare against.
- **Builds** (`-j2`, build dirs under /tmp, deleted afterwards): the `game` library, the `game/runtime` library, the headless runner link (`tools/playable/run --build-only`), the Mac app (`Rush2049-Mac/build.sh`), `-fsyntax-only` of `tools/native/harness/dc_main.c`, `state_native.c`, `state_identity.c`; the libclang parse of all 1,492 `.c` files of `game/` and `tools/` (`placeholder_refs.py`) reports the same 10 files as before (the emulator plugin headers and one `rom_modff` declaration), none of them touching `types.h`. No diffcheck, mutation, G-ram, `run_all.sh` or playthrough run.

## Cleanup step 3: integration (branch `native/clean`, from `native/clean-names` `9873a4e2`, `native/clean-1..9` merged; code only, build only)

- **Merge.** The nine lanes merged in order. Conflicts were the registries (`game/runtime/registry_prod.c` and the six oracle registries under `game/tests`: every lane deleted the rows of its own functions, the deletions are
  independent, so the resolution takes the union of the deletions), `game/runtime/Makefile`, `hand_discovered.c` and `hand_adapters.c` (the adapter lists of lanes 5, 7 and 9: only `audio` and `render` remain as hand
  adapters; `physai`, `battle`, `race`, `raceframe`, `snapfree`, `load10` and `crash10` are gone, `crash.mk` / `fe10.mk` / `playthru.mk` hold the source lists of the former adapters), `render_adapters.c` (header text). `registry_prod.c`
  keeps one row (`mat3_copy`): the other three rows of lane 9 named functions whose thunks lanes 6 and 8 had removed, so they would not link.
- **Anchors removed.** `frontend/fe10_adapters.c` and `playthru_adapters.c` returned empty tables; deleted.
- **Diffcheck directives** (`dc-keep`, `dc-const`, `dc-vary`, `dc-inline`, `dc-direct`, `dc-park`: 141 lines in 130 files, 529 address literals) moved to `tools/native/dc_headers.tsv`; `dc.py` (`header_directives`), `integrate/tg.py`
  and `integrate/tg_entries.py` read them there. The reference tree keeps its own header lines and is read as before.
- **Names.** 253 placeholder-name hits outside the exceptions to 0: the globals `records_scale/snap/confirm/page/setup_done/entered`, `options_cursor`, `synth_frame_ticks`, `paint_colors_rgba5551`, `results_loop_blit`,
  `inflate_pool_base`, `route_search_start_distance`, `respawn_far_distance`, `ply_scene_node_id_a/b/c`; the functions `record_top_flag_set` and `synth_mcmd_set_flag_bit18` (files renamed with them); the constants `REPZ_RUN_LONG`,
  `HUFT_OVERSUBSCRIBED`, `NODE_FADE_OUT`, `LAP_FACE_FORMAT`, `NAT_FLOAT32/64`; the loader members `spare` / `anim_record`; the old member names that comments still used now name the members.
  `state_change_preprocess.c` had private decompiler-style copies of the slot lookup and `res_ensure_active` and read the game state through `state.h`; it uses the shared functions and the native `gstate`.
- **Comments.** Function origin comments are `ROM: 0x...` lines; addresses are out of the text of the comments (the lit hits that are not code: 329 to 0); the `/* N64 +0x.. */` member comments of `types.h` and
  `ptr_placeholders.h` are no longer generated (`gen_native.py`, `pointer_typing.py`). Bit-31 flags are written `(1u << 31)` (`RaceStateMachine_Update.c` tests bit 22 / 21 directly).
- **Rows of removed functions.** `road_node_section_find` (dead, lane 5) is out of `schedule.tsv`, `converted.tsv` and `manifest.tsv`; `skid_segment_update` is `skid_segment_start` there.
- `end_state_audit.py` finds the sources of a runtime include list by the `include` lines of `game/runtime/Makefile`, not by the `_adapters.mk` name.
