# 056 — Remaining-functions plan: every Rush 2049 function into gamecore

Replaces doc 040 §A.5 (three tiers, phase sequencing by feature). That
section predates the matched-C port (doc 058) and the mipsi ROM-vs-C oracle
(doc 041 §4.1), which together change what is cheap. **The bar is
behavioural identity with the ROM, not byte-matching.** A body of any origin
(byte-matched C, non-matching draft, m2c/Ghidra output, register-level T3, hand
C) is accepted once the oracle shows identical 8 MB RDRAM + return value
against the ROM code on real states, with the coverage and mutation evidence
defined in §3. Doc 040 §A.2 and §B.4 (ground rules) still apply unchanged.

Sources: `tools/plan/inventory/{summary.md,functions.csv,reconcile.csv}`
(master list), `gamecore/ported/{STATUS.md,known_failures.txt}` + doc 058
(wave 1), `tools/port2/TRIAGE.md` + `batches/` (wave 2), docs 041 §4, 046,
051, `tools/plan/n64recomp/REPORT.md`, `tools/plan/port_proto/*.json`.
Numbers verified against those files on 2026-11-08 at about 01:05. Waves 1 and
2 were still running at that time, so rows marked ▲ will change.

---

## 1. Totals and current state

### 1.1 Reconciling the four totals

| number | what it counts | source | relation |
|---|---|---|---|
| **2,153** | every entry in `SFRush2049-decomp/data/rom_symbols.json`: boot 681 + boot_tail 1 + main 1,229 + ovl1 193 + ovl2 49 | the public recomp's symbol TOML (docs 034/040) | the recomp's own boundaries |
| **2,126** | the matching repo's ("conveyor") boundaries: static 668 + game 1,216 + ovl1 193 + ovl2 49 | inventory `functions.csv`, which every plan here uses | 27 fewer than 2,153. Static: 682 vs 668, because 11 recomp `jr ra; nop` fragments are folded into the previous function, 3 GSM asm islands and the boot_tail entry lie past the conveyor text end, and the conveyor adds 1 split. Game: 1,229 vs 1,216, because 14 recomp entries fall in conveyor opaque `.blobdata` runs and the conveyor has 1 extra entry |
| **1,471** | doc 040's "game code" = recomp main 1,229 + ovl1 193 + ovl2 49 | doc 040 §A.1 | a recomp number. The conveyor equivalent is 1,216 + 193 + 49 = **1,458** |
| **1,216** | the conveyor's game image only (no overlays); `make progress` reports 929/1,216 matched | decomp `blob_matched.lock.json` | the population that wave 1 ports from |

**Use 2,126 everywhere** (`functions.csv` row = unit of work).
`reconcile.csv` maps every address the two maps disagree on.

### 1.2 Current state, image × state (mutually exclusive, 2,126 rows)

Precedence when a function qualifies for more than one state: a wave 1
verdict, then a hand-validated gamecore port, then T3, then the matching
state. "hand-validated" means `gamecore_state` is validated or
validated-partial in a subsystem STATUS.md. Those claims went through the doc
051 review and fix wave, but the validated-partial rows carry known gaps.

| state | static | game | ovl1 | ovl2 | total | moving? |
|---|---|---|---|---|---|---|
| ported (wave 1) + oracle-identical | 0 | 330 | 0 | 0 | 330 | ▲ wave 1 coverage work |
| ported + oracle-identical **and** hand-validated (two independent implementations agree) | 0 | 45 | 0 | 0 | 45 | ▲ |
| ported, hand-validated, generated port untested | 0 | 18 | 0 | 0 | 18 | ▲ |
| ported, hand-validated, generated port KFAIL | 0 | 1 | 0 | 0 | 1 | |
| ported, oracle KFAIL (known_failures.txt) | 0 | 13 | 0 | 0 | 13 | ▲ |
| ported, untested (no captured context reaches it) | 0 | 510 | 0 | 0 | 510 | ▲ |
| hand-validated, not in wave 1 (non-matched or overlay) | 3 | 18 | 9 | 42 | 72 | |
| T3 register-level translation, validated on the paths covered | 0 | 7 | 22 | 0 | 29 | |
| T3 register-level translation, no validation row | 0 | 0 | 162 | 0 | 162 | |
| byte-matched C, not ported | 397 | 11 | 0 | 0 | 408 | ▲ wave 2 takes the 242 MusyX ones |
| draft / provisional / standalone-match C only | 51 | 98 | 0 | 0 | 149 | ▲ wave 2 |
| no C anywhere (unmatched, no draft, no port) | 217 | 165 | 0 | 7 | 389 | ▲ wave 2 has attempt/m2c sources for most |
| **total** | **668** | **1,216** | **193** | **49** | **2,126** | |

Rollups:

| | count | note |
|---|---|---|
| oracle-identical to ROM on ≥1 real context (wave 1 PASS) | **375** | 330 + 45; doc 058 headline |
| any validated implementation (oracle PASS ∪ hand-validated) | **466** | 375 PASS + 91 hand-validated without a generated PASS (18 + 1 + 72); 136 hand-validated in all |
| wave 1 ported total | 917 / 929 matched game fns | 12 not transformable (STATUS.md "Not ported") |
| wave 1 tested | 389 with a verdict (390 reached by a context) | 375 PASS + 14 KFAIL; 528 UNTESTED |
| wave 2 population | 275 game non-matched + 244 static MusyX (matched/standalone/draft) = **519** | `tools/port2/TRIAGE.md`. The 12 game non-matched functions with a validated hand port are skipped |
| nothing validated, nothing that runs | 389 + 149 + 408 = **946** | before wave 2. About 240 of these are the static non-audio image (libultra/libc/libgcc/boot), which lane D mostly shims rather than ports |

Matching-repo state for reference (`summary.md`): static 399/668 matched,
game 929/1,216, ovl1 0 cartridge-matched (14 standalone), ovl2 0 (8 standalone).

---

## 2. Lanes and decisions

Each lane has one decision and the evidence for it. Lanes run in parallel;
the precedence when two lanes produce bodies for one address is in §5.3.

