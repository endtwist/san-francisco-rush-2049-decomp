# 081 — Side by side: the emulator and our build on the same input, compared frame by frame

Lane "sbs". Owned paths: `tools/sbs/`, `docs/081-*`, `dumps/sbs/` (local only, gitignored), and the
flag-guarded hooks `tools/sbs/sbs_runner.h` included by `tools/playable/run.c` (sec. 8).
This lane writes no game code. It runs the ROM in a private emulator and the game's own boot in
`tools/playable` from power-on on the same recorded controller input, keeps the two in lockstep on game
frames, and compares RDRAM at every game frame. It names the first divergence and its writer.

## 1. Result (after the audit round)

`tools/sbs/` runs the ROM in a private emulator and our boot (`tools/playable`) from power-on on the same
recorded controller input. It keeps the two in lockstep and compares RDRAM at every game_loop entry from
frame 0, against `tools/sbs/expected.txt` (200 entries plus the dynamic LOAD_IN_FLIGHT mask). An
independent audit planted a 1-word bug: it was caught at frame 3 and attributed on both sides.

| session | frames | timeline lockstep to | RDRAM: frames compared clean (from 0) | first unexpected difference |
|---|---|---|---|---|
| title | 902 | all | **all 902 — PASS** | none |
| attract (100 s demo) | 3,002 | all | **all 3,002 — PASS** | none |
| race1p (the gate path) | 1,914 | 528 (D7 at 529; race pre-start at 506, racing from 613) | 0..326 | 327: D5 |
| obstacle | 2,273 | 1,334 (D6 class) | 0..234 | 235: D9 |
| stunt1 | 1,877 | 616 (race-load timing) | 0..364 | 365: D9 |
| battle2p | 1,516 | 848 | 0..456 | 457: D9 |
| title_preload | — | 399 (D2) | 0..366 | 367 |

**Gate** (`tools/sbs/gate.sh`, 29-41 s): **FAIL**. The whole window (race1p frames 0..913: power-on, menus,
race load, 10 s of racing) must now be compared. It is compared only to frame 326 (D5), and the timeline
splits at frame 529 (D7, KNOWN). Racing frames compared: **0**. The racing part of the window cannot be
compared until D7 is gone, and D7 needs the audio thread synced.

Fixed in this round:
- **D1** (osClockRate ×3/4): fixed in `gamecore/boot/boot_os.c` `t_os_initialize` with the ROM sequence:
  - osClockRate = ×3/4;
  - bzero osAppNMIBuffer on a cold reset;
  - osViClock by osTvType.
  The KNOWN mask is removed, and title and attract now pass from frame 0.
- **D4** (sim-thread RNG interleave at the race start): fixed in the sync. The sim thread's steps keep
  the emulator's interleaving with the game thread (sec. 3), and the race1p lockstep moved from 505 to 528.
## 2. How the two sides are driven

### 2.1 The emulator (`tools/sbs/emu/`)

`build.sh` copies `harness/m64core-dbg` to `$SBS_DIR` (default `/tmp/m64-sbs`) and patches the copy with
`patch_sbs.py`. `harness/` is never changed. The patch adds `sbshook.c` to the core:

- a **jump hook** in the cached interpreter (the cov10 hook point, docs/079). A JAL to a registered
  address calls the frontend before the callee runs. This gives the game_loop alignment and the sync points.
- a **store hook** in `r4300_write_aligned_word/_dword`. It covers every CPU store and drives the write
  watch. It logs the PC, `$ra`, the address, and the old and new word.
- a **VI counter** in `new_vi()`. mupen's frame callback counts gfx tasks, not VIs.

`m64sbs.c` is the frontend and `sbsinput.c` is the input plugin. `GetKeys` asks the frontend for the
current pad word. Every run uses four controllers without paks, as the runner's PIF does.

Determinism. The core's default `RandomizeInterrupt = True` seeds PI/SI interrupt timing from
`srand(time())`. It is the one nondeterminism in a run, so `build.sh` writes `RandomizeInterrupt = False`.
Other settings: the cached interpreter (`R4300Emulator = 1`), `CountPerOp = 0`, null video, no audio
plugin. Two runs of the same input give byte-identical hash files (checked: title, 900 VIs, `cmp`).

### 2.2 Our build (`tools/playable/run --sbs-*`)

