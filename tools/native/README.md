# tools/native -- per-function differential harness for the native conversion (stage 2)

`game/` keeps all state in the emulated 8 MB RDRAM image. Stage 2 rewrites it function by function into native C
(structs, real pointers, real locals). Every converted function has to behave exactly like the one it replaces, and has
to keep its V3 evidence. This directory is the tool for both.

```sh
tools/native/record_calls                       # once: record calls over the 22 G-ram sessions
tools/native/diffcheck FUNCTION|FILE|0xADDR ... # the check: one command per function or per file
tools/native/diffcheck --perturb 24 F           # add varied cases (see below), then check
tools/native/diffcheck --mutate F               # mutation testing of the native code: does it keep V3?
```

Every command takes `--tree DIR` (a scratch copy of `game/`, default `game`) and `--state FILE.c` (the native state
module, below). `diffcheck --help` lists the rest.

## What is compared

`record_calls` builds the headless runner with `PP_CALLREC=1` (`game/runtime/pp_registry.c`, `pp_rt.h`: compiled out
of every normal build; `pp_registry.o` is byte-identical to the one before) and plays the 22 sessions of
`tools/refactor/gram.py`. For selected calls of every ported function (the first three and then powers of two, at most
16 per function per session) it writes one record per call to `<cases>/<session>/<ROM addr>.dcc`:

- the arguments and the return value;
- every 32-bit word of RDRAM or of the caller's shadow-stack frame the call read or wrote, with its value at entry and at
  exit (collected in `pp_p`, so all accessors, `pp_copy`, `pp_zero` and direct `pp_p` users are seen);
- the calls it made to other functions through the registry (`pp_call*`): address, arguments, return value, the words
  each one changed and the words it read without changing them.

`diffcheck F` takes each record and

1. rebuilds the image the call saw (touched words at their entry values, zero elsewhere) and has the state module turn
   it into native state;
2. runs the function through its registry thunk with the recorded arguments. Callees: one mechanism for the whole harness, the
   real callees (below). The calls the code makes are logged by ROM address and compared with the recorded sequence; a call
   that still goes through the registry (a callee not converted yet) is checked against the next recorded call (address,
   every argument; a shadow-stack address only has to be a stack address; the words the callee read must hold the values it
   saw) and answered with the recorded return value, and the words that callee changed are applied to the state;
3. turns the native state back into an image and compares: return value, every touched word at its exit value, no
   other word changed ("stray write"), and every recorded call made, in order. The state module alone must also
   reproduce the image (a `SERIALIZER` failure is the module's, not the function's).

Which implementation is replayed is the one that ran when the calls were recorded (the record header carries its origin):
where a function has both a generated port and a hand port, production runs the hand one and that is the one checked.

Each case runs in a forked child with a time limit, so a crash or a loop is a failed case. Exit status 0 means every
function passed every case. Cases that repeat another (same arguments, entry words and callee log) are counted once.
Recordings derive from the ROM: they are never committed (`*.dcc` is in `.gitignore`); by default they live in
`$TMPDIR/native-cases` (`DC_CASES` or `--cases` to move them).

## Callees: the real callees (one mechanism)

A converted function calls its callees by their C names. The harness does not replay them; it runs them. `dc.py`

1. takes the callee addresses of the recorded call log (the ROM address is the recording key),
2. maps each to its C symbol (`callee_interfaces.tsv`, the level table `tools/coverage/data/levels.tsv`, `runtime/manifest.tsv`, the
   identifiers after `ROM: 0xADDR` in the header of the defining file, and their `nat_` / `pp_` forms), keeps the symbols the
   compiled source references (`nm -u`), and compiles that source with each of them renamed (`-Dsym(...)=dc_wrap_sym(__VA_ARGS__)`);
3. generates the trampolines `dc_wrap_<sym>` (arm64 and x86-64): each reports the call (`dc_callee_enter(rom address)`, harness/dc_main.c),
   runs the real callee from the linked production library with the same arguments and result, and reports the return;
4. compares the logged sequence with the recorded one: address and order. The arguments of a direct call are native objects, so
   they are not compared here; what the callee did to the state is the callee's own and is compared at the end of the case with
   the recorded exit words, and the callee has its own `diffcheck`.

Recorded callees that nothing was wrapped for (inlined, a macro, called through a pointer, or called directly in the original as well, so
never recorded) are left out of the comparison (`--direct` of dc_main). Registry calls the real callees make are run for real when the
harness has their entry and fail the case otherwise.

