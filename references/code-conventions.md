# Code conventions

The rules the C in `game/` follows: how things are named, what a source file looks like, what makes code
readable here and how that is measured, and what keeps the code portable back to the N64. How the native
state is built is in native-design.md.

## Behaviour

`game/` behaves exactly like the cartridge code. A change that makes code easier to read never changes what
it does, and is checked by the gates of native-design.md. A real bug found along the way is fixed as its
own change, with its own evidence. Places where the native build deliberately does what the console does
rather than what the earlier decompilation did are rows of `tools/native/design_decisions.tsv`.

## Names

Where a name comes from, in this order:

1. **The arcade source.** The arcade game rushtherock (the engine generation before 2049) is the first source
   for function, variable and field names. Only names and facts are taken from it, never its code, comments
   or other text: it has no licence and this repository is public. A rushtherock name is used only where the
   N64 function or field does the same thing, checked against the ROM behaviour; 2049 changed a lot, and the
   ROM decides. Each such name is marked `source: rushtherock <file>` in its table
   (`tools/refactor/data/rushtherock_names.tsv`, `tools/refactor/names/rec_fields_rr.tsv`,
   `tools/native/names/rename.tsv`).
2. **What the code does:** the references, the test cases and the game's own strings. Names from other
   decompilations are only candidates until checked.
3. **The MusyX library's own names** for the audio engine: the function names of the later GameCube MusyX
   SDK, the library's real API.

Further:

- Where the exact purpose is not known, the name says what the code does (`record_set_flag_8000`). A plain,
  accurate name is better than a guess.
- Names follow the vocabulary of their neighbours (`prompt_box_*`, `mainui_*`, `profile_option_*_{get,set}`).
- Short rushtherock names (`sym`, `road`, `engine`, `controls`) stay as the arcade code has them.
- Prefixes: a decompiled game function is defined as `pp_<name>`; a routine of the boot segment's C library,
  libm or gu is `lib_<ROM name>`; serializer, harness and address code is `n64_`; native support code has
  a name for its role and no prefix. `tools/native/rename_nat.tsv` is the map that set the last three.
- In the generated model (`game/native/types.h`) a struct is named after its record type (`Car`) or
  `<block>_t`, its struct id is `SID_<type>`, and bytes no code uses are `_pad_0x<offset>`. The names come
  from `tools/native/names/rename.tsv` (`tools/native/names/README.md`); a name is never added by editing
  the generated file.

## Source files

- A function's file starts with a comment that says what the function does in plain words and ends with its
  origin line, `ROM: 0x800E762C (228 bytes)`: the function's ROM address and size, so the evidence and the
  references stay traceable. A file that implements several ROM routines lists one `ROM:` line per routine.
- Comments describe fields by name, not by raw offsets or ROM addresses (the `ROM:` lines are the one place
  an address is written).
- State is the native state (`#include "native/types.h"`): typed members, typed pointers, locals. No integer
  holds an address, no code works with an emulated stack frame, and an index that can leave its array goes
  through `ARRAY_AT` (native-design.md).
- Control flow is structured (`for`, `while`, `switch`); `goto` only where the original's flow has no honest
  loop form. No register names (`v0`, `s1`, `a0`) as variable names.
- Generated files (`types.h`, `native_layout.c`, `layout_callbacks.c` / `.h`, `ptr_placeholders.h`,
  `shape_check.c` and the tables next to them in `tools/native/`) say so in their first line and are
  changed only through their generator.

## Measured readability

Readable code is a count, not an opinion:

```sh
python3 tools/native/readability_gate.py . [--list N]
python3 tools/native/end_state_audit.py .
```

`readability_gate.py` reads every `.c` and `.h` under `game/` (tests and generated files included) and counts,
per file class:

1. **names:** placeholder identifiers: `unk_*`, address names, `rec<N>`, names ending in an upper-case hex
   suffix or with an offset glued on, model types named by size or serial number, and struct members named
   after their own offset. `_pad_0x<offset>` is the one allowed form.
2. **bridge:** transition glue between emulated and native code: `pp_thunk_*`, `pp_info_*`, `PPArg`,
   `PPRet`, `n64_ptr*`, `pp_ld_*` / `pp_st_*`.
3. **comments:** comment text that gives raw offsets or ROM addresses instead of field names.
4. **goto** statements, each listed.

The production, header and generated classes have no placeholder names, no bridging and no `goto`.
`end_state_audit.py` counts the ways code is not yet ordinary native C: accesses by N64 address, CPU
emulation, calls dispatched by ROM address, address literals and memory-image reads. Test and harness code
(`tools/native/bridge_allowlist.tsv`) is counted in its own class.

## Staying N64-portable

The code must still be able to compile back to an N64 build in the original four-player configuration.

- **Layout.** Every record's original layout (offset, width, stride of every member) is in the layout table
  (`native_layout.tsv`, `native_layout.c`), and array sizes are the original's (6 cars, 4 players). The
  native structs keep the members in the original's order; on the N64, where a pointer is 4 bytes, the
  layout table is the check that a struct is the original's record.
- **Byte order.** No code reinterprets memory in a byte-order-dependent way. Resource files are converted
  when they are loaded (`nl_be16` / `nl_be32` / `nl_bef32`), heap arena bytes go through the record codec
  (`records_decode` / `records_encode`), and a float carried in a 32-bit word goes through
  `f32_to_bits` / `f32_from_bits` (`game/native/bits.h`). On a big-endian host these conversions are no-ops.
  One exception: the union views `gen_native.py` writes for overlapping members of different widths
  (`cluster_unions`) place the narrower member for a little-endian host; an N64 build needs the generator to
  place them for big-endian.
- **No host-width types in game state.** `types.h` has no `size_t`, `long`, `uintptr_t` or `ptrdiff_t`;
  pointers are typed C pointers. The exception is `IndexUnion` (`index_union.h`), a pointer-or-index word
  that holds the index as `intptr_t`.
- **libultra interface.** OS calls keep libultra's names and shapes (`osCreateThread`, `osRecvMesg`,
  `OSMesgQueue *`, ...; `game/native/platform.h`, `hw.h`), so an N64 build can link real libultra or
  libdragon in place of the host versions. What an N64 build still needs is in the README, "Building an N64
  ROM".

These rules do not prove the code behaves the same on the console (FPU behaviour, compiler differences).
The side-by-side gate (`tools/sbs/gate.sh`) runs the original ROM in an emulator core and the native build on
the same input and compares memory at every `game_loop` entry; for an N64 build the same comparison would run
the rebuilt ROM. It needs the ROM and the local emulator tree `harness/m64core-dbg`, neither of which is in the
repository. It covers CPU and FPU behaviour and game logic, not exact timing or graphics, so anything
timing-sensitive needs a final check on real hardware.
