# Native design

How the C in `game/` holds the game's state and runs it, and how that is checked. The game is ordinary
native C: its data is in typed globals and structs, its heaps hold typed records, pointers are C pointers,
and the operating system underneath is a native platform layer. What it keeps from the original is the
layout and the behaviour: every record keeps the original's offsets and sizes in a layout table, every heap
block lands where the original's lands, and the threads hand over in libultra's order.

For the resource formats and what each loader builds see resource-loaders.md. For the naming, readability
and N64-portability rules the code follows see code-conventions.md. For the boot, the threads and the
libultra behaviours the game relies on see boot-and-threads.md.

## The native state

The state is what `game/native/types.h` declares:

- A **root** is one global state block: a scalar, an array of scalars, a struct or an array of structs
  (`Car cars[6]`, `f32 race_clock`). It has the name of its block.
- A **struct** is named after its record type (`Car`, `CarData`, `Heap`, `Block`) or `<block>_t`. Its members
  are in the original's offset order with natural alignment. Bytes no code reads or writes are not state and
  have no named member; where they sit between members they are one `u8 _pad_0x<offset>[n]` member per run.
- A member is a scalar (`s8 u8 s16 u16 s32 u32 s64 u64 f32 f64`), an array, a typed pointer (`T *`), a
  function pointer of a named type (`BlitFn`, `CarSlotFn`, ...) or an untyped byte run.
- The same bytes read with two meanings are an anonymous union: the first member is the one the codec fills
  and writes back. A narrower view of a wider word sits inside it at the offset that gives the same value
  (see "Byte order" in code-conventions.md for what that assumes).
- **One home per byte.** Every byte of the original's memory that the game uses has exactly one native home:
  one member of one root, one record over a heap payload, or one byte of a loader's run.

The native struct is not the original's record byte for byte (a pointer is 8 bytes on a 64-bit host, the
pads are only where code needs them). The original's side of every member is in the layout table:
`tools/native/native_layout.tsv` in text and `game/native/native_layout.c` as the tables the code reads. Each
row has the member's offset in the original (`n64_off`), its offset in the native struct (`native_off`), its
width, count, element stride in the original (`es`), byte order and kind. `tools/native/native_model.md`
gives the counts (roots, struct types, members, pointer members, unions, pads) and lists what is not in the
model.

### The model generator

The model is generated, never written by hand. `tools/native/gen_native.py` reads:

| input | what it gives |
|---|---|
| `tools/refactor/state_map.tsv`, `tools/refactor/data/address_inventory.tsv` | every field the code touches: address, size, type, the array it belongs to |
| `tools/refactor/data/arrays.tsv`, `array_real_counts.tsv` | the curated arrays: base, stride, element type, real count (cars are 6) |
| `tools/refactor/names/rec_fields.tsv`, `tools/refactor/data/record_struct_map.tsv`, `record_layouts.tsv`, `pointer_fields.tsv` | record field names, which record lives where, which words are pointers and to what |
| `tools/refactor/data/access_trace.tsv.gz` | every address the code touched in the recorded sessions, so no used byte is left out |
| `tools/native/heap_types.spec` | everything no table has, by hand: the heap's own `Heap` and `Block`, heap record types, pointer and function-pointer members, nested record arrays, callbacks, and every later decision about the model (its header lists the directives) |
| `tools/native/names/rename.tsv` | the real names, applied before the prune pass (`tools/native/names/README.md`) |
| `tools/native/prune_used.tsv`, `prune_keep.tsv` | which member and global names code uses; the rest collapse into pads |

and writes `game/native/types.h`, `game/native/native_layout.c`, `game/native/layout_callbacks.c` and
`layout_callbacks.h`, `tools/native/native_layout.tsv`, `tools/native/native_raw.tsv` and
`tools/native/native_model.md`. Two more generated files sit next to them: `game/native/ptr_placeholders.h`
(`tools/native/pointer_typing.py`) and `game/native/shape_check.c` (`tools/native/shape_check.py`, one
`_Static_assert` per member of a sub-record that code reaches through an interior pointer).