Link: no flag is given by hand. The harness links the production library (`--lib PATH`, `$DC_LIB`, `$GC_BUILD_DIR`, else it builds one into
`<build>/prod` with `make -C game/runtime lib`, once, minutes; `--rebuild-lib` builds it again), then adds, for every undefined symbol of
the link, the file of the tree that defines it (functions, registry entries `PPPortInfo`, globals; game/native first, game/core last), and
caches the set per target in `<build>/<tag>/linkneeds.json`. `--extra FILE` still adds a file.

Reference tree (`--perturb`): the merge base with `main` (`--ref-rev REV`, default), or `--ref-tree DIR`. The merge base has no recorder: the
export gets the recorder commits (`RECORDER_COMMITS` in dc.py: `game/runtime`) applied. Unconverted hand ports that a built-in table
registers (`pak_dirty_next`, `pak_note_flush`, ...) keep their entry in `static const PPPortInfo e_x` of their file: the harness includes
that file into its glue unit and reaches the entry by symbol. `tools/playable/run` links `physics_host.c` and `physics/helpers.c` for a
pre-switch tree. A perturbed variant is kept only when the reference ran without a fault and without touching the exception vector page
(`0x80000000..0x800003FF`, written through a null-derived address) beyond what the seed case touched: such a variant is outside the function's
domain and the native code cannot write through a null pointer. `-t SEC` is the time limit of one case, not a thread count; `-j` runs functions
in parallel.

`core_tests.sh` builds and runs ser_test, nested_test, tree_test, heap_test, res_test, platform_test, codec_check and sample_test; the compiler and
linker output is shown on a failure; `BUILD_ONLY=1` builds them without running. The reference files of heap_test / platform_test are the merge
base's, with the merge base's `rom_calls.h`.

### Where the callee mapping lives, and the static check

The mapping of a ROM callee address to its C symbols is one function, `callee_symbols()` in `tools/native/callee_map.py` (with the
`AddressIndex` it reads: level table, manifest, `ROM:` headers). `dc.py` (which callees get a trampoline) and
`tools/native/callee_symbols_check.py` (the static check below) both call it; nothing else maps an address to a symbol. When a lane renames or
retypes a callee, `callee_interfaces.tsv` (`implemented_in`) or the `ROM:` header names the new symbol and both tools follow.

`tools/native/callee_symbols_check.py [--lib LIB | --build DIR] [--function F]... [--summary] [--json FILE]` takes every callee address of
`callgraph_dynamic.tsv`, maps it with `callee_symbols()` and looks the symbols up with `nm` in the production library (it runs
`make -C game/runtime lib`, -j2, when `--lib` is not given). Per callee it prints one class: `resolved` (one symbol defined once: the
trampoline runs the real callee), `thunk-only` (only `pp_thunk_<n>` / `pp_info_<n>` exist: reachable through the registry, nothing for a
trampoline to call), `duplicate` (a symbol defined by two library members) or `missing` (no symbol: inlined, a macro, an unconverted ROM
function, or a name the mapping does not know). Per recorded function it lists the callees that are not `resolved`; the last lines are
counts (a fifth class, `source`, is a callee the library lacks that a source file of the tree defines: the link of `dc.py` adds the file by the same
`source_definitions()` index). Measured at the start of rest round 6 (library of 8c46e8a5 plus this tool): 760 recorded functions, 1194 callee
addresses: 1079 in the library, 54 in a source dc.py links, 5 thunk-only (`memcmp`, `memmove`, `ui_box_move`, `trk_surface_probe`,
`track_coin_collected`), 0 duplicate, 56 missing (the libultra and scheduler internals that `nat_platform` replaces, thread mains, the
`__scExec` family, `fe_*` frontend functions, `forces1`/`forces2`/`torques`/`velocities`/`accelerations`/`antispin`/`wheel_pre_pass`); 74 recorded
functions have a callee that is neither. It runs nothing and compiles only the library. It tells the Test phase which recorded calls the trampolines cannot answer before any
case runs.

### Entry of the function under test (the harness without the registry thunks)

The harness starts the function under test through a registry entry (`PPPortInfo`: name, ROM address, signature, return kind, `rbits`, and `fn`, a function
taking the recorded `PPArg` arguments; `harness/dc_main.c` reads `g_info->name`, `g_info->rbits` and calls `fn`). The converted functions have no such
entry any more (the cleanup removed the thunks), so the harness builds one from the function's own C definition. `dc.py` names the entry in one
place, `entry_symbol(target)`, and `Build.glue()` writes it into the glue unit (the `dc_find` table).

For a target in the switched tree (`game/native/native_ser.c` exists) `Index.direct_target()`:

