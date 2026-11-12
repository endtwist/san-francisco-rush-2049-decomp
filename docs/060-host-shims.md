# 060 — host shims for the ported library's library callees

Workstream "shims". Code: `gamecore/ported/shims/` (shim table, handwritten
shims, generated shims, oracle, smoke test), plus shim-only additions to
`gamecore/ported/Makefile`. Builds on docs/058 (wave 1 port, `pp_call`
dispatch, mipsi oracle) and the wave-2 staging pre-pass (tools/port2/TRIAGE.md).
Ground rules: docs/040 A.2/B.4 — the ROM is ground truth, every shim with a
ROM counterpart is diffed against the ROM routine in mipsi, hardware-only
paths are loud and documented, nothing silent.

## Verdict

| | count |
|---|---|
| unported callees of `libgamecore_ported.a` (distinct addresses in `pp_call` sites of the 928 registered ports, minus the registry) | **113** |
| ... in the static image's library code (libc / libm / libultra / scheduler, 0x80000400-0x8000E8D0) | 33 |
| shimmed now (of the 113) | **31** (all 33 library callees except the two inflate entry points) |
| shim table entries in total (adds 10 internal callees of the shims: memchr, `__isinf`, `__isnan`, 0x80007440, osWritebackDCache, guMtxF2L, guMtxIdentF, 3 interrupt-mask primitives; batch 12 adds sqrtf, a wave-2 musyx callee) | **42** |
| class a (N64-exact on the mirror) / b (bound to gamecore/core) / h (hardware-only, documented) | 31 / 2 / 9 |
| ROM-vs-shim oracle: shims with a ROM routine, PASS | **36 / 36** (33 a+b with differentials; 3 h checked for "writes no RDRAM"; 0 FAIL, 0 UNTESTED) |
| differentials | 7,060 direct (synthetic, on a real dump) + 786 captured real calls (48 dumps, 2,581 parent runs); each run ISOLATED and NATIVE |
| native call chains vs the whole ROM call tree (validation build) | 8 PASS incl. every chain that calls shims (MP_TargetSpeed x2 dumps, menu_save_options, player_cleanup_slots); 2 pure-port chains XFAIL (game ports, not shims); 2 INVALID (ROM context-switches) |
| production smoke test (`make shimcheck`, no mipsi) | 217/217 checks; 8 chains run natively with **0 library stubs** |
| remaining loud stubs | **82**: 2 library (inflate), 10 MusyX engine, 51 game image, 19 overlay — game code owned by other workstreams (table at the end) |

Test: `gamecore/ported/shims/test.sh` (about 15 s oracle + build). Run with
`GC_BUILD_DIR=/tmp/<key>-build`.

## 1. How a shim is reached (dispatch)

```
generated port --pp_call(addr)--> rt/pp_registry.c: hand adapter? registry (928 ports)?
                                   | miss
                                   v
                 pp_unported_call  (production: shims/pp_shim_fallback.c)
                                   |-- shim table hit (shims/shims.c, sorted, binary search)
                                   |     -> class a/b/h entry, counted (pp_shim_calls / pp_shim_hw_calls)
                                   |-- miss -> pp_stub_unported_call = rt/pp_fallback_stub.c
                                         compiled with -Dpp_unported_call=pp_stub_unported_call:
                                         unchanged LOUD stub ("STUB: ... unported callee", 0, PP_STRICT=1 fatal)
```

Nothing in `rt/`, `gen/` or `gamecore/core` is edited. The Makefile change is
the library recipe (shim objects + the renamed stub instead of the plain
stub) and new targets `shimcheck`, `shimoracle`. The validation oracle
(`make oracle`) is unchanged: it still links `rt/pp_fallback_rom.c`, so wave-1
isolation semantics (unported callee = ROM code) are untouched. `test.sh`'s
"production library references mipsi" guard still holds.

Variadic `sprintf` needs the argument count, which the `PPArg` thunk ABI does
not carry, so the table entry has a `vfn(n, sig, args)` form; the fallback
passes `n`/`sig` from `pp_call`.

`gc_rom_sinf` / `gc_rom_cosf` come from `gamecore/physics/helpers.c`
(validated there on 75,023 inputs). `libgamecore_ported.a` therefore needs
`libgamecore.a` (physics) or `$(BUILD)/host/physics/helpers.o` at link time;
`prodcheck`/`shimcheck` link the latter (`SHIM_DEPS`).

## 2. Per-callee decision