Every generated file says so in its first line. To change the model, change an input (usually a line of
`heap_types.spec`, a name in `tools/native/names/`, or a row of `prune_keep.tsv` when new code needs a member
that was padded) and regenerate:

```sh
python3 tools/native/gen_native.py            # regenerate
python3 tools/native/gen_native.py --check    # exit 0 iff the committed files are what the inputs give
python3 tools/native/prune_check.py           # the prune pass changed names only: every byte keeps one home
```

`native_layout.c` also holds `_Static_assert`s on the native size and every member offset of every struct, so
a hand edit of `types.h` that moves a member does not build.

## Heap records

The game's heaps are first-fit block allocators with a 32-byte header in front of every payload
(`game/memory/heap_*.c`; the native side is `game/native/heap.h`, `heap.c`).

- **The arena.** A heap's bytes, from its origin to its end in the original's memory, are one host byte
  array in the original's (big-endian) byte order. A block is named by its position, the offset of its header
  from the heap's origin. The allocator works on positions in the original's first-fit order with the
  original's sizes, so every block lands where the original's does and the free space is the same.
- **Headers.** `Heap` and `Block` are host records with typed `next`, `prev`, `first`, `last` pointers. Their
  bytes are also written into the arena after every heap operation (`heap_sync`), so a read that runs past a
  payload into the next header sees what the original's does.
- **Payloads.** A payload is arena bytes. It is never cleared, so a new allocation sees what the place held,
  including the poison word `heap_free` writes, and a pointer into a freed payload keeps naming those bytes.
- **Records over payloads.** The game allocates typed records (`heap_alloc_records`, `heap_alloc_table`,
  `heap_block_record`, `heap_handle_record`). They are host structs on the heap's record list, made from the
  payload's bytes or zeroed, and they end when the payload is released. `records_decode` and
  `records_encode` (`game/native/records.c`) move a record between its host struct and the arena bytes.
- **Views.** Where the original reads the same bytes as records of two types (a level object read as an
  `AnimObj` by one caller and as its category record by another), `heap_view` gives the record of the asked
  type at the place. One view of a byte is active; asking for another writes the active one into the arena,
  makes it dormant (its host stays valid) and reads the new one from the bytes.
- **Handles.** A handle is a pointer to a `HandleSlot`; the block the handle allocated has the slot as its
  owner, and `heap_compact` and `heap_block_relocate` point the slot at the moved payload.
- **Addresses as values.** The original's address of a place (`heap_payload_origin`: origin plus position,
  plus the member's offset) is only a value, for the words the original stores in its data (relocated
  resource words, record keys). No game code names a heap place by an address.

Free hooks (`heap_free_hook_add`) let objects made from a block's bytes, such as the font metrics and the
loader objects of a resource slot, go when the block is freed.

## Pointers, tokens and callbacks

A field or local that holds an address is a typed pointer, an index or a handle, never an integer. When a
pointer word in arena bytes is decoded, it resolves from typed origins only: a record over a payload, an
arena byte, a root of the layout table, a loader's run, or a named object of the GPU boundary. A word that
names no place becomes a **token** (`records.c`): a pointer that keeps the word and is never dereferenced,
so the word round-trips exactly. The word 0xFFFFFFFF is `PTR_NONE` (`layout.h`). A member that is either a
record pointer or a small index (an owner address or a table row in one word) is an `IndexUnion`
(`index_union.h`).

A callback the original keeps as a code address word (`Blit.anim_func`, `CarSlot.cb`, ...) is a typed
function pointer called by its C name. The `fntype` and `callback` lines of `heap_types.spec` declare the
types and the table of functions with the ROM address each one has (`layout_callbacks.c`); the table is used
to decode and encode those words, and no game code reads it.

## Reading past the end of an array

