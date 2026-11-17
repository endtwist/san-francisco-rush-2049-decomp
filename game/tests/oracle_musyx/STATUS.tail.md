## How this batch was produced (reproducible)

```
python3 -B tools/port2/musyx/gen.py            # transform every candidate (port.py as a library) -> $TMPDIR/port2-musyx/cand
python3 -B tools/port2/musyx/discover.py --budget 10000000   # real contexts -> cases.txt, contexts.json
sh tools/port2/musyx/emu/build.sh              # own capture emulator in /tmp/m64-w2-musyx (never /tmp/m64ctl)
python3 -B tools/port2/musyx/emu/targets.py > tools/port2/musyx/emu/sessions/untested.targets
for s in race menus idle; do sh tools/port2/musyx/emu/run_session.sh $s 7000 tools/port2/musyx/emu/sessions/tuned.targets; done
                                               # (menus 4200, idle 3600 frames used; one instance at a time)
python3 -B tools/port2/musyx/emu/cases.py      # real function-entry captures -> cases_entry.txt
python3 -B tools/port2/musyx/choose.py         # per function: first candidate the oracle accepts -> gen/, selection.json
python3 -B tools/port2/musyx/finalize.py       # sources.mk + registry.c (override wins over gen)
sh game/tests/oracle_musyx/test.sh                # oracle, sharded; gate = known_failures.txt
python3 -B tools/port2/musyx/mutate.py --per 8 # executed-line mutation kill rate -> mutation.json
python3 -B tools/port2/musyx/status.py         # this file
```

Helpers: `tools/port2/musyx/try.py NAME [CFILE] [-v]` (one-function oracle, all cases incl. entry), `mdisasm.py NAME|ADDR`
(capstone disassembly from a real dump), `livein.py [NAME]` (ROM live-in registers: finds IPA
register parameters and decides direct0 eligibility).

Pre/post-processing around the unmodified wave-1 transform (`tools/port/port.py`, read-only):
triage's `stage()`/`slice_to()` (libc stubs, anon-struct header inlining, other bodies ->
prototypes), static-image function names injected into port.py's symbol table, worklist
address stamped into `pp_info_*` (port.py emits 0 for static-image functions), empty-body
candidates rejected as stubs when the ROM function is larger than 8 bytes.