1. finds the file by the ROM address (the `ROM: 0xADDR` line of a source header, then the manifest's file) and the C symbol in it: the name of the address
   (registry manifest, level table, the identifiers after `ROM:`) as it is, `pp_<name>` or `nat_<name>`, a non-static definition. A function renamed by
   the cleanup is found by its address. A function that has an address-taking variant `<symbol>_at(u32 ...)` (`thunk_words.h`, the helper the old thunk
   called) runs that variant;
2. reads the parameters and the return type from the definition (`tools/native/dc_thunk.py`) and checks their number against the registry signature of the
   original (`runtime/manifest.tsv`);
3. generates `dc_thunk_<symbol>` and `dc_info_<symbol>` into the glue unit, after the `#include` lines of the function's own file. The arguments are unpacked
   by the declared parameter types: numbers cast, `T *` to numbers as a native member where there is one or a host copy of the words the recorded call touched
   (written back element by element when the function changed it; two arguments that overlap share the copy; a pointer into a copy that the function stores
   in the state maps back to the N64 address), `T *` to a record of the model as the member or element of a global block (`nat_ptr`) or, for a heap record
   type, the object (`nat_obj_at`), `T **` the same with pointer elements, function pointers through `nat_callback_of`. A type declared inside the function's own file is not
   visible in the glue unit: `Build.checked_thunk` compiles the entry once (`-fsyntax-only`) and generates it again with such parameters as `void *` / `s32`. `harness/dc_thunk.h` is the runtime
   half; `DC_THUNK_TRACE=1` in the environment prints what each pointer argument became.

What the generator cannot know is given by hand:

- `harness/entries/<symbol>.c` -- a whole entry (`harness/entries/README`): a native function whose parameters are not the registry arguments (a profile chain
  the original read from the state, vectors the original had as addresses). 31 functions have one: `player_coin_count` and `steady_move_cam`, and 29 of the
  track, road, path, pool and camera functions whose native interface takes more than the registry arguments, rebuilt from the removed registry thunks
  (`git show 9873a4e2:game/<file>` holds those; the entries carry the source file's own macros, types and static helpers where the entry needs them).
- `dc_headers.tsv`: `dc-pre: STATEMENT;` runs before the call (`nat_font_attach();`) with `dc-include: "header.h"`, and `dc-objects: NAME, ROOT.MEMBER` makes the
  heap objects behind pointers of the global state the function reads through typed pointers (`road_graph.branches`, `route_pts`): the import leaves tokens,
  and `harness/state_native.c` `dc_native_prepare` calls `nat_obj_at` for the ones named whose word the recorded call touched. Not done for every pointer: a function that
  makes its objects itself sees the spans of the objects made here overlap its own.
- `dc_headers.tsv`: `dc-answer: ADDR, ...` names callees that are not run: the recorded words of the call are applied to the state and the recorded result is returned (a
  perturbed case carries none of the words a callee reads, because its reference answered the callee from the recording; a platform queue or the heap is not reproduced
  by the state). A callee that returns a native pointer is `dc-answer-ptr: ADDR, ...`: the recorded result is the address of a record and the caller gets the host
  pointer the address map has for it (`dc_native_host`).
- `harness/dc_audio.h` (`dc-include: "dc_audio.h"`, `dc-pre: dc_pi_requests_prepare();` / `dc_fx_tables_prepare();` / `dc_sample_dirs_prepare();`): tables of the sound
  engine that are arrays of small records behind a typed pointer member, with no heap record type in the model (the bytes are residue, and a word stored through the
  typed pointer would reach the image in the host's byte order). `dc_array_view` makes a host array decoded from the words of the case (members from `nat_members`),
  registers it in the address map, points the member at it, and writes the members that changed back after the call (`dc_post_add`, `dc_thunk.h`: a step the entry
  leaves for `dc_end`).
- `dc_thunk.h`: the host copy of a pointer argument stays until the next call (a pointer into it that the function stored in the state maps back when the state is
  exported); a byte pointer argument (resource data walked by offsets) gets a copy as far as the 256 KB window of `mxr_ptr` reaches and a pointer into it maps back up
  to that window.
- a function the generator cannot unpack (a record by value, `...`, three pointer levels) or whose parameter count differs from the registry signature, and that has no
  entry here, is `NOSRC` with that reason: `ctrl_map_entry_valid`, `trk_poly_segment_test`, `game_load_overlay` (parameter count), `event_post` (variadic),
  `snd_layer_state_init`, `player_conditional_check` (a record by value).

A target whose file still holds a registry entry (`PPPortInfo` row, the adapter lanes `render_adapters.c`, `audio_adapters.c`) is started through it as before,
and the reference tree (`--perturb`, `record_calls`) is not switched: it has its registry entries and runs as before.

The reference runner: the merge base has its own `tools/playable/run`, `run.c`, `tools/sbs` and `Rush2049-Mac/Sources/GameCoreBridge` (they name the files and headers of
that tree); `dc.py ref_tree()` exports the tree and builds a stand-in root (`gram.base_tools` / `gram.export_from_rev`: this checkout's `tools/` with those
paths taken from the reference revision), and `record_calls.py` builds the runner with the stand-in root's `run`.

## The native state module (`harness/dc_iface.h`)

The one thing a lane supplies, and since Stage 1's S1-core it is generated: `game/native/native_layout.c` (tables written by
`tools/native/gen_native.py`) + `game/native/native_ser.c` (the serializer) + `harness/state_native.c` (this contract on top of it).
`dc_native_import(rdram, scratch)` builds the native state (the structs and globals of `game/native/types.h`) from the image,
`dc_native_export(rdram, scratch)` writes it back over the image as it was before the call (only the bytes the model maps change),
`dc_native_patch` applies a callee's effect to the members without a round trip:

    tools/native/diffcheck --state game/native/native_layout.c --state game/native/native_ser.c \
        --state tools/native/harness/state_native.c --tree TREE FUNCTION

Heap records are made in the thunk with `nat_obj_at(NAT_SID_<type>, addr)`, a word of the caller's emulated frame with
`nat_ptr(addr)`. Without `--state`, `state_identity.c` runs the existing ports: the native state is the image itself, which is how the
harness itself is proven (below). `DC_NOFORK=1` (or `=<case hash>`) runs the (selected) case in the harness process instead of a
forked child, for a debugger.

`dc_native_complete(rdram, scratch, w, n)` (both state modules, `harness/dc_iface.h`) completes the entry image of a case before it is kept as the entry:
it adds words of the game's memory that the native code reads and the original did not (the reference run of a perturbed variant gets the same words).
`harness/dc_font_block.h` fills the font block of the current font from its resource file (`$RUSH_RESOURCES/data/res/NNN_*.bin`, ids 38..53, the file
every word the case holds of the block equals): the native font objects decode the whole block, the original reads the glyph records it draws. A word the case
holds is never changed.

Rules for the file under test, so the harness can isolate it:

- it keeps `pp_info_<name>` and its thunk (`pp_thunk_<name>`), which convert the PPArgs to the native types;
- calls to other functions keep going through `pp_call_*` (a direct C call to a function in another file is not
  intercepted: it runs for real and its effects are not in the call log). Static helpers in the same file are fine;
- the function does not use the emulated frame (`PP_FRAME`). The words of the call's own frame are recorded (the
  unconverted port may read a local before it writes it) but not compared: a native function has no emulated frame.

Not covered (the recorder drops such a call, or the harness reports it): a call during which another host thread ran
(game threads handing over inside the call), calls that depend on host state outside RDRAM (audio hardware tables,
the display-list buffer), a callee that writes into the function's own frame. A function whose touched set exceeds
`--words` words (default 65536) is not recorded.

## Perturbed cases

The calls the 22 sessions make rarely pin every branch (a boundary `player < 4` is never tested at 4). `--perturb K`
varies every recorded call K ways (one argument or one entry word changed: +-1, zero, a flipped bit, a byte or halfword
lane, a sign flip, ...), runs the **reference** on it, and keeps the variant as a new case under `<cases>/perturbed/`
when the callee calls it makes are the recorded ones (otherwise what the callees would have done is unknown). The
reference is the unconverted port: `--ref-tree DIR`, or `--ref-rev REV` (default: the merge base of HEAD and main,
exported once with `git archive`). The reference is a `PP_CALLREC` build in identity mode, so the variant is recorded by
the same recorder. `--recorded-only` leaves the perturbed cases out. A perturbed case can lie outside the function's domain (a player
index of -65536 makes the original write 64 KB below its table; native code cannot): it fails, the report says so
and gives its hash, and `--skip HASH,..` leaves it out. `--mutate` leaves out the cases the unmutated native code
already fails and says how many.