| lane | scope (functions) | decision | evidence |
|---|---|---|---|
| **A** mechanical port of matched C | 929 game (917 done), + 14 ovl1 + 8 ovl2 standalone matches, + every future decomp match | **Keep, finish by coverage, not by generator work.** Fix the 14 KFAILs with argmaps/overrides; handle the 12 untransformable with a link map + struct-by-value support | 917/929 transformed (98.4 %); 375/390 tested = **96 %** oracle-identical; 0 unexpected FAILs; hand-port cross-check 10/10 agree on 471 differentials (doc 058 §5). Prototype: 914/929 transform, 309/318 PASS (`port_proto/port_all.json`, `oracle_all_results.json`) |
| **B** behavioural port of non-matching C | 519 (wave 2 sets a+b) | **Keep: any C source is an entry ticket; the oracle is the gate.** Source priority matched > draft > provisional > standalone > attempt > m2c > ghidra (TRIAGE.md). One bad source falls through to the next | Wave 1 shows the mipsi oracle catches wrong bodies at the instruction level (14 KFAILs found, including IPA argument bugs no compiler would flag). The doc 051 refutations were all **test-design** failures (untested branches, circular checks, 0-byte writes), never oracle false passes on executed paths |
| **C** hand decompilation | whatever A/B cannot make identical: today 165 game no-C (172 KB), 181 static MusyX unmatched (67 KB) minus what wave 2's m2c/ghidra sources rescue, the ovl2 7, plus B failures | **Last resort, oracle-gated, leaf-first.** Start from the best B candidate and fix it against the disassembly, rather than starting blank. Doc 040's T1/T2/T3 tiers are retired; the tier is now an evidence level (§3) | doc 040 rate 2–6 fns/session for T1. Doc 051: ~155 function-level claims in 10 agent-hours, 21 refuted (~11–14 %) and all fixed in one fix wave |
| **D** libultra / libc / libm / libgcc / boot | 243 static non-audio fns (libultra 155, libgcc 17, inflate 16, boot_sched 23, libc 9, libm 8, render 8, other 7) | **Host shims, not ports**, except where the game's numeric output depends on the exact code (then port and oracle it, as `__sinf/__cosf` already are). See §2.1 for the required set | Only **87** static functions are called directly (`jal`) from the game image (computed from `port_proto/callgraph.json`). The rest are reached only from inside libultra itself (threads, PI/SI managers, exception handling) |
| **E** MusyX audio | CPU engine: 244 static (B) + 181 static unmatched (C) + 143 game audio; RSP: ucode 0x8002A050 (0x1000 B) | **CPU engine through A/B/C like any other code. RSP: write a host mixer from the MusyX v1 HLE algorithm, validated per 192-frame subframe against an RSPRecomp translation of the real ucode used as a dev-only oracle.** Do not ship RSPRecomp output or an HLE port | §2.2 |
| **F** ovl1 front end | 193: 9 T1 validated, 22 T3 validated-paths, 162 T3 mechanical, 14 have standalone matches | **Upgrade T3 → readable C by lane A (14 matches) and lane B (m2c on the ovl1 image), with a three-way oracle: ROM in mipsi vs T3 vs new C.** Hand-write (C) only the big state handlers. Needs the overlay oracle (§5.6) | T3 already executes ROM semantics (`fe_t3_gen.c`, 47,973 lines), so it is a second reference that runs without mipsi. Its coverage is low on the big handlers (0x8038E5DC 22 %, 0x803A1EAC 35 %, frontend STATUS.md). Readability is the gap, not correctness |
| **G** ovl2 battle HUD | 7: 0x8038A408 (1,220 B), 0x8038AA8C (7,812), 0x80391650 (532), 0x80391864 (668), 0x80391B00 (2,380), 0x80392894 (1,872), 0x80392FE4 (1,332), plus game 0x8010C974 (2,636) | **One lane C agent, using the battle workstream's existing mipsi/case harness** (doc 047). 0x80391650 needs a carried-state parameter (s6 kept in a stack spill slot across calls) | The other 42 ovl2 functions are validated by that harness; doc 051 found 1 refutation (scorch_reset, 0-byte writes) and it was fixed |
| **H** readability cleanup | all generated/T3/m2c bodies (~1,500 by the end) | **Separate lane, never on the critical path.** Rewrite a generated body as idiomatic C (struct fields instead of `pp_ld_*` offsets, named locals, loops) as an override, re-gated by the same oracle + mutation. A cleanup may never lower a function's evidence level | The override mechanism exists (doc 058 §4, STALE detection by generated hash). The hand ports cross-check (10/10) shows two implementations can be held identical |
| **I** N64Recomp dev-oracle spike | 1 week, dev-only, outside the product tree | **Optional; do it only when coverage, not correctness, is the bottleneck** (expected after wave 2). Pass criteria in REPORT.md: a native macOS build of n64hub/rush-2049-recomp drives the T1 attract race, and a shadow call of gamecore `car_integrate` vs recompiled `func_800D0424` is byte-identical in 0x80140000..0x80160000 on every call | REPORT.md: the port exists (GPL-3), runs every mode; building our own would cost 4–10 agent-weeks. Payoff: the oracle on **live** state in every mode, which attacks the doc 051 failure class (branches never executed) directly |

### 2.1 Lane D: what the game actually needs from the static image

Directly called from the game image (`jal` targets; pointer calls such as
`*0x8011EAA8` → MusyX `func_80013DEC` are extra):