ROM identity comes from the disassembly (SFRush2049-decomp `asm/us/nonmatchings/rom/...`, read-only), not from the decomp's names. Several names are wrong; the table keeps the ROM symbol-file name for the address and records the real identity.

Source column: **gen** = mechanically ported from the decomp's byte-matched
C (`PROMOTED`, full-ROM SHA-1 gate) by `shims/gen_shims.py` with the
unmodified wave-1 transform (tools/port/port.py) plus the wave-2 staging
pre-pass; **hand** = written 1:1 from the disassembly in `shims/shims.c`.

| addr | symbol-file name | real identity | class | source | oracle (capture + direct) | notes |
|---|---|---|---|---|---|---|
| 0x800005D4 | osScAddClient | libultra sched | a | gen | 0 + 200 | |
| 0x800013F4 | viUpdateTime | VI frame-time update | a | hand (C not matched) | 0 + 200 | |
| 0x80001578 | viGetTimeToDeadline | | a | hand | 0 + 200 | |
| 0x800015BC | viDeadlinePassed | | a | gen | 26 + 200 | |
| 0x80001F2C | update_viewport | viewport offset + display_update (OSViMode double buffer on the mirror) | a | gen | 0 + 200 | |
| 0x80002730 | memchr | libc | a | gen | 0 + 120 | callee of fcvt |
| 0x80002790 | memset | libc | a | gen | 48 + 120 | |
| 0x80002A64 | modff | libm | a | gen | 48 + 400 | |
| 0x80002BF0 | __isinf | returns 1 for **NaN** (exponent all-ones, mantissa != 0) | a | hand (bitfields) | 0 + 400 | names swapped in the ROM; fcvt relies on it |
| 0x80002C60 | __isnan | returns 1 for **+-Inf** | a | hand | 0 + 400 | |
| 0x80002CD0 | fcvt | BSD `vsprintf(buf, fmt, ap)` | a | gen (+pre-pass) | 48 + 576 | with __ecvt_internal, modf, __round_helper, __write_exponent embedded |
| 0x80004990 | sprintf | | a | hand wrapper -> gen fcvt | 48 + 576 | args laid out as o32 slots in a shadow frame |
| 0x80006A00 | osCreateMesgQueue | | a | hand | 0 + 200 | N64 queue layout on the mirror |
| 0x80006E10 | osSetEventMesgAlt | **osSetEventMesg** (2.0, PRENMI) | a | gen | 0 + 200 | |
| 0x80007270 | osRecvMesg | | a | hand | 48 + 200 | host policy for BLOCK, see 3 |
| 0x80007440 | osSendMesg | **osJamMesg** (insert at head) | a | hand | 0 + 200 | |
| 0x800075E0 | osJamMesg | **osSendMesg** (append at tail) | a | hand | 48 + 200 | 110 call sites |
| 0x80007C40 | strlen | | a | gen | 48 + 120 | |
| 0x80007C68 | memcpy | byte loop | a | gen | 48 + 120 | |
| 0x80007CA0 | osWritebackDCache | | b | core (cache no-op) | 30 + 8 | ROM writes no RDRAM (checked) |
| 0x80008590 | bzero | | a | hand (C not matched) | 0 + 120 | signed length |
| 0x80008630 | __osPiRawStartDma | **osPiStartDma**(mb, pri, dir, devAddr, vAddr, n, mq) | b | hand + core PI | 0 + 8 (descriptor) | see 3 |
| 0x80008730 | sinf | libultra __sinf | a | gamecore/physics | 48 + 400 | |
| 0x800088F0 | cosf | libultra __cosf | a | gamecore/physics | 48 + 400 | |
| 0x80008BB4 | guOrtho | | a | gen | 0 + 150 | guOrthoF embedded |
| 0x80008E50 | guPerspective | | a | gen | 29 + 150 | guPerspectiveF embedded, perspNorm clamp paths covered |
| 0x80008EB0 | guLookAtF | | a | gen | 48 + 150 | |
| 0x800091E0 | guMtxF2L | | a | gen | 48 + 150 | |
| 0x80009394 | guMtxIdentF | | a | gen | 48 + 150 | |
| 0x8000941C | guMtxIdent | | a | gen | 29 + 150 | |
| 0x8000BE50 | osPfsReAllocate | **osGetThreadPri** | a | gen | 0 + 200 | |
| 0x8000D5C0 | osVirtualToPhysical | | a | hand | 48 + 200 | KUSEG/KSEG2 -> TLB: loud, -1 |
| 0x8000E3C0 | sqrtf | libm `jr ra; sqrt.s f0, f12` | a | hand (host `sqrtf`, IEEE) | 48 + 400 | added batch 12 (docs/088): production used to hit the loud stub (return 0) from wave2/musyx func_8001C860 |
| 0x800071D0 | osSetGlobalIntMask | | h | no-op, returns 0 | ROM writes no RDRAM (8) | COP0 Status / MI mask |
| 0x8000C4B0 | __osDisableInt | | h | no-op, returns 0 | ROM writes no RDRAM (8) | COP0 |
| 0x8000C520 | __osRestoreInt | | h | no-op | ROM writes no RDRAM (8) | COP0 |
| 0x80007080 | osStartThread | | h | no-op | not runnable in mipsi (eret) | context switch; the shell runs thread bodies |
| 0x8000BD90 | osPfsChecker_full | **osStopThread** | h | no-op | — | thread state |
| 0x80009450 | __osContBuildPacket | **osContInit** | h | no-op, returns 0 | — | SI/PIF; host input binds at gamecore/input |
| 0x80009F20 | osMotorInit | | h | returns PFS_ERR_NOPACK (1) | — | rumble pak over SI |
| 0x8000A194 | osMotorStart | | h | returns 1 | — | |
| 0x8000A520 | osPfsDeleteFile | | h | returns 1 | — | controller pak |
| 0x800026C0 | inflate_decompress | ROM-offset inflate via PI DMA | **stub** | — | — | deferred, see 5 |
| 0x8000697C | inflate_entry_alt | in-memory inflate | **stub** | — | — | deferred, see 5 |