The reference answers every callee from the recording, so a callee's reads (the texture directory a polygon record is built from, the
tables a collision probe walks) are not among the words its run touched. The native replay runs most callees for real and needs them:
the record of a variant is therefore written with the variant's other entry words added (entry = exit: the reference did not touch
them), so both sides see the state the callees saw in the original. `DC_PERTURB_LOG=FILE` in the environment of `--perturb` appends one
line per kept variant (index in `perturbed/<ADDR>.dcc`, seed case, arguments and entry words it changed).

A converted file steers the variants with directive lines (`dc-keep`, `dc-const`, `dc-vary`, `dc-inline`, `dc-direct`, `dc-park`). They are kept in `tools/native/dc_headers.tsv` (file, directive; the sources no longer carry them) and read by `dc.py` (`header_directives`), `integrate/tg.py` and `integrate/tg_entries.py`; a tree from before the move (the reference tree) still carries them in the file header, and `dc.py` reads those too:

- `dc-keep: LO-HI,...` and `dc-const: ADDR=VAL,...` -- words the variants never change (the ROM rodata constants the converted code
  has compiled in; `dc-const` also adds the word to every case that lacks it).
- `dc-vary: ADDR=VAL,ADDR=VAL; ADDR=VAL,...` -- forced variants: for each recorded case whose touched words include every address of a
  group, one variant with those entry words set, run on the reference like any other. For a boundary a pair of words has to hit exactly
  (a float difference equal to its limit), which +-1 and random changes never reach.