| group | functions (call sites) | treatment |
|---|---|---|
| messages/threads/scheduler | osCreateMesgQueue (36), osRecvMesg (322), osJamMesg (383), osCreateThread (4), osStartThread (9), osSetIntMask, osSetEventMesgAlt, osScAddClient (4), osCreateViManager | **host shim**: deterministic cooperative scheduler (one host thread, explicit yield points at the ROM's spin loops; the n64hub port needed ~20 such spin hooks). Validate with message-order traces (§3.3) |
| VI timing | viTickStart, viEnableAccum, viDisableAccum, viUpdateTime, viScheduleTick (20), viAddTicks, viGetTimeToDeadline (6), viDeadlinePassed (16), osViGetCurrentFramebuffer, osViGetFramebuffer, osViSetSpecialFeatures | **port + oracle** (game-specific 0x80001350..0x800015BC, not stock libultra; mostly unmatched); backed by a host VI clock |
| display/viewport | viewport_setup, get_tv_offset, apply_display_mode, update_viewport; guOrtho, guPerspective, guLookAtF, guMtxIdent | **port** (matched C; float results matter for rendering) |
| math | sinf (17), cosf (14), modff, fcvt, __floatundisf, __udivdi3, __ashldi3, __muldi3, __setfpcsr | **port** sinf/cosf (done, bit-exact over 75,023 inputs, doc 041). libgcc 64-bit helpers → host C with MIPS semantics. `__setfpcsr` → rounding-mode shim (assert round-to-nearest) |
| memory/string | memset (60), memcpy (83), bzero, strlen, sprintf (12) | **host shim** over the RDRAM mirror (big-endian aware); sprintf must reproduce the ROM's float formatting (oracle it on the HUD/menu number strings) |
| caches/DMA | osWritebackDCache, osInvalICache_full, osInvalDCache, osVirtualToPhysical, __osPiRawStartDma | **no-op / address-translation shim**; PI DMA is served from extracted assets (doc 040 §B.1) |
| decompression | lzss_decompress, inflate_decompress, inflate_entry_alt | **port** (doc 046 already decompiled the LZ; inflate is matched); the ROM file loader then works on real data |
| controller / rumble / pak | osContStartQuery, osContGetQuery, osContStartReadData2, osContGetReadData, __osContBuildPacket, osMotorInit/Start/Stop, osPfsInitPak, osPfsDeleteFile, osPfsRename, osPfsReadWriteFile, osPfsGetFileSize, osPfsFreeBlocks, osPfsChecker_full, osPfsReAllocate | **host shim** with a pak image file (32 KB, real note table format), so the game's own pak code (modes workstream, doc 048) runs unchanged. Test by round-trip with emulator-written pak images |
| audio entry points | 21 static MusyX functions called from game (0x80010840..0x800205E4) | lane E, not D |

Everything else in libultra (exception preamble, `__osDispatchThread`, SI/PI
managers, `__osPfsRWInode`, …) is **not needed** once the shim owns threads
and I/O. These functions stay "shimmed, not ported" in the inventory with a
reason, not "unmatched". Target lane D size: ~90 shims/ports, not 243.

### 2.2 Lane E: MusyX RSP options (doc 046, REPORT.md)

| option | what | for | against | decision |
|---|---|---|---|---|
| HLE port | port mupen64plus-rsp-hle `musyx_v1` to host C | proven: decoded samples bit-exact vs it for all 195 samples (doc 046 §4); n64hub uses it | **GPL-2.0+**; it is community reverse engineering, not the ucode, so "identical to ROM" is unproven (doc 051 downgraded exactly this claim) | reference only, never copied into gamecore |
| RSPRecomp translation | translate the real ucode (`musyx.toml`: text 0x2AC50, size 0xF34, IMEM 0x04001080) to C | the only path that is the ROM's own algorithm; gives doc 046 the non-HLE ADPCM reference it lacks | generated vector-unit C (unreadable, not "decompiled"); RSPRecomp tooling is MIT, but n64hub's config/glue is GPL-3 | **dev-only oracle** (lane I tree), never shipped |
| reimplementation | readable host mixer written from the algorithm (resample LUT, envelopes, base volumes, cc0/e50 subframes, delay, interleave) | readable, licence-clean, Swift/CoreAudio friendly | must be proven identical | **ship this**, gated per 192-frame subframe against the RSPRecomp oracle on the SFD voice lists captured from RDRAM (inputs are in RDRAM, so they are capturable) and against AI-buffer captures from an LLE emulator run |

The CPU side (SoundMacro VM, sequencer, voice allocation; `func_80013DEC` and
callees) is ordinary MIPS code: lane B (244 with C) and lane C (181
unmatched; 146 have Ghidra/m2c text per TRIAGE.md). Its output is the SFD
voice list in RDRAM, so the standard oracle reaches it. Validation of the
whole chain: game state → CPU engine (oracle) → SFD bytes (oracle) → host
mixer (subframe compare) → AI PCM.

---

## 3. Validation standard

### 3.1 Evidence levels (replaces T1/T2/T3 as the label in STATUS files)

| level | name | requirement |
|---|---|---|
| V0 | compiles | builds in `libgamecore_ported.a`; production smoke links; no mipsi symbols |
| V1 | oracle-identical | ≥1 real context; every differential byte-identical (8 MB RDRAM + return), neither side faulted (doc 058 PASS) |
| V2 | covered | V1 + ROM-side **branch coverage ≥ 80 %** of conditional branches in REF (PC hooks in mipsi, as in doc 041 §4.1), contexts from **≥ 2 distinct dumps**; every unexecuted branch listed with a reason |
| V3 | mutation-proven | V2 + **executed-line mutation kill rate ≥ 80 %**, survivors classified (equivalent mutant / below float resolution / unreachable) |
| V4 | readable | V3 + lane H rewrite (or hand port) re-gated at V3 |

Gameplay-critical subsystems (physics, race, track collision, AI, battle
rules, stunt scoring) need **V3 with 100 % branch coverage or synthetic
variants for each missing branch** (doc 041's documented-edit variants:
594–2,442 cases per function, 22/23 mutants killed). Draw/UI/menu code can
ship at V2. Nothing is called "validated" below V1, and nothing below V2 is
counted toward "done" in §6.

### 3.2 Why these thresholds (measured)

| measurement | value | source |
|---|---|---|
| prototype mutation, all mutants | 101/193 killed = **52 %** over 25 functions | `port_proto/mutation_results.json` |
| prototype mutation, mutants on executed lines | 101/155 = **65 %** | same; 38 mutants sat on lines no oracle input executed |
| functions with 100 % kill | 3/25 (func_8009E820, pool_linked_list_init, validate_and_call) | same |
| worst | sound_handles_clear 0/8, func_80095EF4 1/8, func_800B9F60 1/8, func_800E23A4 1/8 | same |
| doc 058 spot check | 1/6, 2/6, 3/6 (func_800B9F60, world_gravity_apply, math_utility) | doc 058 |
| prototype ROM branch coverage | aggregate **46.5 %**, median 50 %; region coverage 57.1 %; 82/318 fully branch-covered | `oracle_all_results.json` `branch_cov`/`region_cov` |
| doc 041 physics (designed variants) | 22/23 killed (96 %), all listed branches executed | doc 041 §4.1 |
| doc 051 refutations | 21 of ~185 claims; **every one** was an unexecuted branch, a circular check, or a 0-byte write | doc 051 |

So V1 on captured inputs alone covers about half the branches. 80 % is
reachable with mode captures plus direct cases. The physics work showed that
designed variants reach ~100 %. The recurring doc 051 failure was claiming
whole-function validation from partial execution; V2/V3 make the coverage
number part of the claim.

Extra rule from doc 051: a differential in which REF writes **0 bytes** and
returns a constant does not count toward V1 unless the function's contract is
"no effect on this state". `status.py` should flag functions whose every
differential is 0-byte.

### 3.3 Where the oracle cannot reach

| domain | why the oracle can't | test instead |
|---|---|---|
| RSP audio mixer | RSP code, not R4300 | per-subframe compare vs RSPRecomp oracle on captured SFD lists; AI-buffer PCM vs LLE capture (no LLE plugin installed yet, doc 046) |
| RDP / display output | gamecore emits DLs into RDRAM; the oracle **does** compare those bytes | DL bytes: oracle (good). Pixels: Metal renderer vs emulator screenshot (existing pixel checks, docs 042/049) |
| threads, scheduler, message queues | mipsi runs one function, no interrupts or `eret` (credits_scroll KFAIL is exactly this) | host scheduler trace vs emulator trace of osSendMesg/osRecvMesg order per frame (m64core-dbg exec breakpoints); whole-frame RDRAM compare at frame boundaries |
| timing | VI retrace count, ticks per frame (the player car steps twice per frame, AI once; doc 051 track) | frame-sequence compare: consecutive emulator frames (FrameCallback modulus 1) vs gamecore N-frame run from the same start state |
| controller / pak / rumble | SI hardware | shim round-trip tests; pak image byte compare vs emulator-written `.mpk` |
| overlay load / DMA | PI DMA from cartridge | loader output compared with resident ovl bytes in RDRAM dumps |
| whole-game drift | per-function identity does not prove the composition | **frame-level oracle**: run the production lib (no mipsi) for N frames from a savestate's RDRAM, compare the full mirror with the emulator's dump at frame N (masking framebuffers/audio buffers). Lane I adds the same on live state |

---

## 4. Ordered worklists (one agent wave each)

A wave = up to 10 agents for about 1 hour, each with an independent skeptic
reviewer (the doc 051 pattern), followed by a fix wave if anything is refuted.
Filters are over `tools/plan/inventory/functions.csv` (`F`) joined with
`gamecore/ported/STATUS.md` oracle column (`S`) and `tools/port2/batches/*.txt`.
Within every list: **leaf-first** (`call_depth` ascending), callees in the
list before their callers, so a caller's oracle run exercises ported callees
in native mode (`PP_NATIVE=1`).

### 4.1 First, the moment waves 1 and 2 land (one coordinator pass, not a wave)

1. Re-run `build_inventory.py`. Extend it to join the wave 1 `report.tsv`
   and the wave 2 verdicts into new columns: `port_origin`
   (gen/override/behavioural/hand/t3), `oracle` (PASS/KFAIL/FAIL/UNTESTED),
   `branch_cov`, `kill_rate`, `level` (V0–V4). After that, every worklist
   below is a one-line filter.
2. Merge path (§5.3): promote wave 2 V1 bodies into gamecore/ported, so
   one registry and one test.sh cover both waves.
3. Copy `/tmp/m64ctl` dumps into durable storage (`harness/m64ctl/` or
   LFS). About half the oracle case lines depend on it (doc 058: 2,652 of
   5,273 skipped without it; 371 PASS without vs 375 with). Losing /tmp
   loses evidence.
4. Freeze a baseline: `gamecore/run_all.sh` green, record the numbers in this
   doc's §1.2 (date-stamped), pin the decomp commit sha in `manifest.json`.

### 4.2 Waves, in order

| # | wave | lane | worklist filter | size | done when |
|---|---|---|---|---|---|
| 1 | **Mode captures** (coverage tooling §5.1) | A | n/a: produce savestates + entry dumps for every mode in §5.1 | 10 agents × 1–2 modes | ≥ 1 full dump + entry-context set per mode; discover.py re-run |
| 2 | **Untested → V1, gameplay half** | A | `F.image=game ∧ S.oracle=UNTESTED ∧ F.subsystem ∈ {physics, race, track, ai, camera, objects, modes, input}` | 31+15+11+16+9+24+14+6 = 126 | each function PASS or KFAIL with reason |
| 3 | **Untested → V1, rest** | A | `S.oracle=UNTESTED ∧ subsystem ∈ {audio, frontend, game_loop, render, memory_res, inflate, effects, math, hud, multiplayer, battle}` + split `unknown` (211) by call graph first | 65+50+31+15+11+7+2+4+2+2+2 + 211 = 402 | same |
| 4 | **KFAIL + untransformable** | A | the 14 lines of `known_failures.txt` (5 IPA-ARGS → per-parent argmaps; 4 IPA-CALLEE → port the callee; 5 UNDIAGNOSED) + the 12 STATUS "Not ported" (link map for strings/static locals, struct-by-value) | 26 | known_failures.txt empty or each line diagnosed; 929/929 ported |
| 5 | **Wave 2 fix wave** | B | wave 2 FAILs per batch (`batches/{vehicle,ui,world,loop,musyx}.txt` × oracle FAIL) | ▲ (estimate 30–60 % of 519) | each FAIL → next candidate source, or handed to lane C with the diff |
| 6 | **Lane D shims** | D | §2.1 table (87 direct targets) | ~90 | production lib runs one frame from a race dump with zero loud stubs in the lane D set |
| 7 | **Overlay oracle + ovl1 matched** | F | build §5.6; then `F.image=ovl1 ∧ match_state=matched-standalone` (14), `F.image=ovl2 ∧ match_state=matched-standalone` (8) | 22 + tooling | overlay oracle PASS on menu/battle dumps |
| 8 | **ovl1 behavioural, leaf half** | F | `F.image=ovl1 ∧ gamecore_state=t3-mechanical`, lowest `call_depth` first (ovl1 has 80 leaves) | ~80 of 162 | V1 three-way (ROM = T3 = C) |
| 9 | **ovl1 behavioural, handlers** | F/C | rest of ovl1 t3-*, hand-writing 0x8038E5DC, 0x803A1EAC, 0x8038CD14, 0x803A5948, 0x8039EF08 (the >4 KB ones) | ~100 | V2 on the menu flows of §5.1 |
| 10 | **ovl2 + battle main** | G | `F.image=ovl2 ∧ gamecore_state=not-ported` (7) + 0x8010C974 | 8 (one or two agents; can ride along with any wave) | V2 on battle_k* dumps |
| 11 | **Lane C, game, by subsystem** | C | `F.image=game ∧ level<V1` after waves 2–5. Today's no-C pool by subsystem: unknown 89 (98 KB), frontend 12, audio 13, physics 10, game_loop 7, ai 5, modes 6, render 6, race 6, input 4, camera 3, objects 3, effects 2, battle 1, track 1 | ≤168 (fewer after B) | V2; gameplay-critical V3 |
| 12 | **MusyX CPU engine, C residue** | E/C | `F.image=static ∧ subsystem=audio ∧ level<V1` (181 unmatched today; 157 called, 14 no-ref) | ≤181 | SFD voice list byte-identical over a song + SFX capture |
| 13 | **RSP mixer** | E | host mixer + RSPRecomp dev oracle | 1–3 agents | per-subframe identity on ≥3 songs + engine/SFX captures |
| 14 | **V2 → V3 sweep, gameplay-critical** | A/B/C | `level=V2 ∧ subsystem ∈ {physics, race, track, ai, battle, modes}` | ~300 | kill ≥ 80 % executed lines, 100 % branches or variants |
| 15+ | **Readability** | H | `port_origin ∈ {gen, behavioural, t3} ∧ level ≥ V3`, prioritised by how often humans touch the code (physics, race, menus first) | open-ended | V4 |

Lane I (spike) fits between waves 5 and 6 if wave 2/3 coverage stalls below
V2 for more than ~25 % of functions.

### 4.3 Ordering rules

- Coverage before porting: wave 1 already proved porting is cheap; 528 of 917
  ported functions are blocked only on inputs.
- Leaf-first inside a wave. Subsystem-first across waves, so a reviewer
  can reason about one data structure (car struct, road graph, menu
  element list) at a time.
- The 330 `unknown`-subsystem game functions get labels first (label
  propagation over the call graph, as TRIAGE.md already does for wave 2).
- `no-ref-found` functions (game 275, static 71, ovl1 64, ovl2 9) go last
  in every list. They are ported (completeness), but only after an emulator
  exec trace across all §5.1 modes shows whether the game ever runs them.
  Never-executed functions are labelled `unreached` and capped at V1/V0,
  with that fact recorded.

---

## 5. Tooling to build

| # | tool | what | owner lane | exists? |
|---|---|---|---|---|
| 5.1 | **Mode coverage capture** | scripted emulator runs (m64ctl input scripts + savestates) for: boot/title/attract, every ovl1 screen (main, players, mode, track, car, options, records, circuit, pause, results), each of 6 race tracks × 1–4 players, circuit, practice, ghost record + replay + pak save, stunt arenas STUNT1–4, OBSTACLE1, 8 battle arenas (DM7/8 need the unlock), credits, cheats/unlocks, debug menu. Per run: full RDRAM dumps at N frames and an **exec trace of function entries** (m64core-dbg) → "functions the real game executes per mode" | A | partial: `gamecore/ported/coverage/{1,2,3}` (m64cov emulator build, survey_all, discover2) is being built right now |
| 5.2 | **Entry-state generator** | instead of the zero-arg survey: exec breakpoint at a target's entry in the emulator → dump GPRs/FPRs + 8 MB RDRAM → oracle case with real args (removes the IPA-ARGS class, since the args are the ROM's real registers). Plus a **variant generator**: documented single-field edits that flip an unexecuted branch (doc 041 style), each listed in the case file with its edit | A/C | no |
| 5.3 | **Merge path wave 2 → gamecore/ported** | `gamecore/ported/behav/<name>.c` (origin `'b'`) generated by tools/port2 from the winning candidate; `gen_all.py` adds registry entries for non-matched addresses. Dispatch precedence: **hand port > override > behavioural > generated**. The same STALE-hash rule applies to the candidate source. One `known_failures.txt`, one `test.sh` | B | no (tools/port2 lists 3 upstream port.py fixes: `-I <src dir>`, m2c prelude, `--extern-all`) |
| 5.4 | **Coverage + mutation in the oracle report** | mipsi PC-hook branch coverage per function into `report.tsv`; `mutate.py --sample` nightly on a rotating 5 % of PASS functions; levels V0–V4 computed by `status.py` | all | coverage in prototype (llvm-cov, C side); ROM-side PC hooks in physics oracle only |
| 5.5 | **Frame-level oracle** | production lib runs N frames from a savestate RDRAM; mirror compared with emulator frame N, masked | integration | no |
| 5.6 | **Overlay oracle** | mipsi image = static+game code + the resident overlay bytes from an ovl1-resident (menu) or ovl2-resident (battle) dump; registry keyed by (overlay id, addr) because ovl1 and ovl2 share VRAM 0x8038A400 | F/G | battle harness has an ovl2 variant; frontend T3 harness has its own |
| 5.7 | **CI** | `gamecore/run_all.sh` (fixtures-only, deterministic, < 5 min) on every change; nightly job with the durable dump set + mutation sample + inventory refresh; Linux build (written for, never tested, doc 051); fails on: unexpected FAIL, a level decrease, mipsi in the production lib, a STALE override | all | run_all.sh + ported/test.sh exist; no CI runner |
| 5.8 | **Inventory as the single ledger** | `functions.csv` gains the §4.1 columns; this doc's §1.2 table becomes a generated section of `summary.md` | coordinator | generator exists |