The original forms `base + i * stride` with no bound, so an index past its table reads and writes whatever
lies there: the next global, a member of a record further on, heap bytes. Some of that is behaviour the game
depends on. The native code does the same through one mechanism:

- `ARRAY_AT(arr, i)` (`game/native/array_bounds.h`) is `arr[i]` for an index inside the array. An index
  outside goes to `overrun_at` (`game/native/overrun.h`, implemented in `records.c`), which finds where the
  array sits in the original, the address the index names (32-bit arithmetic, so a negative index names the
  bytes in front of the array) and the element of the array's type there: the native object itself when one
  of that type starts there, the heap's view of that type, or else an **overrun view**, an element decoded
  from the original's bytes at that address with each byte taken from its home. Bytes the code changes in
  the view go back to their homes before the next overrun element is handed out.
- `ARRAY_AT_RUN(first, n, i)` does the same for a run of consecutive record members that the original lays
  out as one array.
- `ARRAY_AT` refuses a pointer at compile time. An array with no place in the original (a host-only table, a
  local) faults with "native array index out of range" and the line of the access.
- `array_index(i, n, line)` checks an index that guards no access of its own and faults outside.
- `original_bytes` and `original_bytes_write` read and write n bytes past a block, for decoders of big-endian
  data (the road tables) that the original lets run on.

The per-function check (below) varies indices on purpose. A variation the game can never produce is listed
with its proof in `tools/native/skips_allowed/*.tsv` and left out by `diffcheck --skip`.

## Power-on and the data sections

At power-on every root reads zeros (`roots_power_on`). The boot then loads each data section of the code
images into the model directly (`load_data_section`, `game/native/data_section.h`): every root and untyped
run inside the section's range takes its first value from the section's bytes, a pointer word becomes the
root, member or record it names, and a code address word becomes the listed callback. A code section's range
reads zeros; code is not shipped.

## Resources

Resources come from the extracted resources folder, never from a ROM. `res_load` (`game/memory/res_load.c`)
fills the heap block with the file's bytes by the method of the game's table (`res_block_fill`,
`game/native/res_fill.c`), and then the block gets its native form: OBJS containers get the loaders' typed
models, textures and palettes (`res_typed_attach`, `game/native/res_typed.h`), the language texts and MusyX
data are the decoded file as a byte buffer that is the home of the block's bytes (`res_bytes_attach`), and
fonts get their metrics (`game/native/font.c`). resource-loaders.md describes the formats.

## The platform layer

The apps provide the machine around the game; `game/native/platform.c`, `hw.c` and `host.c` implement it on
native objects, with libultra's interface (`platform.h`, `hw.h`, `host.h`).

- **Threads.** Every `OSThread` has a host thread, but a baton under one mutex lets exactly one of them run
  at a time. Every switch happens inside an `os*` call, in libultra's order: the highest-priority runnable
  thread runs, equal priorities take turns only when the running one blocks, stops or yields, and a started
  or re-prioritised thread of higher priority preempts the caller at once. The hand-off order of the audio,
  game and frame threads is therefore the same on every run and every host. A thread starts from a function
  pointer.
- **Message queues** keep libultra's semantics (send appends, jam prepends, receive takes the oldest) with
  real blocking. A blocking call that nothing could ever satisfy returns -1 and warns once.
- **Hardware time.** The processor is infinitely fast: time passes only when every thread waits or one
  busy-waits. The next event is then delivered in a fixed order: an RSP task's completion, the SI read, then
  the earliest of the end of the AI buffer, the COUNT == COMPARE timer and the VI retrace (1/60 s).
- **Devices** (`hw.c`): the video interface and its manager thread, the RSP / RDP task interface, the PI
  manager and its DMA, the interrupt and COMPARE registers. No device has an N64 address.
- **The FPU mode.** The R4300 FCSR of a thread is the host thread's floating-point mode
  (`fpu_set_fcsr`): the FS bit (flush denormal results to zero) maps to arm64 FPCR.FZ and x86 MXCSR FTZ and
  DAZ, as the game sets it.