- `dc-objects: attach` -- the case runs on the live memory view (`nat_attach`, harness/state_native.c), as the game does after the switch: bytes no member or object
  holds (the payload of a resource block, a DMA destination, a freed block) are the residue, which the export leaves in the image. A store to such bytes goes
  nowhere without it. `harness/dc_heap_seed.h` (`dc-include`, `dc-pre`) adds what a native function reads and the original never did: `dc_resources_open()` opens
  the resources folder the loaders read, `dc_heap_block_seed(payload, size)` gives the heap of the model a block of that size where the recording has none
  (through `dc_seed_word` of dc_main.c: into the native state and the stray-check baseline, only words the recording does not hold; nothing is left out of a comparison), `dc_pi_requests_view()` gives the running DMA
  list a host copy of its request array.
- `dc-park:` -- a thread main that never returns (it loops on `osRecvMesg`). A case is the thread's work for a message sequence: the declared call log is the messages
  it handles (each one an `osRecvMesg` whose recorded change writes the message word into the thread's local) and what it does with them; the case ends at the first
  blocking `osRecvMesg` (flag 1) the log has no answer for: the harness leaves the function there (`longjmp`, the thread would wait for good), counts it as a return with
  no value and compares as for any case. The reference run does the same (`pp_cr_park_finish` in the `PP_CALLREC` part of `pp_registry.c` closes its record; `DC_PARK=1`
  in the environment of `seed_cases.py` turns it on for the reference, whose tree has no `dc-park:` line). Any other call beyond the log is an extra call, as before.
  A thread's local that a callee writes (the message word) is a host word of the native code, because the harness applies the recorded write to it as a word
  (`dc_native_poke_local`); an answered osRecvMesg's message word goes into the thread's OSMesg local as the native record at the recorded address.
  The seed cases of a thread main (`targeted/r5_u6_*.py`: audio_thread_main, dma_thread_main, rumble_thread_main, sound_cmd_thread) state the messages as
  the seed log: `dc-answer: 0x80007270` answers each receive natively, `dc-ref-answer: 0x80007270` has the reference answer it from the log where the kernel
  would wait (a receive on a queue that holds a message, a free lock, runs), and the receive after the last message parks both sides. A receive the log
  answers with a message (its recorded words hold the message word, changed or read) is answered; the last recorded receive of a session's recording, the one
  the thread waited in when the session ended, parks. The seeds hold the queue headers osCreateMesgQueue writes (`dcc_lib.queue_created`: the reference's
  create is a host shim that writes no word), and `dc-keep` keeps the variants off them. `dc-inline-queue: Q,...`: a queue the native code takes and gives
  through a native lock of another file (nat_locks.c: the pak lock, the sound command lock); the recorded queue calls on it are no trampoline calls and are
  left out of the call comparison, the queue's words are compared at the end. `harness/dc_sched_client.h`: the thread's scheduler client record is a
  static of its file; the scheduler's client list exports as the record the recorded osScAddClient named.

Where no session calls a function (`NOCASES`), `tools/native/targeted/` holds generators of hand-written cases (`dcc_lib.py` writes the
record format; `u3_cases.py` is the one for `car_orientation_renormalize`); the unconverted port has to pass them first
(`diffcheck --cases DIR --tree REFTREE FUNCTION` without `--state`).

A hand port that reads or writes RDRAM through `gc_r*` / `gc_w*` (game/core) is recorded too: the `PP_CALLREC` build reports those
accesses (`core.c`). A port registered by the built-in table of `game/runtime/hand_adapters.c` has no registry entry the harness can link
for the unconverted version: the recorded cases replay against its converted file, but `--perturb` has no reference for it (0 variants).

## Mutation (keeping V3)

V3 is the ROM differential plus an executed-line mutant kill rate of at least 80%. The converted function is
equal to the old port on the recorded and perturbed calls, and the old port is equal to the ROM, so the chain holds;
what has to be measured again is the kill rate, now against the native source. `diffcheck --mutate F` applies
`tools/port/mutate.py`'s operators to executed lines of the function (executed lines from an llvm-cov build run
over the cases), rebuilds, replays the cases against each mutant, and counts a mutant killed when any case fails,
crashes or times out. Identical object code is "equivalent" and not counted. The result is JSON in the
shape of `tools/port/data/mutation/*.json` with `src`, `src_sha` and `"via": "native-diffcheck"`; `--archive` merges
it into the part's archive file so `tools/port/report.py` counts the entry while the source keeps that sha256.
`--per N` sets the mutants per function (default 8, as `tools/port/mutgate.py`). The exit status is nonzero below 80%.