---

## 6. Throughput and the "everything done" estimate

### 6.1 Measured rates in this project

| activity | measured | rate |
|---|---|---|
| wave 1 prototype (port_proto) | ~1.6 h (file mtimes 23:22→00:57), 914/929 transformed, 309/318 PASS | — |
| wave 1 production (tools/port) | ~1 h on top of the prototype; 917 ported, 390 tested, 375 PASS | **~350 ports/agent-hour; ~150 V1/agent-hour**, limited by contexts |
| oracle runtime | `test.sh` ~2 min + 10 s build; `regen.sh` ~70 s | not a bottleneck |
| doc 051 parallel wave | 10 agents × ~1 h; ~185 claims (~155 function-level, 30 content items); 21 refuted (~11 %) | **~15 claimed/agent-hour, ~13 surviving** |
| doc 051 fix wave | 7 areas + reviewers, ~1 h; all 21 addressed (18 fixed, 3 downgraded), 1 reviewer rejection | review + fix ≈ +60–100 % of the wave cost |
| doc 040 T1 hand decomp | 2–6 functions per session | slow tail (big functions, FPU, IPA) |

### 6.2 Remaining work, sized

| lane | units | assumed rate | agent-hours |
|---|---|---|---|
| A coverage (528 untested → V1, then V2) | 528 + V2 lift on 917 | coverage-limited: 2 capture waves + 2 porting waves | 30–50 |
| A fixes (14 KFAIL + 12 untransformable) | 26 | 5–10 / agent-hour | 3–6 |
| B (519 candidates) | 519 | wave 2 measuring now; assume 40–70 % reach V1 | 15–30 incl. fix wave |
| C (game residue + MusyX residue + B failures) | 150–350 | 5–13 validated/agent-hour incl. review | 25–70 |
| D shims | ~90 | 15–30 / agent-hour (stock APIs) | 4–8 |
| E RSP mixer | 1 component | — | 10–30 |
| F ovl1 | 193 (184 T3 upgrades + 9) | B-like for leaves, C-like for handlers | 15–40 |
| G ovl2 | 8 | C rate, big functions | 2–6 |
| V2 → V3 sweep (gameplay-critical) | ~300 | variant design is the cost | 20–40 |
| **total to "every function ≥ V2, gameplay-critical V3"** | | | **~125–280 agent-hours** |
| H readability | ~1,500 | open | not on the critical path |