Every h entry prints `STUB: ... hardware-only ... (docs/060)` once per
address and is counted in `pp_shim_hw_calls`, so it is never silent.

Data addresses used by the handwritten shims (`PPS_*` in `pp_shims.h`) were
taken from the symbol files and are **re-derived by the oracle from the ROM's
own `lui`/`addiu|lw|sw` pairs** in the dump's code (14/14 match).

No libgcc helper is referenced: the transform emits native 64-bit ops
(`-fwrapv`, MIPS-defined div/conversion helpers in `pp_rt.h`), so
`__ll_div` etc. never appear as `pp_call` targets. `strcpy` is not a callee
of any registered port (docs/058 lists it as an untransformable symbol).

### Generator pre-passes (gen_shims.py)

Source-level rewrites so clang/port.py accept the matched C; each is
semantically identical on the paths the game uses, and the oracle is the
judge:

- `lib_34a0` (fcvt): IDO `va_arg` uses `__builtin_classof` -> equivalent o32
  stack walk for 4- and 8-byte types (IDO's tagged-pointer path for register
  float varargs cannot occur: every `ap` is a 4-aligned memory address);
  `DoubleBits` bitfields -> plain struct with `__isinf`/`__isnan` bodies
  removed (handwritten shims); local `enum {OCT,...} base` -> `int`.
- `lib_21f0`, `lib_1050_sdk`: inline `include/m2c_types.h` (anonymous
  `typedef struct` OSViMode/OSSched in a nested header; same upstream gap as
  tools/port2/TRIAGE.md fix 3).
- port.py could not take `osVirtualToPhysical` (`__osTLBLookup` has no
  address), so it is handwritten.

## 3. Host-policy divergences (documented, loud)

- **Blocking message ops.** `osRecvMesg(BLOCK)` on an empty queue,
  `osSendMesg/osJamMesg(BLOCK)` on a full one: the ROM parks the thread and
  context-switches. Single-threaded host (same policy as
  `gamecore/core/os_shim.c`): return -1, `STUB:` note once per queue.
- **Waking a waiter.** When a queue's mtqueue/fullqueue list has a parked
  thread, the ROM pops it and calls `osStartThread` (context switch). The shim
  leaves it parked and says so once per queue. The oracle can only exercise
  queues without waiters (the ROM faults on `eret` otherwise); a mutant that
  pops the waiter survives, by construction.
- **PI DMA (class b).** The N64-visible descriptor (type 0xB/0xC, pri,
  retQueue, dramAddr, devAddr, size, piHandle=0) and the -1 "PI manager not
  started" path are ROM-exact (oracle compares the 0x18-byte `OSIoMesg` and
  the return value; the ROM's post of `mb` to the PI manager command queue is
  stubbed to return 0 in REF because it wakes the PI thread). The DMA itself
  runs synchronously through `gc_pi_dma_to_rdram` (mapped extracted files,
  else the ROM image; unresolved ranges abort loudly) and `mb` is posted to
  `retQueue` immediately — what the PI manager thread does on completion. The
  command queue is not touched. OS_WRITE (cartridge write) is hardware-only.