## Proving the harness

`tools/native/diffcheck` with no `--state` runs the existing ports. Every function it can run must pass every case
there (the numbers are in the commit message of the harness); a failure means the recorder or the replay is wrong, not
a port. Which functions it can run: the registry ports (origin `g`/`o` in `game/runtime/manifest.tsv`) and the hand ports
of a `*_adapters.c` with a `hand_<key>_register`. Host-implemented functions (boot, libultra HLE, the entries of
`boot_adapters.c` and the built-in table of `hand_adapters.c`) have no registry entry the harness can reach and report
`NOSRC` or a harness error.

## A worked example

`tools/native/proof.sh` takes a scratch copy of `game/`, converts `player_state_set`, `race_clock_preset` and `tree_walk`
in it by hand against the generated native types (`tools/native/proof/`: the three native files; the state module is the
generated serializer), records, perturbs, checks and mutates them, and checks that a deliberately broken `tree_walk` fails.
Nothing goes into `game/`. The walk-through with the numbers is in `plans/native-conversion.md`.

## Targeted cases whose result comes from the reference

A function no session calls (NOCASES), or a comparison the sessions never take at its boundary (`mode >= 4` at exactly 4), gets cases
from `targeted/seed_cases.py`. The author states only the **entry** of a call in a spec file (arguments, the words the call reads, the
callee log when it calls others); the tool writes them as `.dcc` seeds, has the reference run each one (`DC_PERTURB_EXACT=1`
makes `--perturb` run the seed itself instead of a variation of it) and keeps the record the reference wrote (exit words, return
value, calls made) under `<cases>/targeted/`. Nothing in a seed is an expectation. Specs of this kind: `targeted/u6_*.py`.
A seed at an address no member of the model covers cannot show a write (the export leaves such bytes as they were): seed addresses
inside a mapped block when the function writes.

## Function pointers in the state

A callback that a record of the model holds (`Blit.anim_func`, `BlitDescriptor.animfunc`, the draw function in the word of `Blit.info` and of the sprite slot's
`tex`, `CarSlot.cb`) is a typed function pointer of the native structs, stored and called by its C name. The spec says so with `fntype NAME RETURN (PARAMS)`, a member
of kind `fn NAME`, `fnalt RECORD OFFSET ALT NAME` (a pointer member that holds a function in some states: a union) and `callback NAME ADDRESS FUNCTION [PROTOTYPE]`
(the ROM code address the function has in the N64 image word). gen_native.py writes `game/native/nat_callbacks.c` from the `callback` lines: the table that
`nat_import` / `nat_export` and the thunks that decode a record from the image use (`nat_callback_of`, `nat_callback_addr`); no game code reads it. A function whose
own signature is not the type's (a file whose conversion is another lane's still takes the N64 address of the blit, or no argument) gets the adapter `NAME_cb`
(declared in `nat_callbacks.h`). A word the table does not list becomes a token that is never called (`NewMultiBlit` faults on it). The standalone tests that link
`native_ser.c` without the game's functions link `tools/native/callbacks_stub.c` (an empty table). Adding a callback: one `callback` line, regenerate.

`game/native/nat_thunk.h` holds what a thunk needs for pointer arguments that the function only reads or writes through: `nt_rd32 /
nt_rd16 / nt_rd8 / nt_rdf` and `nt_wr32 / nt_wr16 / nt_wr8 / nt_wrf` (a word of the caller's frame is a cell, anything else the native
state; sub-word values as the game reads them), `nat_bytes_view` (a read-only foreign byte run, for a byte string the function reads
and whose address it hands on) and `nat_profile_owner_view` (the profile chain of `native/profile_types.h`). The thunk reads the value
into a local, passes the local, and writes the result back; the converted function itself sees plain typed values and pointers.
Note: diffcheck keys its build directory on the source files only, so delete the build directory after changing a header.