At 10 agents per wave and about 1.5 waves of wall-clock per wave (review + fix),
that is **13–28 waves**. At 2–3 orchestrated waves per day, that is
**~1–3 weeks of calendar time in the best case and 3–6 weeks realistic**,
because of capture-dependent stalls, RSP work, and integration surprises.

Honest caveats on the range:

- The low end assumes wave 2 rescues most non-matched functions. If drafts
  pass at ~30 %, lane C grows by ~150 functions, which adds ~15–30
  agent-hours.
- "Every function" includes ~350 `no-ref-found`/`called-by-unreached`
  functions. Those that no mode trace executes can only reach V1/V0 on
  synthetic contexts, so "everything at V2" is **not achievable** for them by
  definition. The done-criterion is "every executed function ≥ V2; every
  unexecuted function ported, labelled `unreached`".
- Coverage, not porting, has been the bottleneck at every step so far
  (prototype 46.5 % branch coverage). If wave-1-of-§4.2 captures disappoint,
  run lane I.

---

## 7. Coordination with SFRush2049-decomp

| rule | how |
|---|---|
| **Read-only, always** | no writes, no `make`, no state-changing git; `git status --no-optional-locks` only; Python with `-B` (the inventory agent's discipline). Never run tools whose working directory is inside that repo |
| their matches flow into lane A automatically | `tools/port/regen.sh` reads `blob_matched.lock.json`; a newly matched function regenerates as `gen` and is oracle-tested. If a lane B/C body already exists: keep the one with the higher evidence level; on a tie prefer the generated one (provenance = their byte-match), and move a hand/behavioural body to an override only if it is more readable (lane H) |
| overlays | their `cloud/matches/ovl_a|ovl_b` standalone matches (14 + 8) are lane A inputs as soon as §5.6 exists; we do not wait for their cartridge path |
| pin and record | record the decomp commit sha in `gamecore/ported/gen/manifest.json` and in inventory output; a regen against a new sha shows a diff of changed function bodies |
| no reverse flow without the user | our behavioural C, oracle findings (e.g. IPA argument registers, misnamed symbols such as `audio_channel_alloc` = race road length) could help their matching work. Hand them over only as a document the user chooses to pass on, never by touching their tree |
| avoid duplicate effort | lanes B/C should not target functions their frontier is actively matching (`cloud/work/frontier/` read-only check before assigning a lane C list) |

---

## 8. Risks and open questions

| # | risk / question | impact | mitigation / owner decision |
|---|---|---|---|
| 1 | **Licensing.** n64hub/rush-2049-recomp, N64ModernRuntime and RecompFrontend are GPL-3; mupen64plus-rsp-hle is GPL-2+; bryantmh/rush2recompiled has no licence (facts only). **The rebuild repo has no LICENSE file** (checked) | a GPL-derived file in gamecore makes the product GPL if distributed | keep lane I and any RSPRecomp/HLE code in a private tree outside the product; never copy HLE code into gamecore; ask the owner to pick a licence for the rebuild. **Open question:** does `gamecore/audio`'s ADPCM decoder (doc 046) derive from rsp-hle code or only from comparison? Audit before shipping |
| 2 | **Mac app integration gap.** `Rush2049-Mac` references no gamecore at all (no hit in Package.swift/Sources/build.sh); `Sources/RushPhysics` still has every upstream physics error listed in doc 041 §3.2 (integrator 16-timer clamp, AI floor/cap, host sinf/cosf) | the playable app runs pre-fix physics, and no wave's output reaches the player | schedule an integration lane right after §4.1: link libgamecore.a + libgamecore_ported.a, replace RushPhysics, drive the frame from the ROM's own game loop. Otherwise 2,126 validated functions never run |
| 3 | **Determinism for online play** (later goal) | rollback/lockstep needs bit-identical frames across machines | favourable: everything runs on an 8 MB mirror (snapshot = memcpy), `-ffp-contract=off`, MIPS-defined float→int, `-fwrapv`. Must hold: no host libm in gamecore (sinf/cosf already ROM ports; audit `sqrtf`, `atan2`), no FMA, a deterministic cooperative scheduler (lane D), no uninitialised reads (one known: 0x8038D054 spark type > 3), no host-time dependence. R4300 flush-to-zero not modelled in mipsi (doc 041): define one behaviour and test it. Add a cross-arch (arm64 vs x86-64 Linux CI) frame-hash test |
| 4 | the oracle itself is unverified against consecutive emulator frames (doc 051 battle open item) | a mipsi bug reproduced bit-for-bit by a port would hide | frame-level oracle (§5.5); lane I shadow calls are an independent reference |
| 5 | coverage illusion | V1 ≠ validated; the doc 051 failure mode | V2/V3 levels; 0-byte-differential flag; reviewers must re-run mutations |
| 6 | IPA / -O3 group calling conventions | 9 of 14 KFAILs | entry-state generator (§5.2) captures real registers; per-parent argmaps |
| 7 | static same-file callee copies bypass hand ports (doc 058 §9) | a caller can be "PASS" using a stale copy of a callee later overridden | already handled for overrides; extend to behavioural/hand entries (`--extern-all`) |
| 8 | `/tmp` evidence | ~50 % of oracle case lines (2,652/5,273) and the modes workstream savestates live in /tmp | §4.1 step 3 |
| 9 | ovl1/ovl2 share VRAM 0x8038A400 | wrong-overlay dispatch | registry keyed by overlay id; loader state from the ROM's module loader (0x800A0FA0/0x800A1288, not ported yet) |
| 10 | subsystem labels are guesses (330 game `unknown`; 420 static "audio" from an address range that includes libultra) | mis-batched waves | label propagation before each wave; labels never decide validation |
| 11 | RSP mixer has no non-HLE reference yet | lane E could converge on HLE behaviour, not the ROM's | RSPRecomp dev oracle; LLE plugin capture (needs a download: ask the user) |
| 12 | wave 2 numbers unknown at time of writing | §6 range could shift | re-run §4.1 and rewrite §1.2/§6.2 from the ledger when wave 2 reports |

**Open questions for the owner:**

1. Licence for rush-2149-rebuild (decides whether lane I and any RSP HLE work can ever touch the product tree).
2. Approve the lane I spike (1 week, private, GPL-3, outside the repo)?
3. May an LLE RSP plugin (cxd4 / parallel-rsp) be downloaded for audio ground truth?
4. Is the shipping bar "every executed function ≥ V2" or "everything V3"? (§6 differs by ~40 agent-hours.)
5. When should integration into Rush2049-Mac happen: now, with the pre-fix physics replaced first, or after lane A coverage?

## 9. Owner decisions (2026-11-08)

- **Bar: total decompilation, correct game.** Every one of the 2,126 functions is decompiled and validated; no stubs, gaps or stand-ins in the shipped build. "Playable" is not a milestone. This answers open question 4: the strictest level (V3) applies to everything, including functions no captured state reaches (validated on synthetic / perturbed states run identically through ROM code and C).
- Interim stand-ins are allowed only as labelled scaffolding with a tracked removal item; a mode or feature is not "done" while any function it reaches is stubbed or below V3.
- Hardware-level code (libultra VI/PI/SI/AI drivers) becomes exact platform equivalents validated against reference captures, because literal N64 hardware code cannot run natively.
- **Audio: high-level mixer.** The CPU-side MusyX engine (sequencer, voice allocation, envelopes, Doppler, engine sounds) is fully decompiled at V3; the RSP microcode stage is replaced by a high-level C mixer synthesising directly from voice state (ADPCM decode, resample, volume/pan, mix) at native output rate (e.g. 48 kHz, better resampling). Validated against emulator audio captures within tolerance (timing, pitch, envelopes), not sample-exact. No LLE RSP plugin download needed; GPL HLE plugin output may be used as a comparison reference only, never copied.
- **Graphics: high-level translation** (RT64 / GLideN64 style), not a pixel-exact LLE RDP. The game's own F3DEX2 display lists are interpreted and mapped onto Metal pipelines (combiner -> generated shaders, TMEM -> texture cache, blender -> blend state), enabling high resolution and widescreen. Validation is visual/structural equivalence against emulator frames (same draws, geometry, textures, combiner results within tolerance), not pixel identity. RT64 (MIT, lists Metal/macOS) is a candidate to reuse or study.
- Audio lane approved (high-level mixer; the earlier LLE RSP plugin download is no longer needed).
- **No N64Recomp trial (lane I dropped).** The existing GPL-3 recomp stays a facts-only reference; validation uses the mipsi ROM-vs-C oracle and emulator captures.
- Emulator RAM dumps are archived durably in `dumps/m64ctl/` (copy of /tmp/m64ctl); tests should prefer that path.
- **Assets: plan around extracted textures and models.** The high-level renderer is designed for asset substitution from day one. Textures: every decoded texture gets a key (hash of source texels + palette + format/size + tile state, per tile) shared with the extraction tools; a pack folder (`packs/<name>/<key>.png`, any resolution) overrides it. Models: Rush 2049 draws named objects (OBJS: `CAR3FRAME1`, `TRACK1L54086`, `WHEELWHEEL1_LOD`...), so the renderer maps each draw back to its object name and LOD and can substitute an extracted/enhanced mesh (GLB) per object, keeping the game's own transforms, culling and LOD choice. Extracted assets therefore stay first-class and must be correct (multi-tile textures, palettes, mips).
- **One resources folder, no ROM step, no override layer.** The app reads everything from a single resources folder; there is no first-launch ROM unpacking and no separate override folder. Swapping an asset means replacing its file in that folder. Contents: (1) the game's data resources the decompiled code loads into the RDRAM mirror (road, routes, placement tables, strings, audio banks, code-image data), served by the platform layer behind the resource loader 0x80097164 by resource id; (2) extracted textures (PNG, keyed per tile) and models (GLB, keyed by OBJS object name + LOD) that the renderer draws. Rule: no ROM-derived data compiled into gamecore — hand ports read tables/constants from the mirror; a test scans gamecore for ROM-derived literal tables. The repo's assets/ and dumps/ are development-only.
- **Playable-first (2026-11-08).** Next milestone: the decompiled game boots from its own main loop and runs title -> menus -> race/battle/stunt/obstacle -> results with live rendering from its own display lists, music/sfx and controls, without the app bridge. Path: (1) merge/integration pass (single registry owner, resolve conflicting ports, one build dir, full test run with sane timeouts, one trusted count) — first and alone; (2) port the main-loop spine (boot thread, scheduler, game-state dispatch 0x800FD464, per-frame update), host provides only VI tick, pad, resource loading, frame/audio presentation; (3) stub-hit-driven worklist from the production build's stub sink, metric = how far each mode gets before its first stub; (4) live renderer fed by the ported DL builders + render interpolation; (5) audio thread + remaining MusyX engine. V1-level ports may run for playability (oracle as regression net, fault guard on); nothing invented — unported = stub hit to fix. V3 hardening continues as a parallel track.
- **Arcade reference source: rushtherock (2026-11-08).** `historicalsource/rushtherock` (SF Rush: The Rock arcade source, the engine generation before 2049) is cloned read-only at `../rush-2149-reference/rushtherock` (outside this repo, never committed). Use it for names, struct-field meanings and intent (resurrect.c respawn, drones.c/maxpath.c AI, checkpoint.c, drivetra.c/tires.c/mdrive.c physics, road.c/world.c, hud/menus/select/attract). It is NOT ground truth — the ROM oracle decides correctness — and it has no licence: take facts and names only, never copy its code into gamecore or this public repo.
- **Standalone, no ROM, no snapshots (2026-11-09, owner):** the decomp must stand on its own. At runtime the app needs no ROM file and no RAM snapshots: everything comes from the decompiled code plus the resources folder (extracted, documented-format files). Snapshot starts are replaced by the game's own boot/setup code as the top priority. Code images are not shipped; their data sections (tables, strings, initial values) become extracted resource files. Every cartridge (PI DMA) read the game makes is served from a named resource, never by ROM offset into a ROM image. The ROM remains a development-only tool (extractors, oracle tests). The extracted game-data resource files ARE committed to the public repo (owner, 2026-11-09), so a clone runs as is; RAM dumps, ROMs, disc images and screenshots stay excluded.
- **EMPTY functions count as done (2026-11-11):** a function whose ROM body is exactly `jr ra; nop`, whose C port body is empty, and where no caller reads v0/f0 after the call (disassembly scan of every call site) is classed **EMPTY (verified)** — its own class, not V3 (no mutation sites), but counted with V3 toward the "done" bar and excluded from VACUOUS in every report. Implemented in batch 11: `tools/port/empty.py` (ROM bytes from the cartridge image, C body of the registered port, scan of every `jal` site in boot / game / ovl_a / ovl_b, recursively through callers that return v0 / f0 untouched, plus every `jalr` site when the address is taken), joined by `tools/port/report.py` (EMPTY and "done = V3 + EMPTY" columns, the disqualified jr-ra-nop list) and `tools/coverage/reachmap.py` (class EMPTY, not a gap); counts in docs/070.
- **One renderer (2026-11-11):** remove the original extracted-mesh view from the app; the live renderer (the game's own display lists executed by the high-level Metal renderer) is the only view. Per-object model/texture replacement and draw-time interpolation stay (they live in the live path). Self-tests that only exercise the old view are retired or ported to the live path.
- **0x800C00E0 at V3 (2026-11-11):** accepted under the existing pp_call argument-count exclusion rule (82.8 %; 79.6 % without it).
- **App cleanup (2026-11-11):** move `Rush2049-Mac/Resources/meshes/` out of the app's resources into the content tools' tree (the app no longer reads it; `tools/content*` and `test_content.py` do); delete `Rush2049-Mac/Legacy/` (not compiled, not needed). Done in the batch 12 integration pass.
- **Arcade cut courses published (2026-11-11):** `assets/arcade_cut/` (decoded arcade TRACK8 "San Francisco loop" and DEV/TRACK8 "Isle of Man–style" courses, docs/092) is committed to the public repo; raw `.rom` files never are. Owner goal: make both playable in the rebuild as opt-in extra tracks (non-original content).
- **Hardware-only branches (2026-11-11):** a branch outcome that depends solely on a hardware status the emulator never produces (PI/SI error bits, DMA-busy waits), or an explicit trap whose triggering condition is **provably unreachable** (e.g. a divide-by-zero check whose divisor is a constant, guarded or range-limited on every path; a data-dependent trap check is not HWONLY), is tagged **HWONLY**, shown mechanically where possible (dependency trace to a hardware register/status, or a proof of unreachability written into the row) or with a written reason. A tagged outcome the oracle covered is never kept. Tagged outcomes leave the branch-coverage denominator and mutants inside those arms leave the mutation denominator; everything else must still meet the 80 % bars. Reports show "V3 (n HWONLY excluded)" and one file lists every exclusion. Prefer forcing the status in the oracle (poke the error bit, compare against the ROM) where cheap; exclude only where it is not. Done in the batch 12 integration pass and narrowed to provable rows by its audit (docs/070: `tools/port/hwonly.py`, `tools/port/data/hwonly.tsv`; the fe10 gfx-task wait is forced in the oracle instead, `spin=N`).
- **Boot path is the default (2026-11-11):** the app starts with the game's own power-on boot and menus (formerly opt-in `RUSH_BOOT=1`). The old front end (`Rush2049-Mac/Sources/RushFrontend/` plus the Swift menu flow in `MenuOverlay.swift`/`Game.swift`) is removed; `RUSH_VENUE=…` stays as a developer quick-start. Done in the batch 12 integration pass (docs/070, docs/061 P9).
- **Keyboard (host input mapping, 2026-11-11):** arrows/WASD always drive the stick and D-pad; Up/Down additionally press A/B (gas/brake) only while a race is running (game state from RDRAM). Enter = START. Separate menu select/back keys. Host-only, no game behaviour change. Done in the batch 12 integration pass (every N64 button on keyboard + gamepad; table in Rush2049-Mac/README.md "Controls").
- **No mutable sites (2026-11-13):** a function that matches the ROM with full branch coverage but has no mutation site that can be killed (no mutable code at all, or only provably equivalent mutants) counts as **done**, like EMPTY. New class NOMUT; it is listed separately in reports (docs/098 sec. 5 lists the 47 audio ones), and a function with any killable mutant still needs the 80% bar.
- **Float-to-integer overflow branches are HWONLY (2026-11-13):** the overflow branch after a compiler float→int conversion can't run on the R4300 (an out-of-range conversion traps first), so it qualifies as hardware-only. Same rules as HWONLY: per-row reason, listed in hwonly.tsv (docs/098, dumps/b13d/hwonly_fpe.patch: 21 rows in 6 functions).
- **Never-entered library code (2026-11-13):** functions the game never runs (dead per docs/085, e.g. 45 unused MusyX library functions) need no designed test cases. They get a sanity check only: confirm they are genuinely unreachable (no caller in live code, never entered in any session) and that the port builds and reads plausibly against the disassembly. They stay out of the live totals.
- **Never-taken loop outcomes (2026-11-13):** in a loop with a fixed, constant trip count, a branch outcome the ROM provably can never take (e.g. the early exit of a constant-count loop) is excluded from branch coverage, like HWONLY. The trip count must be shown constant from the code (recorded per row). docs/100 lists func_8009E8B4, func_800AF844, func_800FD754.
- **No observable output (2026-11-13):** a function that can never produce an observable effect (e.g. always returns a constant with no stores, or an empty loop) counts as **done**, like EMPTY, once that is shown from the disassembly and the port matches it. docs/100 lists func_80100D24 and func_800FBE30.
- **SHIM, PLATFORM, NATIVE count as done (2026-11-13):** SHIM rows (tested against the ROM, nothing to mutate) are done under the NOMUT rule. PLATFORM and NATIVE rows (ROM code the host app replaces, so it never runs and can't be compared to the ROM) are done under a new class **REPLACED**, never reported as V3: each row names its host replacement and the gate that exercises it (e.g. boot, playable modes, side-by-side). A row whose replacement no gate exercises stays not done until one does. Reports show REPLACED and NOMUT as their own columns.
- **Implemented (2026-11-14, batch 14):** all the 2026-11-13 rules above are in the counting tools (docs/070, "Batch 14, item 1"): NOMUT in `tools/port/report.py`, NOOUT in `tools/port/data/noout.tsv`, REPLACED in `tools/port/replaced.py` → `tools/port/data/replaced.tsv`, never-taken loop exits as `written` rows of `hwonly.tsv`. Live done 844 → 1049. 28 PLATFORM rows stay not done (Controller Pak file system and rumble have no host replacement yet).

### Owner decision (2026-11-14, batch 15): REPLACED covers standard runtime libraries

The REPLACED rule (a named host replacement in a platform-layer file plus a gate that runs it) applies to
standard runtime-library code generally, not only libultra / libgcc: the N64 SDK (libultra, incl. functions the
inventory does not tag as libultra, e.g. osYieldThread, __setfpcsr), the C runtime (e.g. __write_exponent inside
the sprintf shim) and the DEFLATE decompression library (the cartridge-decompressor entry points, replaced by
the host loading pre-extracted resources). It never applies to game logic. Caveat recorded with the decision:
the 11 DEFLATE internals on the in-game path that inflates saved ghost data from RAM (through 0x8000697C) stay
not done until they are ported or replaced (docs/106).

### Owner decision (2026-11-14, batch 15): never-taken jump-table range guards are excluded

A compiler jump-table range guard (`sltiu` + branch to the default arm) whose out-of-range outcome no caller can
produce (every caller passes an in-range selector, shown from the call sites) is excluded like the never-taken
exits of constant-trip loops: a `written` row in tools/port/data/hwonly.tsv with the proof. First case:
func_800CCB40 0x800CCB44 (selector < 41 from all three callers, docs/108).

### Owner decision (2026-11-14, batch 15): three more never-happens classes

Excluded like the earlier never-taken classes, each row with its proof (tools/port/data/hwonly.tsv, method
`written`, docs/107): (a) float->int fix-up outcomes that the value's proven range rules out; (b) branches that
cannot be taken because every caller passes a constant (or the tested value is a callee's constant return);
(c) pointer / bound tests inside loops with a constant trip count. 38 audio rows applied. NOT included (a
different class, still proposed in hwonly_proposed.tsv): outcomes that only another thread can trigger
(spin-waits on a counter another thread changes) — 8 rows.

### Owner decision (2026-11-14, batch 15): surviving mutants that change nothing count as equivalent

A surviving mutant shown to change nothing observable (for example a sign change on a byte the callee masks, a
store overwritten before any read, a boundary where both versions give the same value) is counted as
equivalent, i.e. removed from the kill-rate denominator like the mutation tool's automatic "identical object"
equivalents. Each one is a reviewed row in tools/port/data/mutation/equivalent_manual.tsv (function, mutant as
logged, reason), applied by tools/port/report.py. First set: 29 survivors in 15 audio functions (docs/107 sec. 5).
A change to the arguments of osWritebackDCache is NOT "changes nothing" (it matters to the RSP on hardware), so
func_8001C3CC's three such survivors are not listed; it, like func_80014C40, needs a case that checks the call.

### Owner decision (2026-11-14): reference version first, then the updated version

The complete faithful port is finished first and kept as a frozen **reference version** (original behaviour,
ROM-verified, all gates green, always buildable). The refactor (native structs, names, no RDRAM mirror), the
16-player per-player data and the online modes go into a separate **updated version** derived from it, checked
against the reference with the same inputs (side-by-side / replay) wherever behaviour is meant to be unchanged.
None of that work starts before the main port is complete. How the two are kept apart (tag + branch, two source
trees in one repo, or two repos) is decided at that point; the working recommendation is two trees in one repo
so both build and are compared continuously.
At the split, the opt-in ONLINE screens (docs/103: gamecore/boot/boot_online.c, the `--online` / RUSH_ONLINE option,
tools/playable/scripts/online, tools/render/online_shots.sh) move to the updated version; the reference version
does not contain them (owner decision 2026-11-14). Same for any other NEW opt-in feature added before the split
unless the owner says otherwise.


### Owner decision (2026-11-14, batch 15): outcomes ruled out by what a callee always does

Excluded with proof, like the constant-caller rule: outcomes that cannot happen because a called function's
guaranteed behaviour rules them out (an allocator that never returns 0: it returns a block or faults; a flag that
the function's own earlier callees always set), and the USA cartridge's PAL-only hang (osTvType 0 never occurs on
the NTSC consoles it runs on). First rows: car_angular_velocity_clamp (5 allocation-failure exits) and
game_late_init (PAL hang, the release block) in tools/port/data/hwonly.tsv (docs/109 sec. 3). Outcomes that only
another thread can trigger remain unapproved (wheel_params_set, spin-waits).

### Owner decision (2026-11-15, final pass): unreachable branches are excluded

A branch outcome that the ROM's own code rules out is excluded like the earlier never-happens classes: a `written`
row in tools/port/data/hwonly.tsv with the proof. This covers outcomes dominated by an earlier test of the same
value (func_800D348C 0x800D3700), loop exits that a callee's constant return makes unreachable (finish_state_alt
0x800F8BD4), data-flow facts inside one function (func_800F0674, 6 rows, docs/116), and a divide trap whose
divisor comes from a table of non-zero shipped constants (func_8001E940 0x8001E988, docs/119). 9 rows in all.

Outcomes that only another thread can trigger are NOT excluded: they are tested with the oracle's scripted
other-thread option `spin=` (docs/118), and their rows stay in hwonly_proposed.tsv until covered that way.

### Owner decision (2026-11-15): shipped-port findings fixed; the shipped check is a default (docs/127)

- A wave-2 port whose batch STATUS.md still says UNTESTED / UNTESTABLE / NO-SOURCE is registered in production when
  its evidence.tsv row is PASS at V1+ or EMPTY (tools/port/merge.py, `admit` lines in merge.log); it counts only
  once production runs it and every gate passes with it live.
- Where the boot layer (boot_os.c / boot_libultra.c / boot_pfs.c entry tables) runs in front of a credited shim or
  registry port, the function is REPLACED by that boot file under the REPLACED rule (replaced.tsv `how` = boot).
- The apps run the same ports as the headless runner on the boot path.
- `reachmap.py report` applies the shipped-port audit (tools/gate/shipped.sh) by default and exits 1 on any
  non-reviewed finding.

### Reference version frozen (2026-11-15)

Every live function is done (1664 of 1664: V3 or an approved done class, shipped code only, docs/126-128), with
all suites and gates passing. The faithful port is frozen as the **reference version**: git tag `reference-v1`.
From here `gamecore/` changes only for bug fixes found later (each with its own evidence, then carried into the
updated version). The updated version (refactor, 16 players, online, input prompts) is built in a new `game/`
tree in this repo, per docs/121 (owner, 2026-11-15: layout "fine for now"; naming per docs/121 sec. 2.5).

**Update 2026-11-16:** the tag `reference-v1` was removed (owner). `game/` is the original game and the reference; `gamecore/` is being folded into it (docs/121 sec. 11).