- **The game's own services** (`service_queues.h`, `mutexes.h`): the audio, sound command, DMA list,
  controller and rumble threads, the display and loader hand-off queues, and the font, sound command and
  Controller Pak locks are typed handles, passed by pointer.

`tools/native/nosrc_accounting.tsv` lists every ROM function that has no native function of its own, with
its class and evidence: `a` a libultra function the platform layer replaces (47 rows), `b` inlined or
ported under another name, `c` dead, `d` dropped by design. `kernel_view.h` gives read-only views of the
platform objects for serializers; the game does not call it.

## Graphics and sound

Display lists stay byte command buffers (`game/native/gbi.h`): they are output for the graphics chip, not
game state. An address inside a command is a word the renderer resolves; `gfx_emit_ptr` writes the word of
the object a command names, and `gfx_address_of` / `gfx_object_at` are the one place that mapping is made.
The renderers read the bytes a frame names through the page source (`game/native/page.c`), which composes
them from the typed state. The audio engine is the game's own MusyX code; its RSP tasks are handed to the
host mixer as native `AudioBlock`s (`game/native/audio_task.c`).

## Design decisions

`tools/native/design_decisions.tsv` records, per function or unit, every place where the native build does
not do what the original's machine code does, and why. The `decision` column is one of:

| decision | meaning |
|---|---|
| `platform` | a libultra kernel or device routine (threads, queues, PI / SP / VI / SI / AI, the FPU mode) replaced by the platform layer as a whole |
| `typed` | an interface that took or returned an address now takes typed objects: heap and scene-node hubs, platform handles, function-pointer members, owner ids, note-image ranges |
| `drop` | a cache operation with no meaning in host memory, and the NMI restart |
| `direct-call` | an overlay function called directly (overlays are typed modules) |
| `c-operator` | a libgcc routine whose native form is the C operator |
| `inside-parent` | a ROM address that is the tail of another function, written inside that function |
| `converted` | a cartridge address or region mask that became a sample source or bank offset |
| `fault` | an index the original takes out of its table that faults natively |
| `rom` | the native build follows the ROM where the earlier decompilation did not (the PI access queue) |
| `needs-type` | a decided equivalent that still needs a type |

`tools/refactor/gram_native_known.tsv` lists the bytes where the native build differs from the earlier
decompilation and why (the flush-to-zero results of the FPU mode).

## Rules the native code follows

These come from the address audit (`tools/native/address_audit.tsv`, one row per address or memory-image
dependence the original's code had, and `tools/native/address_audit.md`, the rules per slice; where two
slices differ the stricter applies):

| class | rule |
|---|---|
| addresses as values | no integer holds an address: a typed pointer, an index or a handle; code addresses are function pointers; no ordering, difference or mask of pointers into different objects; never derive identity from an address |
| pointer arithmetic | `base + i * stride` is `arr[i].f` over a declared array of its real length, through `ARRAY_AT` |
| out of record | a negative offset from a base is a field of the enclosing record; sizes are the real ones (6 cars, 130 level objects, 200 polygons) |
| punning | one named field per offset and one type per field; unions only where the record has two meanings; a float carried in a `u32` goes through `f32_to_bits` / `f32_from_bits` (`bits.h`); file formats convert at the boundary with big-endian helpers; checksums run over serialized bytes |
| prior memory | every value read before it is written has an explicit first value (zeroed storage, a data section, a loader); a pointer into a freed payload reads the arena's stale bytes (`heap_stale_place`), as on the console |
| DMA, cache, segments | cache operations, KSEG masks, `osVirtualToPhysical` and PI DMA live in the loaders and the platform; game code never masks 0x80000000 |
| emulated frames | frames are locals |
| allocation order | pool slot choice and list order are behaviour: first-free scans, ascending free lists at start and LIFO after remove, newest-first used lists; nothing depends on heap free space |
| locks | atomicity is kept: a mutex or hand-off of the same scope |