## The Test phase checklist

The code phases only build. The Test phase runs the harness for the first time over the converted tree; the steps, in order (every step
keeps its output: a number from a run, never an estimate):

1. Static: `python3 -m py_compile tools/native/dc.py tools/native/callee_map.py tools/native/callee_symbols_check.py tools/native/record_calls.py
   tools/native/integrate/*.py tools/refactor/gram.py`; `cc -std=gnu11 -fsyntax-only -w -I game/runtime -I game/core -I game -I tools/native/harness`
   of `harness/dc_main.c`, `state_native.c`, `state_identity.c`; `tools/native/diffcheck --help`.
2. `BUILD_ONLY=1 sh tools/native/core_tests.sh DIR` (8 programs), then `sh tools/native/core_tests.sh DIR` (needs `RESOURCES_DIR` and `ROM_IMAGE`
   for res_test, codec_check and the sample bank part of sample_test; those are not committed). heap_test and platform_test run for the first time here.
3. `tools/native/callee_symbols_check.py --json DIR/callees.json`: the `thunk-only`, `duplicate` and `missing` callees of recorded functions.
   A recorded function with such a callee cannot pass the callee sequence check: fix the symbol (the lane that owns the callee) before step 4.
4. Record (`tools/native/record_calls.py`, 22 sessions) once for the tree; the reference tree is the merge base plus the recorder
   (`--ref-rev`), not the converted tree.
5. `tools/native/diffcheck --json DIR/all.json` over every converted function (one command per file, `-j2`), `--perturb K` for the functions with
   a reference, then `--mutate` per function (V3 needs the 80% kill rate). Archive with `--archive`; regenerate `converted.tsv` with
   `converted_status.py`.
6. G-ram: `tools/refactor/gram.py --native-head` (the whole-game acceptance), then the playthrough scripts (`tools/playable/run --modes`).

### Re-triage of the early recheck lists

The functions that the early gates marked for a second look are in `tools/native/rest6_plan.json`, lane L23, `early_recheck`: `callseq` (75:
the callee sequence differs), `callee-replay` (254: no callee was replayed), `link` (45: the link failed), `nosource` (11: no-source callees)
and `nocases` (272: no recorded calls). After step 5, for each function:

- Passes with the real callees: the entry in `converted.tsv` becomes PASS; nothing else.
- A diff persists with the real callees (`callseq`, `callee-replay`, a state or return difference): the function goes to the lane that owns its
  file (`tools/native/rest6_plan.json` `files`, or `git log` of the file), with the case hash, the first differing item and the callee log of
  the case. The lane fixes the C and the function is run again; a function is not re-triaged twice for the same diff.
- `link`: read the undefined symbols (`diffcheck` prints them, and `callee_symbols_check.py --function F` lists the callee symbols the
  library lacks). A symbol the library lacks is a callee that was renamed, retyped or never converted: the lane that owns the callee. A symbol
  the tree defines in a file the link did not add is a `sym_src` miss (dc.py): extend it, not the code under test.
- `nosource` (a hand-port callee with only a registry entry, `pak_dirty_next` 0x800A1C6C, `pak_dirty_mark` 0x800A1DD4, the callees of the
  hand tables): resolved by C symbol first (`fn_def`), by the entry second. If neither exists in the tree, the callee is not converted: lane
  of its file; the function stays NOTRUN in `converted.tsv` with that reason.
- `nocases`: record calls with a session that reaches the function. The scripts are `tools/playable/scripts/*.txt` and the key scripts under
  `tools/playable/keyscripts`; `tools/playable/discover.c` (`tools/playable/run --discover`) lists what a session reaches. Add or extend a
  script until the function is called, record again (step 4, that function only), run it. A function no script of the 22 sessions
  or the new one can reach stays `NOTRUN` in `converted.tsv` with the reason in the `detail` column (which session was tried, what the
  function needs: a mode, a hardware state, an error path).

## Files

- `diffcheck`, `dc.py` -- the driver: resolve, build, run, perturb, mutate. `callee_map.py` -- the one mapping of a ROM callee address to its C
  symbols (dc.py and `callee_symbols_check.py` both use it); `callee_symbols_check.py` -- the static check of that mapping against the production library.