Context discovery differs from wave 1 in three ways: (1) every static-image function is also a
survey parent (the MusyX audio-frame code is reached from static code: `snd_audio_frame`, the
per-frame synth/alist builder); (2) parents that fault AFTER reaching the target are kept (the
capture hook runs each differential at the target's entry, before the parent's later fault;
`snd_audio_frame` faults only at its end, in a blocking `osRecvMesg` of the game's audio thread)
— +31 functions with contexts; parents that burn the survey budget are dropped; (3) direct0
cases: a function with no C parameter AND no ROM live-in register is called directly on every
dump where the ROM function itself returns cleanly within the survey budget (no spin-wait).

Real function-entry captures (`entry` contexts, added in the second pass): the ui batch's
`w2cap` approach copied into `tools/port2/musyx/emu/` (mupen64plus debugger core, pure interpreter,
scripted input; breakpoint at the ROM entry of every untested function, 8 MB RDRAM + the full
register file written at the hit; per-function capture spacing tuned from a first run's hit
counts, `sessions/tuned.targets`). The oracle is `rt/oracle_w2.c` = the wave-1 oracle + `entry`
lines (copied from the ui batch's copy): REF gets the exact captured register file, CAND its
arguments (o32, or the IPA args map). Sessions race / menus / idle: 351 captures of 37 functions;
200 entry cases (<= 6 per function). +31 functions gained a verdict this way (150 -> 182 PASS with the video_options_draw re-selection and the two new overrides). Captures live in
/tmp/m64-w2-musyx/cap (386 MB in all; not committed, like /tmp/m64ctl); test.sh skips those lines
when absent and the session scripts recreate them.

## Hand decompilations (overrides/)

| function | why the candidates failed | result |
|---|---|---|
| voice_stop_2 | -O3 IPA internal with register param t0; candidates empty | PASS 160/160 (args=a0,a2,t0) |
| audio_fade_control | decomp draft describes a different function; real one takes s4 | PASS 20/20 (args=s4) |
| sound_loop_set | only porting candidate an empty stub; calls slot_state_setup with IPA s2=13 | PASS (20 captures + direct0) |
| res_slot_release | best attempt calls the empty stub at 0x800960CC; ROM inlines 0x800960D4; audio_reverb_update is IPA (a1,a2) | PASS 26/26 |
| audio_update_d | candidate empty stub; calls results_menu_boxes_set with IPA s0=0 | PASS (direct0) |
| engine_sound_sync | candidate empty stub; 1236-byte float emitter/listener mixer, IPA float regs to entity_transform_calc | PASS 68/68 |
| audio_doppler_calc | candidate empty stub; really a text renderer with register params s0,s2 | PASS 6/6 on real entry captures (ROM writes 1883 B in all; the 20 parent captures are REF-invalid) |
| audio_stream_control | the game.c draft is a different function (4-entry state switch); FAILed 0/6 on real entries (3..35 B) | PASS 6/6: handle-record lookup, live voice -> +0x14 = value, else allocate a node and start it via audio_fade_control (IPA s4); f32 arg kept as raw a1 bits |
| __osContRamWrite | draft calls an unresolvable checksum symbol, wrong status decode; attempt is a stub | hand C from the disassembly; UNTESTED: all 6 real entries block in osRecvMesg (SI DMA wait -> thread switch, `eret`) |

### Engine residue with no C anywhere (hand decompiled from the disassembly, 2026-11-08)

Validated through the shared evidence oracle only (designed `direct` cases with `patch=`
state in `cases_designed.txt`, generated by `tools/port2/musyx/designed.py`; the batch
oracle above has no patch= support, so these rows read UNTESTED in the table). Manual
source mutants (perl one-liners on the override, rerun with `MUSYX_SHARED_ORACLE=1 CASES=...
tools/port2/musyx/try.py NAME MUTANT.c`): every surviving mutant was checked to be equivalent.

| function | what | designed cases | mutants killed / survived (equivalent) |
|---|---|---|---|
| streamInit | clear byte 0 of each voice's 0x18-byte record | 16 (count 0 / 1 / n / 0x80) | n/a (4 stores) |
| func_8002517C | osSendMesg(0x800586A8, 0, NOBLOCK) wrapper | 20 (created queue: empty, wrap, full) | n/a |
| func_80026360 | GSM 06.10 LAR decode + short-term synthesis island | 32 (both slots, extremes, wrap) | 2 / 2 (B' LSB, sra vs srl: equivalent) |
| func_80026558 | GSM frame decode (8 args, 4 sub-frames) | 16 | 2 / 0 |
| func_80026640 | gsm_decode: 33-byte frame unpack | 16 | 4 / 0 |
| func_800268D0 | speech bit-stream frame (header, silence/speech runs, ring wrap) | 64 | 5 / 2 (refill when v1 == n: equivalent) |
| s3d_emitter_calc | 3D emitter volume / doppler / pan over the listener list | 108 (incl. d2 == d) | 7 / 2 (1/60 LSB, zero-vector normalise: no observable effect) |
| voiceAllocate | voice allocation / stealing / free list | 3888 (8 perturbations x ids x prio x max x class, two priority levels) | 9 / 1 (second-loop early stop: equivalent) |
| hw_sample_cache_resolve | sample range -> cache-line pieces + PI DMA requests | 148 (resident, top-up, new lines, 3/4 pieces) | 7 / 5 (s4 == 0 garbage path, equal-source order, spills only a 4th phase-1 piece would clobber, 0x600 boundary: equivalent) |

Evidence gate after these: 213 PASS VALIDATED (was 204), 0 FAIL.

### Audio-to-sound pass (2026-11-09, docs/063 sec. 7-9)

The rest of the engine residue and the stubs the decompiled audio path hits when it runs
natively (tools/audio/native, reach order), hand decompiled from the disassembly. All are
VALIDATED by the shared evidence oracle; `status.py` now takes the evidence-oracle verdict for
a function the batch oracle cannot run (no patch= support): those rows say "evidence oracle
only". Designed cases: `tools/port2/musyx/designed_audio.py` (called by designed.py).

| function | what | cases (pass) | branch outcomes | notes |
|---|---|---|---|---|
| hw_voice_build_sfd | one voice state -> SFD voice record (3148 B) | 111 real + loop-edge grid / formats / resident (1,400+) | 59..68 / 92 | ceiling ~70/92: 22 outcomes are IDO trap guards (div by the constant 192, the f64->u32 sequence's IRIX arm, s32/32 rounding of a masked value) that cannot execute on the R4300 |
| synth_voices_update | per-voice update + group faders (2812 B) | 20 real + 350 designed | 110 / 130 (85 %) | |
| snd_audio_frame | audio frame callback (nonmatching attempt, now oracle-checked) | 126+ designed on 4 dumps + frame-safe queue state | 30+ / 40 | every subframe-loop arm incl. wrap / cap |
| hwIRQLeaveCritical | engine lock release (osJamMesg 0x80038368) | 21 | — | |
| dcache_create_dirty_range | D-cache line walk (cache 0xD), returns the end | 35 | 2 / 2 | first loud stub of the native run |
| func_800277D0 | GSM RPE decoding + grid positioning (asm island) | 78 | 8 / 8 | |
| func_800278C4 | GSM long-term synthesis (asm island) | 77 | 8 / 8 | |
| func_80027B44 | GSM short-term synthesis + de-emphasis (asm island, 4 interpolation phases) | 44 | — | the island has no saturation in the lattice: modelled |
| seq_tempo_track_restart | sequencer tempo-map seek | 28 | | |
| audio_init | game-side audio start-up (creates the DMA-list and audio threads, resources 6/7/8, engine start) | 55 (36 REF-invalid) | | the boot's first audio stub (docs/072 sec. 6); first-call path checked with the running thread at priority 0x7F |

Real contexts for every function the native run executes: `capture NAME DUMP 80013DEC 4
pre=<frame-safe state>` on the menuwav and song dumps (dumps/musyx/rec/menuwav,
dumps/musyx/songs), 113 functions (tools/port2/musyx/native_reach.txt).

Also: `video_options_draw` had a passing candidate (cloud/work/frontier/w10e best.c, 68/68) that the
first selection run missed (no context at selection time); re-selected. All 68 contexts take its
early return (ROM writes 0 B), so its PASS covers only that path.

## Known gaps / not done

- Functions that block in osRecvMesg (audio thread entry/frame sync, SI/controller-pak helpers)
  stay UNTESTED even with real entry captures: the ROM reference yields to the scheduler
  (`eret` at 0x8000D294) and mipsi has no thread model.
- UNTESTED functions: no captured real state reaches them (see the per-row reason). The big
  groups are the MusyX synth macro/sequencer command handlers (reached through jump tables from
  unmatched engine code that the dumps never execute), controller-pak/libultra-side helpers,
  and game-audio functions whose only callers are never reached (entity_ai_pathfind,
  menu_confirm_dialog, ...). Raising this needs new emulator states (e.g. dumps taken while
  music sequences/SFX start, in menus with sound tests). The race/menus/idle entry-capture
  sessions never enter the MusyX macro interpreter (macHandle) or the sequencer command
  handlers, so the game does not exercise them in those flows.
- REF-invalid contexts (194 differentials): mostly entries whose ROM code blocks in
  osRecvMesg (thread switch -> `eret`, not modelled by mipsi) or spin-waits on a DMA flag.
- __osContRamWrite: no transformable candidate (unresolved `__osPfsAddressChecksum`, stubs) and no context.
- Production linking: `lib` builds the ports + registry only; the registry symbol names
  (`pp_registry`, `pp_registry_count`) collide with wave 1's — integration must merge the tables.

## Upstream fixes needed (wave-1 owned files, not modified here)

1. `tools/port/port.py thunk()`: the address comes from `SYMS.get(name, 0)`; static-image
   functions are not in SYMS so every MusyX `pp_info` gets 0x00000000 (we stamp it in post).
2. `tools/port/port.py load_symbols()`: add static-image function names (inventory
   `functions.csv` image=static) so calls to libultra/MusyX functions by name resolve.
3. `tools/port/discover.py`: keep parents that fault after reaching the target (hits are
   valid), drop budget-exhausted parents, and include static-image functions as parents.
4. `game/runtime/oracle.c`: `direct` cases set no registers but the ones in the
   signature; an IPA function called directly gets zeros for its real register inputs. Gate
   direct cases on ROM live-ins (as `tools/port2/musyx/livein.py` does) or accept an args map.
   The dump cache holds one dump, so case files should be grouped by dump (we sort).
5. `tools/port2/triage.py`: treat empty-body candidates as stubs (8 musyx "attempts" were
   `/* Stub implementation */`); an empty stub PASSes on states where the ROM changes nothing.
7. `tools/port2/ui/emu/w2cap.c capture()`: `gzwrite(g, buf, sizeof buf)` writes 8 bytes (buf
   is a pointer) — a binary built from that source produces empty captures. Our copy uses
   `sizeof g_snap`.
8. `game/runtime/oracle.c`: adopt the `entry NAME DUMP REGS [args=MAP]` case type (real
   function-entry states) so wave-2 batches stop carrying oracle copies (ours:
   `game/tests/oracle_musyx/rt/oracle_w2.c`).
6. `game/run_all.sh` globs `gamecore/*/test.sh` one level deep, so
   `game/tests/oracle_musyx/test.sh` is only picked up through a `game/tests/oracle_all.sh` that
   runs `gamecore/wave2/*/test.sh` (not created here: outside the owned paths).