Two more rules from the audit: the RNG seed advances by exactly the original's call sequence, and audio never
influences simulation state.

## Test and export code

Some code keeps address knowledge on purpose and is not in the game: the serializer between a memory image
and the native state with its address map (`tools/native/harness/n64_ser.c`), the live memory view
(`n64_live_view.c`) and the per-function harness (`tools/native/harness/`). Linking the serializer sets
`n64_ser_hooks` (`layout.h`); in the game the hooks are NULL. `tools/native/bridge_allowlist.tsv` lists the
functions off the production path that may keep address knowledge, with the evidence for each.

## How the native build is checked

The comparing gates take a reference build: the decompilation before the native conversion, which was
itself verified function by function against the ROM: `main` at c6757b7a8, the commit the native
conversion branched from. `gram.py --native-head`, `diffcheck --perturb` and `core_tests.sh` use it by
default (`REFERENCE_REV` in `tools/refactor/gobj.py` and `tools/native/dc.py`, `CORE_TESTS_REF` in
`core_tests.sh`); `gram.py --base-rev`, `diffcheck --ref-rev` / `--ref-tree` and `CORE_TESTS_REF=REV` name
another. It is a fixed commit, not the merge base of HEAD with `main`: that merge base is native code itself
now that `main` is native. `features_cmp.py --ref` takes the reference runner binary.

| check | command | what it shows |
|---|---|---|
| generated files | `python3 tools/native/gen_native.py --check` | the model is what its inputs give |
| standalone tests | `sh tools/native/core_tests.sh [DIR]` (`BUILD_ONLY=1` builds only) | serializer round trips and one home per byte, the native heap against the game's heap functions, the record codec, the 183 resources through the loaders, the platform layer against the reference OS code; ASan and UBSan |
| per function | `tools/native/record_calls`, then `tools/native/diffcheck F`, `--perturb K`, `--mutate` | each function against the reference on recorded calls and varied ones; mutation kill rate of at least 80% (V3); `tools/native/README.md` |
| whole state | `tools/refactor/gram.py --native-head` (`--base-rev REV` for another reference) | the whole state composed into the original's layout equals the reference build's memory at every field of every session |
| watched state | `tools/playable/features_cmp.py --ref BIN --ref-other FILE --head BIN` | the feature sessions, with a watch list of game words compared every field |
| sessions | `tools/playable/run --modes`, `tools/playable/playthru_gate.sh`, `tools/gate/pak.sh`, `tools/gate/playable_keys.sh` | the modes, playthroughs and Controller Pak scripts play to their end |
| no ROM | `tools/gate/no_rom.sh --strict` | the game runs from the resources folder alone |
| app | `tools/gate/app_selftest.sh` | the Mac app builds, its tests pass, and its self-tests (physics, walls, interpolation, frame sync, audio) pass |
| test suites | `game/run_all.sh -j 5` | every suite of `game/` |
| end state | `python3 tools/native/end_state_audit.py .` | counts, per file class, address accesses, CPU emulation, dispatch by ROM address, address literals and memory-image reads |
| readability | `python3 tools/native/readability_gate.py . [--list N]` | the counts of code-conventions.md |

Building: `tools/playable/run --build-only` builds the headless runner and prints its path; `GC_BUILD_DIR`
picks the build directory. `cd Rush2049-Mac && ./build.sh` builds the Mac app.

What the per-function check does not cover, and what the session gates cover instead: a call during which
another thread ran, calls that depend on host state outside the model (the display-list buffer, the mixer),
and functions no session calls (those get hand-written seed cases under `tools/native/targeted/`).

The worked example of a conversion is `tools/native/proof.sh` with the three files in `tools/native/proof/`:
it converts `player_state_set`, `race_clock_preset` and `tree_walk` in a scratch copy, records, perturbs,
checks and mutates them, and checks that a deliberately broken `tree_walk` fails.