- `record_calls`, `record_calls.py` -- the recording over the sessions.
- `proof.sh`, `proof/` -- the worked example.
- `gen_native.py` (+ `heap_types.spec`) -- the generator of `game/native/types.h`, `native_layout.c`, `native_layout.tsv`,
  `native_raw.tsv`, `native_model.md`; `harness/state_native.c` -- the state module on the generated serializer.
- `core_tests.sh`, `ser_test.c`, `heap_test.c`, `res_test.c`, `tree_test.c`, `nested_test.c` (nested struct arrays on `internal_state`) -- standalone tests of the native state (no game,
  ASan + UBSan); the whole-game acceptance is `tools/refactor/gram.py --native-head`.
- `schedule.py`, `unblock.sh`, `callee_interfaces.py`, `opaque_rules.py`, `pointer_typing.py`, `design_decisions.tsv` -- the conversion schedule and
  the tables it reads (plans/native-conversion.md, "Unblock tables"); `unblock.sh` regenerates them in order.
- `shape_check.py` (+ `shape_check.tsv`, `game/native/shape_check.c`) -- every interior-base shape struct checked against the native storage; `pointer_decided.tsv` -- pointer
  types decided by hand from the code; `sample_test.c` -- SampleSource / SampleBank (game/native/loaders/nl_samplebank.h).
- `placeholder_refs.py`, `naming_worklist.py`, `placeholder_names.py`, `prune_used.tsv`, `prune_keep.tsv`, `naming_worklist.tsv` -- the prune pass of the generator
  (Cleanup step 0). `placeholder_refs.py` reads the AST (libclang of Xcode, nothing downloaded) of every source file that can see `native/types.h` and records, for
  every member, global, type and `NAT_SID_*` of types.h, each file:line that uses it (a use inside a macro body is at the line of the macro definition).
  `naming_worklist.py` turns that into `prune_used.tsv` (every used name: the input of the generator) and `naming_worklist.tsv` (every placeholder name still
  used: `unk_*`, `arr_*`, `heap_*`, `rec*`, `raw_*`, address-named types and globals, offset-suffixed names, with all its file:line, grouped by the subsystem that uses
  it most; the naming lane works it from the top). `gen_native.py` collapses every placeholder member that is not in `prune_used.tsv` (or in `prune_keep.tsv`,
  the same format, by hand) into `u8 _pad_0x<offset>[n]` members, one per run of the bytes they covered; layout, serializer byte coverage and one-home-per-byte are
  unchanged. Refresh after code changes: `python3 tools/native/placeholder_refs.py --out R.json -j 2 && python3 tools/native/naming_worklist.py R.json &&
  python3 tools/native/gen_native.py`. A build error "no member named X" after new code means X was padded: add `field<TAB>STRUCT<TAB>X` to `prune_keep.tsv` and
  regenerate. The same pass collapses a placeholder global (`unk_80...`, `arr_80...`, address-named) that no code names, and whose struct type nobody uses, into raw runs of
  `nat_raw_store` (contiguous bytes, `native_raw.tsv`), and drops the placeholder struct types nothing needs. `prune_check.py` proves the pass layout-neutral (no byte
  loses its home, none gets two). Limit of "no code names it": a pointer the address map resolves into a collapsed global or a pad is a token or a byte home, not a typed
  object; code that dereferences such a pointer without ever naming the storage is found by the Test phase (add the name to `prune_keep.tsv`).
- `harness/dc_main.c` -- the replay engine; `harness/dc_iface.h` -- the state module contract;
  `harness/state_identity.c` -- the identity module.
- `game/runtime/pp_registry.c`, `pp_rt.h` -- the `PP_CALLREC` recorder (off unless built with `PP_CALLREC=1`).

Build directory: `$DC_BUILD` (default `$TMPDIR/native-diffcheck-build`).

## The readability gate

`python3 tools/native/readability_gate.py . [--list N]` counts over every `.c` and `.h` under `game/` (all directories, tests and the generated
`game/native` files included) four things: placeholder identifiers (`unk_*`, address names, `rec<N>`, hex-suffixed names, members named after
their own offset in `native_layout.c` or with an offset-shaped suffix in `types.h`; `_pad_0x<offset>` is the one allowed form), transition bridging
(`pp_thunk_*`, `pp_info_*`, `PPArg`/`PPRet`, `nat_ptr*`, `pp_ld_*`/`pp_st_*`), comments that give raw offsets or ROM addresses (a `ROM: 0x........`
origin line is allowed), and `goto`. It prints the counts per file class (the classes of `end_state_audit.py`) and, with `--list`, the files with
most hits. `end_state_audit.py` stays the gate for address, cpu, dispatch, lit and image.