- **Events.** `pp_shim_post_event(e)` is the host-shell adapter: it sends
  `__osEventStateTab[e].msg` to `__osEventStateTab[e].queue`, exactly what the
  N64 exception handler does; registration is the ROM-exact
  `osSetEventMesg` shim, so the table lives on the mirror.
- **Static data.** fcvt reads its pad/digit tables from the boot segment's
  data (0x8002D4D0..); every shim and port assumes the mirror holds the boot
  segment (true for every dump; a production loader must copy it from the
  ROM, docs/041).

## 4. Validation

`shims/shim_oracle.c` (validation build, links mipsi and every port):

- **One differential**: REF = the ROM routine at the shim's address in
  mipsi; CAND = the shim natively on the same memory; PASS iff all 8 MB of
  RDRAM and the return value are identical and neither side faulted (rt/oracle.c
  model, stacks in scratch). Each differential runs **twice**: ISOLATED
  (callees outside the shim's source file run as ROM code) and NATIVE
  (callees run as shims); both must pass. A REF fault is INVALID, not evidence.
- **Captured real calls**: every distinct (parent, dump) of
  `gamecore/ported/test/cases.txt` (2,581 runs on 48 dumps, fixtures +
  /tmp/m64ctl) with an entry hook on every shim address: real args, real
  memory; up to 4 per shim per dump, 48 per shim.
- **Direct suites** (deterministic PRNG, on race_t1): mem functions at every
  alignment and lengths 0..600 (+ negative bzero lengths); 49 printf formats
  covering every conversion the formatter implements (d i u o x X c s p n %,
  f e E g G, flags `-+ #0`, `*` width/precision, h/l, precision > 39,
  NaN/Inf/denormal/huge doubles, odd-slot doubles, surplus args, invalid
  conversions) via both `sprintf` and `fcvt(buf, fmt, ap-in-RDRAM)`; float
  sweeps for sinf/cosf/modff/__isinf/__isnan over special bit patterns and
  random bits; gu* with random and edge parameters (eye == at, perspNorm
  0xFFFF and clamp-to-1 paths, out-of-range fixed-point); queues with random
  count/valid/first (full, empty, wrap, NULL msg pointer); osSetEventMesg
  with PRENMI and every shutdown/flag combination; scheduler/thread records;
  VI time globals; viewport offsets.
- **Hardware no-ops**: for osSetGlobalIntMask / __osDisableInt /
  __osRestoreInt / osWritebackDCache the claim "the ROM routine writes no
  RDRAM" is checked in mipsi (MMIO dropped, COP0 writes ignored).
- **Chains** (end to end, what production runs): a top-level port run
  natively with `pp_prefer_ports = 1` and shims vs the whole ROM call tree:

| chain | dump | result | native calls |
|---|---|---|---|
| MP_TargetSpeed (AI) | race_t1, ai_live | PASS (69,615 B written) | 2 ports, 2 shim calls |
| menu_save_options (menu) | mainmenu | PASS (1,790 B) | 1,680 ports, 37 shim calls (sprintf "PLAYER %d" ...); 3 game callees run as ROM here |
| player_cleanup_slots | car | PASS | 48 ports, 16 shim calls |
| world_physics_tick | race_t1, ai_live | PASS (10,996 B) | 12 ports |
| players_race_update, hud_render | race_t1 | PASS | 12 / 44 ports |
| physics_collision_test, camera_shake_start | race_t1 | XFAIL: 0 shim calls, a game port differs natively (wave 1; camera_shake_start is a known native diverger in docs/058) | |
| players_frame_update | race_t1, ai_live | INVALID: the ROM wakes a parked thread (eret) | 52 ports, 82 shim calls |

Chains gate only when they make at least one shim call.

**Teeth.** Hand mutants (one at a time, rebuilt, oracle filtered to the
shim): queue send without modulo, jam direction, sprintf double-slot
alignment, `__isinf` polarity, viUpdateTime clamp, extra PI descriptor write,
fcvt default precision, fcvt MAXFRACT, guPerspective perspNorm scale and
clamp, memset fill value: all killed (two initial survivors, double alignment
and MAXFRACT, were closed by adding odd-slot-double and precision > 39
formats). Surviving by construction: popping a parked waiter (path the ROM
cannot run in mipsi).

Evidence level (docs/056): shims with captured real calls are **V1**;
osScAddClient, viUpdateTime, viGetTimeToDeadline, update_viewport, memchr,
`__isinf`, `__isnan`, osCreateMesgQueue, osSetEventMesg, osJamMesg (0x80007440),
bzero, guOrtho, osGetThreadPri and the PI descriptor have direct differentials on
a real dump only (V1 needs a real context; call these V1-direct). ROM branch
coverage was not measured, so nothing is claimed at V2; the mutation spot
checks above are not a V3 sweep.

`shims/test_shims_prod.c` (production: library + core + physics helpers, no
mipsi): table sanity (sorted, entry addresses, no shim shadows a registered
port), functional checks through `pp_call` (the game's own format strings
"PLAYER %d", "%d:%02d.%03d", "%s%s"; queue order send/send/jam; event post;
PI DMA from a mapped host file with the completion message), and 8 chains on
fixture dumps run natively: **zero library stubs, zero undocumented stubs**;
the only loud-stub hits are menu_save_options' three game callees
(0x800C7578, 0x800B4818 audio_bus_mix, 0x800A2504 slot_state_lookup), which
are ported in wave 2 (world, musyx, loop) but not linked into this library.

## 5. Remaining stubs (82)

Not library code, except the inflate pair:

- **inflate_decompress 0x800026C0, inflate_entry_alt 0x8000697C** (static
  library, deferred). The inflate core (0x80004A10-0x800069FC) is 13 unmatched
  functions; it allocates a 0x2EE0 window through game code (0x800CC3C0,
 "sound_play_menu"), streams the source through the PI manager, and keeps
  state in globals. A host zlib binding would reproduce the output bytes but
  not the heap/window/global side effects, so it would not pass the 8 MB
  oracle; and the ROM version cannot run in mipsi (PI thread). Needs either a
  port of the inflate core or a decision to accept an output-only contract
  (validated on output bytes). Reached by InitMaxPath/PrevMaxPath/
  sync_maxpath_to_checkpoint (AI path data) and menu_item_value_get.
- **MusyX static engine** (10): 0x80018E2C, 0x8001FEA4, 0x8001FFF4,
  0x80020174, 0x800201D0, 0x80020274, 0x80020494 are ported in
  gamecore/wave2/musyx (not linked here); 0x800154A4, 0x800202C4, 0x800205E4
  have no port anywhere.
- **Game image** (51): 43 have a wave-2 port (vehicle, ui, world, loop, musyx;
  0x800CCE5C only in ui/unvalidated); 8 have none: 0x8009EBC0
  physics_float_calc (validated hand port in gamecore/physics — needs a
  hand adapter, docs/058 sec 5), 0x800A2378 MaxPathZeroControls, 0x800A2680
  AdjustSpeed, 0x800A2990 drone_set_catchup, 0x800BB9B0, 0x800C7110
  draw_ui_element, 0x800D1CE0 car_setup_confirm (held back as test_prod.c's
  stub probe), 0x800D91A0.
- **Overlays ovl1/ovl2** (19, 0x8038A400-0x803A1EAC): 0x8038A400/0x8038CA24
  (world) and 0x8038F454 (loop) have wave-2 ports; the rest are front-end /
  battle-HUD overlay code (docs/056 waves 8-10).

Linking the wave-2 libraries into `libgamecore_ported.a` (docs/056 sec 5.3
merge path) would retire 53 of these without any shim work.

## 6. Files

```
gamecore/ported/shims/
  pp_shims.h            API: PPShim table, classes, mirror queue primitives, event adapter, PPS_* addresses
  shims.c               handwritten shims + the sorted shim table (41 entries)
  pp_shim_fallback.c    production pp_unported_call: shim table, then the loud stub
  gen_shims.py          generator for gen/ (port.py + tools/port2 stage + pre-passes)
  gen/*.c               GENERATED from byte-matched C (17 files); never edit
  shim_oracle.c         ROM-vs-shim oracle (validation build)
  test_shims_prod.c     production smoke test
  test.sh               regen check + smoke test + oracle
gamecore/ported/Makefile   lib recipe now links shims + renamed stub; targets shimcheck, shimoracle
```

Regenerate: `python3 -B gamecore/ported/shims/gen_shims.py`. Test:
`GC_BUILD_DIR=/tmp/<key>-build sh gamecore/ported/shims/test.sh`.
`gamecore/run_all.sh` does not pick up `shims/test.sh` (two levels deep);
`gamecore/ported/test.sh` can call it — left to its owner.