This is the unchanged runner (docs/072). Its hooks are inert without `--sbs-*` flags (sec. 8). The pad hook
returns the recorded input. A `pp_port_reach_hook` on port 0x800FD464 marks the frames and hashes or dumps
the mirror. The same hook drives the timing sync (sec. 3).

### 2.3 Input: record once, replay on both sides

A session (`tools/sbs/sessions/*.txt`) is written in the cov10 script language (docs/079: `wait`, `press`,
`hold`, `waitstate`, `waitw`, `auto` ...; `@include`). `poke` and `load` are refused because the runner
would not see them. A playable-runner script also works (`FIELD BUTTONS [X Y] [HOLD] [PAD]` by VI field;
`obstacle.txt` reuses docs/076's CHEATS path). Only the emulator runs the script. It records what the
game actually read:

- `input.txt`: `N PAD BUTTONS X Y`, the pad value latched at game_loop entry N (N64 button bits).
  `m64sbs ROM - OUT` with `SBS_INPUT=input.txt` replays it. A replay reproduces the recorded hashes.
- `input_vi.txt`: `VI PAD BUTTONS X Y`, the value every SI read returned from that VI on. The runner
  replays this file (`--sbs-input-vi`). The sim thread reads the pads once per retrace (pad_read
  0x800E73D8), so with the clocks synced (sec. 3) every runner SI read returns what the emulator's read
  at the same VI returned. A frame-keyed replay was one frame late on menu presses. The emulator's game
  thread reads the pad record after the retrace that wrote it, inside the frame, so the press landed one
  frame earlier there.

The closed-loop commands (`waitstate`, `auto`) are therefore resolved once in the emulator. The runner
gets plain recorded input and never reads emulator state.

## 3. Frame alignment and the timing model

An sbs frame is the n-th entry of game_loop 0x800FD464. In the emulator that is the game thread's
`jal 0x800FD464` at 0x80002514, whose delay slot is a nop. In the runner it is the port entry. RDRAM is
hashed at that point on both sides.

Game frames alone do not align the two machines. The emulator's CPU takes time (VI fields) for its work.
The runner's CPU is infinitely fast: time passes only when every thread waits (docs/072 sec. 1). Without
a sync the runner's frames start at other VI fields. The game logic reads VI time, so the timeline drifts
apart. Measured on the title: the 3 s start-up deadline fired 4 frames earlier, and race load finished
31 frames earlier.

The emulator therefore logs a **sync sequence** (`sync.txt`: `target vi n thread`) of calls in order:

- game_loop and its direct callees, the frame phases: game_mode_handler, attract_or_transition,
  process_inputs, playgame_state_change, input_aux_handler, RaceStateMachine_Update, countdown,
  countdown_handler, UpdateActiveObjects, PhysicsObjectList_Update, Effects_UpdateEmitters,
  Input_ProcessGameplayPad;
- the VI-tick time functions that are ports in the runner: viTickStart, viScheduleTick, viDeadlineAdd;
- resource_request 0x80097798 and race_load_venue 0x800BB9B0, where the game thread hands work to the loader;
- the game thread's osRecvMesg and osSendMesg;
- the loader thread's "loaded" osSendMesg (jal 0x800AC7E0 in its loop 0x800AC75C), as a separate sequence;
- the sim thread's race_sim_step 0x800E6AF8 calls, kept in the same sequence. Their position between
  the game thread's points is the order the runner reproduces ("ordered thread steps").

All points except the loader and sim entries are taken on the game thread only. The main thread's event
loop also calls attract_or_transition on retraces; a busy wait there starved the loader.

At the matching port entry the runner (`--sbs-sync`) lets hardware time pass until its VI field equals
the emulator's VI at that call. It does this in one of three ways:

- **busy** (`boot_os_spin`): the emulator's CPU was still computing. Higher-priority threads run their
  retraces and lower ones do not, as on the N64.
- **blocked**: used before a game_loop entry, and after a game-thread osRecvMesg. Here the emulator's
  game thread was waiting, not computing. The game thread drops to priority 1 through the kernel's
  osSetThreadPri port and yields while time passes, so the loader and other low threads run. The OSThread
  priority word is masked (OS_THREAD).
- **loads**: at the loader thread's k-th resource_load 0x80097164, the runner waits (blocked) until the VI
  of the emulator's k-th "loaded" send. A slot then turns loaded at the same VI on both sides. The
  emulator inflates and DMAs in VI time. The host serves files at once.
- **sim steps**: before the sim thread's s-th race_sim_step, the runner waits (blocked) until the
  emulator's VI of that step. It then lets the game thread reach the point that precedes the step in the
  emulator's sequence: the sim thread drops to priority 1 and yields, no time passes, and it gives up
  when nothing moves. Conversely, at a game point the runner first delivers pending events of that VI
  (an SI completion the sim waits for) until every sim step the emulator ran before that point has run.
  This fixed D4. The same mechanism for the audio thread's per-frame work 0x8008ABE4 is available as
  `SBS_SYNC_AUDIO=1` but is off: delaying an audio frame livelocks the runner. The ported streamer
  (dma_wait_complete) busy-waits for work the delayed frame would issue, without letting hardware time
  pass.

The matching tolerates calls one side makes and the other does not. A hand port may call a callee
directly instead of through pp_call. A runner call is matched to the next emulator entry with the same
target in the same frame, and game_loop entries always re-anchor. The run reports
`SYNCSTATS points= used= skipped_emu= host_unmatched= lost=` and `LATE` lines, where the host was already
later than the emulator. The host cannot go back in time.

Measured result: see sec. 1. Two variants were tried and dropped. Busy waits at the message operations
moved the title deadline 3 frames. Frame-keyed input made menu presses one frame late.

What the sync injects: hardware time (VI fields and the events in them) and thread priorities, through
the host kernel's own ports. It writes no RDRAM except the OSThread priority word while a wait runs; that
word is restored before the snapshot and is compared (sec. 4).

### What still differs by construction (documented; the expected list masks it, sec. 4)

| emulator | runner |
|---|---|
| COUNT advances with executed instructions (CountPerOp; 0x02C06E08 at VI 49) | COUNT = field x 781250 exactly (0x02482022 at VI 49): every osGetTime / osGetCount value differs |
| IPL3 runs (stack / probe words at 0x803FD000.., 2/4/6 MB) and boot takes 24 VIs before game_loop | power-on is instant; the runner waits to VI 24 at the first entry |
| RSP/RDP/AI/SI/PI completions scheduled in CPU cycles | a task completes at the next hardware step; PI DMA at once; SI done at the next step |
| PI manager thread, exception save area, osSpTaskLoad's private task copy | none (docs/072 sec. 8) |
| N64 thread stacks and contexts in RDRAM | host threads on shadow stacks above the mirror |
| AI interrupts from the core's AI timing (no audio plugin) | the host's two-entry AI FIFO model (docs/072 sec. 8) |

## 4. The expected-different list (`tools/sbs/expected.txt`)

`gen_expected.py` writes the list. Both sides zero these words before hashing, and `compare.py dumps`
labels them. Every entry carries its reason. Sources:

1. **CODE:\*** comes from the resources MANIFEST text and ucode sections. No code is shipped, so the mirror
   holds zeros there. The overlay window is the union of ovl_a and ovl_b text. Gap: ovl_b's data
   (0x80393B34..) lies inside ovl_a's text and is not compared in battle (sec. 9).
2. **OS_THREAD / OS_STACK / OS_MQ_LINKS** come from `os_objects.txt`, which lists the OS objects the ROM
   creates. The emulator logged them with `SBS_OSLOG`: osCreateThread / osCreateMesgQueue arguments plus
   the lowest `$sp` per thread. N64 threads are host threads (docs/072 sec. 8). The entries cover:
   - every OSThread except +4 priority and +0x14 id, which are compared;
   - every thread stack: [lowest $sp - 0x400, top), clipped at the object in front;
   - the mtqueue and fullqueue words of every queue. validCount, first, msgCount and the msg pointer
     are compared unless a measured entry below masks them.
3. **`expected_base.txt`**, maintained by hand:
   - by construction: LOW_VECTORS, PI_MANAGER, OS_SCHED_LISTS, VI_CONTEXT, EXCEPTION_CONTEXT,
     SP_TASK_COPY, IPL3_PROBE / IPL3_RESIDUE, the RCP output windows (RSP stack/yield, RDP FIFO,
     z-buffer, framebuffers), and HOST_INFLATE (the cartridge windows and decoder state).
   - TIME_COUNT: values read from COUNT.
   - RCP_EVENT_TIMING / SI_TIMING / AI_TIMING / EVENT_PHASE: per-event counters, rings and "current"
     pointers. Their value when the game thread enters game_loop depends on when an RSP/RDP/AI/SI
     completion was delivered. Both sides perform the same updates per event; only the phase differs.
     For 0x80151AE0 this was checked store by store with the watch tool (sec. 6).
   - BOOT_TIMING: two words latched before the first sync point.
   - STACK_ADDRESS: globals that hold the address of a stack local.
   - **KNOWN:Dn**: divergences under investigation (sec. 5). They are masked so that later frames can
     still be compared, and the gate lists them.
   - **BOOT:\***: entries that apply only to frames 0..2 (`SBS_BOOT_N`, the first game_loop entries,
     before the first sync point). Each is a range measured to differ only there. The verdict includes
     frames 0..2.
4. **LOAD_IN_FLIGHT** is dynamic. It covers the buffer of every resource slot that is allocated but not
   loaded yet, computed per frame from each side's own slot table.

Narrowing (`tools/sbs/mask_usage.py DIR[:MAXFRAME]..`). The list was measured against 42 dump pairs, plus
105 dense ones for audio, all inside the lockstep of every mode.

- **Dropped, never differed**: the RCP output windows (RSP stack/yield, RDP FIFO, z-buffer, framebuffers).
  With null video the emulator never writes them, so they are compared and must stay zero on the host too.
  Also dropped: the D3 entry 0x807B8000.. and the unused queue rings.
- **Cut to the measured words**: the timing entries (RCP_EVENT_TIMING, SI_TIMING, AI_TIMING, EVENT_PHASE),
  for example queue validCount/first only, not msgCount/msg.
- **Kept although the audit asked to drop them**, because they did differ in this measurement:
  BOOT_TIMING 0x80111958 (25/42), 0x8002EB58.. (13/42), 0x8015523C (13/42) and SI_TIMING 0x801497D8 (13/42).
- **LOW_VECTORS** now stops at 0x800002B0, so osTvType, osRomBase, osResetType, osMemSize and
  osAppNMIBuffer are compared.
- **The OSThread priority and id words** are compared (item 2 above). The sync's priority changes are host-side only: after osSetThreadPri the hook writes the game's value back to RDRAM.
- **0x800366B8..** (VI manager ring) was added. It was the attract divergence at frame 2624, not stack depth.

**The audio engine is not compared** (the audit's audio item):
- Before the change, a planted voice-volume bug could not show: KNOWN:D3 masked the whole MusyX window
  0x80040000..0x80058000.
- The voice code does run in the runner. The watch shows func_80018184 (via 0x800198C8 / 0x80013DEC /
  0x8008ABE4) writing the voice table 0x800426C0.
- I tried narrowing D3 to the words that differed: 75 runs, then 134 with the stream buffers, over 105
  dense lockstep dumps. Every new run still found differences in other words of the same structures (for
  example block 0x8004C000 at frame 136). The audio thread runs one frame per AI interrupt, and the AI is
  not synced, so the engine state at a snapshot is a different audio frame on each side.
- The D3 windows are therefore whole again:
  - MusyX engine 0x80040000..0x80058000;
  - audio command lists, ADPCM state and sample-stream buffers 0x801A8520..0x80200000;
  - audio heap 0x80214000..0x80219000;
  - a few words around them.
- The gate lists D3 as KNOWN. Audio bugs are invisible to sbs until the audio thread is synced, and that
  sync livelocks today (sec. 3).
- The audio output itself is never compared. The emulator's RSP mixes PCM into RCP_AUDIO_OUT
  0x801A6D20..0x801A8520, but the host mixes outside the mirror (owner decision).
- Game logic that reads audio state also diverges as a result: D7.

## 5. Divergences found

| id | where | attribution | status |
|---|---|---|---|
| D1 | osClockRate 0x8002C360 | The host's osInitialize did not store ×3/4 (ROM 0x80008018..64). | **fixed** (boot_os.c t_os_initialize, ROM sequence) |
| D2 | title_preload frame 400 (RNG) | The title's background attract-demo preload: a 21-field setup frame (sbs 399) in the emulator. The demo race clock had 3 sim steps on the host vs 1 in the emulator when race_player_update latched it, so the effect spawner 0x8008EA10 makes 8 vs 20 particles. | sync limit, open (KNOWN for title_preload) |
| D3 | audio engine | MusyX runs one frame per AI interrupt; the AI is not synced. Measured: 19,813 words differ over 105 lockstep dumps. Ordering the audio thread (SBS_SYNC_AUDIO=1) livelocks: the ported streamer busy-waits. | **not compared** (KNOWN:D3 windows, sec. 4) |
| D4 | race1p frame 506 (RNG) | The sim thread's first race step ran after the game_loop entry on the host and before it in the emulator. | **fixed** (sim-step ordering, sec. 3) |
| D5 | race1p frame 327, byte 0x802F114F | The emulator's front-end code (store pc 0x8038ABEC) ends an RGBA word with alpha 0x00; the host ends with 0xFF. The host-side watch sees no CPU store to that word, so the write takes a path the watch does not catch. | open |
| D6 | obstacle frame 1335 (RNG, racing) | Earlier attributed: the effect spawner draws 36 vs 24 values (6 vs 4 particles). | open |
| D7 | race1p frame 529 (RNG, pre-start) | The engine-sound step 0x800E0050 (sim thread) calls the sound-active check 0x800BF148 (voice lookup 0x80091BA8). The host finds the previous sound ended 2 frames earlier and draws 2 RNG values at frame 528 instead of 530. Sim steps are equal on both sides (same VI, same order); the voice state is D3. | open: needs the audio sync (KNOWN timeline) |
| D8 | race1p 524 / obstacle 880: gfx-pool vertex data | func_8009D45C (generated, gamecore/ported/gen/track; called from track_collision_wall 0x8009DD88) packs different values: 7B40824B in the ROM vs 7B3083F2 on the host. RDRAM outside the pools is equal at that frame, so either an input that is masked (audio, timing) or the port. | open: trace its inputs |
| D9 | obstacle 235, stunt 365, battle 457 | The framebuffer index 0x80110278, toggled by the gfx thread's func_80098FB8, plus words in 0x80143F5C.. / 0x80144024..: the same stores on both sides, but the host misses one toggle before the snapshot. RDP-done phase of the gfx thread, the same class as the camera ring. | open: order the gfx thread like the sim |

### 5.1 Boot frames 0..2

These are the first game_loop entries. Everything before the first sync point differs by construction:
the emulator runs IPL3 and 24 VIs of boot, the host's boot is instant. Frame 0 differs in about 11 blocks:

- `__osSiInitialized`
- `__osPfsRequestType` / `__osContQueryMsgQ` / the motor PIF buffer (pak probing without a pak)
- the controller status 0x80149440 (the host's first status query comes later)
- the object-manager counter 0x8014613C (0x2F vs 0x30)
- per-car f32 0x8014A968
- `gWaitCompleteStatus` 0x80111950 (0x0F vs 0x80)

Frames 1-2 differ only in RCP-event counters: 0x80114730 frames in flight, 0x801161CC fb toggle. All of
these match again from frame 3 on title and attract. The verdict starts at frame 3 (`SBS_BOOT_FRAMES`).

## 5.2 Not real: checked with the watch and classified (sec. 4)

- 0x80151AE0, the retrace count since the last frame start.
- The camera_transform one-hot ring 0x80146080.. and its counter 0x80144DB8.
- The render-sync ring 0x80142B70.
- Async load buffers (LOAD_IN_FLIGHT, computed per frame from the slot table).

In each case both sides make the same stores; only their phase relative to the game_loop entry differs.


## 6. Finding the writer of a divergence

- `tools/sbs/sbs.sh dump OUT N[,M]` re-runs both sides and writes the full mirror at those frames. It diffs
  them into `OUT/diff_N.txt`: ranges at word granularity, labelled EXPECTED or UNEXPECTED with the
  covering entry, and the emulator/runner values.
- `tools/sbs/sbs.sh watch OUT LO HI FROM TO` re-runs both sides with a write watch and prints every
  value-changing store, frame by frame, side by side (`attribute.py`):
  - emulator: the core's store hook. Each store is mapped to its ROM function and the caller from `$ra`
    (`tools/plan/inventory/functions.csv`; `ovl1:`/`ovl2:` for overlay code).
  - runner: the mirror pages are made read-only. The SIGBUS handler **emulates the faulting arm64
    store**: STR/STUR/STRB/STRH, pre/post-index, register offset, STP/STNP, GPR and FP/SIMD. It writes
    through a briefly writable page and moves PC on, so the page stays armed and every store is seen with
    its value. The log names the running ported function (`pp_cur_port`) and the C function and line
    (atos). `SBS_WATCH_BT=1` adds the host backtrace. An unknown store form falls back to "page open until
    the next port entry" and is marked `unemulated`.
- `SBS_CALLS=A,B,..` makes the emulator log every call to those ROM addresses (a0..a3, sp, ra, thread).
- `SBS_TRACE=A,B,..` adds words to every `frames.txt` line on both sides. The default trace is the game
  state request, RNG seed 0x8011735C, dt 0x8002EB94 and VI tick 0x8002EB64. The verdict's timeline check
  uses it.

## 7. Gate

`tools/sbs/gate.sh` runs race1p to sbs frame 913: power-on, the NO CONTROLLER PAK notice, the menus,
race load, and 10 s of TRACK 1. `verdict.py` then checks:
- every frame from 0, including the boot frames; BOOT:\* entries apply only there;
- the timeline: state, VI, frame counter, request, RNG, dt, tick;
- RDRAM;
- that the runner has as many frames as the emulator;
- runner DIED / TIMEOUT / SYNCLOST.

`SBS_REQUIRE_FRAMES` (the gate sets it to the window) FAILs when the window is not fully compared. A
KNOWN timeline split (`known_timeline.txt`) is reported as covering only the frames before it; it never
passes the window silently. Exit 0 PASS, 1 FAIL, 2 SKIP. Runtime: 29-41 s at load average 60-150.

Current verdict: **FAIL**:
- frames 0..326 compared clean;
- first unexpected difference at frame 327 (D5);
- the timeline matches to frame 528, then D7;
- 0 racing frames compared.
## 8. Hooks in `tools/playable/run.c` (coordination)

The changes to run.c are an `#include "../sbs/sbs_runner.h"` and five one-line calls, each guarded by
`sbs_on`: argument parsing, the retrace stop, the pad override, start and finish. `sbs_on` is false unless
a `--sbs-*` flag is given, so the default runner behaviour, output and `--modes` table are unchanged.
The hooks read the mirror. With `--sbs-input-vi` they replace only the pad values. With `--sbs-sync`
they let hardware time pass at the sync points: they lower the game or loader thread's priority through
the kernel's own osSetThreadPri / osYieldThread ports and restore it. `--sbs-watch` also makes mirror
pages read-only and emulates the stores. None of these change game code, and all are off by default.
`tools/playable/run`, the wrapper, is unchanged. The hooks build as part of run.c.

## 9. Files, commands, limits

- `tools/sbs/sbs.sh run|dump|watch`, `gate.sh`, `verdict.py`, `compare.py`, `attribute.py`, `mask_usage.py`, `known_timeline.txt`,
  `gen_expected.py`, `expected_base.txt`, `expected.txt` (generated), `os_objects.txt`,
  `sbs_common.h` (hash, mask, input-log formats shared by both sides), `sbs_runner.h`.
- `tools/sbs/emu/{build.sh, patch_sbs.py, sbshook.c, m64sbs.c, sbsinput.c}`.
- `tools/sbs/sessions/{title, attract, race1p, stunt1, battle2p, obstacle}.txt` + includes.
- Runs: `tools/sbs/sbs.sh run race1p` writes to `dumps/sbs/race1p/`. The emulator takes about 20 s and
  the runner about 25 s for 2,200 frames on an idle machine.

Limits:

- The timing sync is only as fine as its sync points. Work between two points happens at one VI on the
  host and spread over several VIs in the emulator. A thread that runs between them can see a different
  order. D2 is such a case, and so are the EVENT_PHASE / *_TIMING classes.
- The audio engine is not compared (KNOWN:D3 windows) until the audio thread is synced. Game logic that
  reads audio state (D7) diverges, so the race cannot be compared yet.
- ovl_b's data is not compared in battle (sec. 4, item 1).
- Only one thread runs at a time on the host, so the watch handler is single-threaded by construction.
