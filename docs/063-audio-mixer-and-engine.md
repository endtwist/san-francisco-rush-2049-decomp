# 063 — Audio: high-level MusyX mixer, CoreAudio output, engine coverage

**Status.** The RSP stage of the MusyX v1 audio task is replaced by a
high-level C mixer (`gamecore/audio/mixer.c`) that reads the voice state the
game's CPU-side MusyX engine writes into RDRAM and synthesises at 48 kHz.
Validated against emulator recordings: every recorded subframe at the N64
rate (39,567 subframes, three sessions: SNR 26.8–27.5 dB, median subframe
correlation 0.9995), and 11 cases at 48 kHz against the tolerances in §4 (a
menu song, a race mix, the engine at four RPM ranges, five single sound
effects), all passing. A lock-free output bridge (`gamecore/audio/audio_out.c`)
and a CoreAudio pull node (`Rush2049-Mac/Sources/Audio/AudioOutput.swift`) are
working. A standalone AVAudioEngine harness played recorded tasks through
them.

**Audio to sound (2026-11-09, §7–§10).** The decompiled MusyX engine now
runs natively and makes sound. From a real main-menu RDRAM state, the host
drives the game's own audio thread, AI thread and DMA-list thread
(`gamecore/audio/audio_thread.c`, one call per VI frame: `gc_audio_vi_tick`).
The ported engine then builds the audio task every frame, and the RSP stage
(`gc_audio_sp_task_start` → `gc_audio_submit_task`) mixes it into the output
ring. Headless proof (`tools/audio/native/prove.sh`, §8), 75 s of menu music
(song 6):
- **8,614 of 8,614 subframes**: the voice records and the sample/codebook
  bytes they reference are identical to the emulator's.
- **48 kHz** against the emulator's audio: PASS within the §4 tolerances
  (envelope r 0.997 / 0.13 dB, spectral 0.999, 225/225 onsets at 0 ms,
  pitch 0.33 cents, balance 0.00 dB).
- **N64 rate**: SNR 24.9 dB, the same as the mixer gives on the emulator's
  own SFDs.

The production library runs it with **0 stubs**, and every one of the 114
musyx functions it executes is in the merged registry. All engine residue is
now decompiled: `func_80012D18`, `func_8001A658`, the speech decoder's 3
assembly islands, and the reach-order stubs (§7).

**Boot with the audio threads running (2026-11-09, §11).** The decompiled boot
(docs/072) now runs the whole audio start-up and every audio thread from game code:
the title runs its full 900 fields with **0 stubs**, and no mode reaches an audio
stub any more (`tools/playable/run --modes`, §11.5). New ports: the sound-command
thread `0x800992AC` (hand, VALIDATED on real commands with `inject=`),
`osAiSetFrequency`, and the start-up / song-start callees, all validated on real
power-on and in-play entry captures (`dumps/musyx/cap`). All 12 song ids now have a
real route (the AUDIO menu jukebox, `dumps/musyx/songs/jukebox`).

**Sound everywhere (batch 8, 2026-11-09, §12–§16).**
- The "handle 0x2" faults of the app's four sound STUBs (0x800E0050, 0x80091E5C,
  0x80091F34, 0x80091CA4) were not stale handles. The snapshot path never ran the game's
  sound-command thread (func_800992AC, thread 10, pri 10). So the 128-entry command pool
  0x80142DD8 filled up, `func_80091B00` returned NULL, and the sender stored Msg.type to
  address 0x2.
- gamecore/audio now runs that thread the way its priority makes the N64 run it
  (`gc_sound_cmd_*`).
- Result on all 31 app start images, 900 ticks each:
  - production sound ports, 0 faults (13,639 before), 167,074 commands;
  - the engine-sound pitch now follows RPM: 382 distinct pitch steps, against 2 with the STUBs.
- The app lane change is §12.3.
- `gc_audio_vi_reset()` added (§13).
- The mixer now saturates the finished mix to s16, as the reference does (§13). The
  output peak is 1.0, was 2.148.
- KSEG1 workaround removed from `tools/audio/native` (§8 still PASS).
- Booted-game audio and the 0.25 % song-tempo difference: §14.
- Results-screen song: §15.

**Not done (outside this lane, §5, §11.4):**
- The app does not call `gc_audio_vi_tick` yet.
- Under `boot_run` the boot kernel delivers no AI "buffer done" interrupt and does
  not serve sample-bank PI reads given as `0xB0000000 | offset`; without them the
  game's audio frame never builds a buffer. A tested 2-change patch for the boot lane
  is `tools/audio/boot/boot_ai_event.patch` (with it the boot plays the menu music, §11.4).

Owner rules followed (docs/056 §9): this is a high-level mixer, with no
RSP command lists or DMEM layout reproduced. It reads only the RDRAM image
it is given (sample-cache lines and codebook copies the engine streamed
from resource 9). There are no compiled-in ROM tables (the sinc table is
computed). The GPL HLE RSP plugin is used **only as a comparison
reference**: it runs as an unmodified, dlopen'ed black box, and no code
from it is copied.

## 1. Recording tools (tools/audio/rec)

| file | what |
|---|---|
| `rsprec.c` | RSP plugin wrapper: for every audio task (OSTask type 2) records the inputs the game built (SFD blocks, every voice's codebook and catsrc sample bytes, the 0x400-byte state block, delay-effect params) and, after forwarding to the real plugin, the 192-frame block it wrote to each SFD's output buffer plus the state after. Format in the file header. |
| `recinput.c`, `recvideo.c`, `recaudio.c`, `m64rec.c` | headless driver + deterministic scheduled input (`first last port hex`), null video, AI-DAC capture; RDRAM dumps at chosen frames (`M64DUMPS`). |
| `build.sh`, `run.sh SESSION FRAMES` | build into `/tmp/m64-audio2` (own copy); record `sched/SESSION.sched` into `/tmp/m64-audio2/cap/SESSION`. ~1200 frames in 3.5 s. |
| `hleref.c` | offline reference: replays recorded tasks through the dlopen'ed HLE plugin, optionally keeping only some voices (`MIX_TBL` codebook pointers / `MIX_VMASK` slots, shared rule `voicesel.h`). An unfiltered replay of 200 race tasks is **byte-identical** to the recording. |
| `mixval.c` | runs `mixer.c` on recorded tasks; per-subframe correlation/SNR vs the recorded blocks; optional 48 kHz render (`MIX_RATE`, `MIX_WAV_HI`). |
| `metrics.py`, `check.py`, `validate.sh` | 48 kHz metrics, thresholds, full suite (§4). |
| `tasks.py`, `dumpvoices.py`, `whichsample.py`, `slice.py` | reader, voice dump, voice → ROM sample id (codebook match, tool side), fixture slicer. |

Sessions recorded (`sched/`): `idle` (attract/title, song 6), `menus`
(main-menu navigation, song 6 + menu SFX), `race` (Track 1, song 0: gas
held, released, re-applied, giving the engine at several RPMs; dumps at
frames 2000/3000/4000). Song routes found with the recorder (current_song
0x80110240 per task): track-select +1 → song 4, +3 → song 1, +4 → song 2,
default → song 0. Songs 3, 5, 7–11 were not reached by blind navigation:
battle and stunt mode select need menu state the null-video harness can't
show (§6).

## 2. The voice contract the mixer consumes (evidence)

SFD = 0x10 header + 32 × 0x50 voices (`musyx_rsp.h`). Each meaning below
was checked against the recorded reference blocks. For each, the
alternative was tried and measurably worse.

| field | meaning | evidence |
|---|---|---|
| +0x00 u32 env[4] | Q16.16 gains {L, R, cc0 send, e50 send}, gain = (env>>16)/32768 | gain fit 0.988–0.991 overall |
| +0x10 s32 step[4] | per-DAC-frame envelope ramp | ramped voices match within subframes |
| +0x20 u16 / +0x22 u16 | start phase Q0.16 / pitch step Q4.12 (source samples per DAC frame) | +0.6 % step error: SNR 27.5 → 14.9 dB |
| +0x24 catsrc[2] | ADPCM block bytes = p1[n1] ++ p2[n2] (cache lines); [1] = loop-start blocks | all voices resolve |
| +0x3C frames[2], +0x3E skip[2] | frames to decode; skip ≥ 32 → start at the block's B frame; skip & 31 = offset in the first frame | B-frame voices only fit this way |
| +0x48 end, +0x4A restart | crossing `end` jumps to `restart` (bit 15: catsrc[1] frames, else catsrc[0]); **may wrap several times per subframe** | fixing multi-wrap removed periodic every-3rd-subframe errors (min corr 0.92 → 0.976) |
| +0x4E bias | added to the start offset (short loops resident in one cache window) | |
| position centre | source position = offset + bias + **1** + phase + i·step (the 4-tap window's centre) | bias sweep 0/0.5/1/1.5/2: SNR 7.5/8.5/**9.1**/8.5/7.5 dB (before the release fix) |
| SFD +0x04 mask | voices released this subframe: each one's last mixed value per mix is added to an offset that decays ×0xF850/0x10000 per subframe and is output as DC on L/R | measured DC = offset after the update, e.g. 5587 → 5419 (×0.970) → 5256 = the state the reference wrote; raised overall SNR from 6 dB to 26 dB |
| cc0 send | the previous subframe's cc0 mix is fed into L and −R (surround) | race: 12.1 dB without it, 27.5 dB with it |

Not modelled because no recording has them: the e50 send (env[3] is zero in
all 39,567 subframes), the delay effect (SFD +0x0C is always 0), and PCM16
voices (frames = 0). `GcMixer.fx_seen` counts subframes with a delay pointer,
so a future recording that uses it shows up.

Improvements over the original stage (intentional differences): a 16-tap
Kaiser-windowed sinc that band-limits when pitch × rate ratio > 1; loop
taps mapped individually across the loop point; history carried across
subframes (matched on bit-identical ADPCM frames); the release offset
ramped linearly at 48 kHz instead of in 115 Hz steps; float mix with no
per-voice s16 clamping. The finished mix *is* saturated to s16, as the reference is
(§13, 2026-11-09). `GC_MIX_INTERP_CUBIC` at out_rate 0 is the close
N64-rate mode used by the subframe check.

## 3. Release offsets, effects, rates

The original stage runs 2 SFDs per task, 192 frames each, at the DAC rate
of 22047 Hz (dacrate 2207). At a host rate R the mixer emits frames at
times τ = phase + n·(22047/R) inside each subframe and carries the
fractional phase between subframes, so 23 subframes give exactly
round(23·192·48000/22047) frames (tested).

## 4. Validation (tools/audio/rec/validate.sh — PASS)

N64 rate, every recorded subframe (cubic, effects on). Gate: SNR ≥ 24 dB
and subframe-correlation p10 ≥ 0.99.

| session | subframes | SNR | corr | gain | subframe corr p10 / median / min |
|---|---|---|---|---|---|
| idle | 4719 | 27.08 dB | 0.99909 | 0.988 | 0.9974 / 0.9996 / 0.9764 |
| menus | 17358 | 26.76 dB | 0.99902 | 0.988 | 0.9973 / 0.9995 / 0.9280 |
| race | 17490 | 27.47 dB | 0.99915 | 0.991 | 0.9974 / 0.9995 / 0.9764 |

48 kHz (sinc) against the 22047 Hz reference. The isolated cases are
references made by `hleref`, replaying the same tasks with only those
voices. Tolerances (`check.py`):

- envelope: r ≥ 0.95, median |dB| ≤ 1
- spectral cosine (60 Hz–5 kHz, below the 4-tap kernel's roll-off and imaging): ≥ 0.95
- onsets: ≥ 90 % of reference onsets found, median offset ≤ 5 ms
- pitch (single sources): median ≤ 10 cents
- L/R balance: within 1 dB

| case | s | env r | env dB | spec 5k / 10k | onsets (found, median) | pitch windows / median cents |
|---|---|---|---|---|---|---|
| song06_menu (attract) | 23.3 | 0.996 | 0.13 | 0.998 / 0.995 | 68 (100 %, 0 ms) | 123 / 0.57 |
| song00_race (full mix) | 68.4 | 0.999 | 0.10 | 0.999 / 0.995 | 174 (100 %, 0 ms) | 364 / 0.04 |
| engine_idle (samples 213+239) | 5.0 | 1.000 | 0.01 | 0.995 / 0.900 | 5 | 25 / 0.02 |
| engine_revdown | 6.7 | 0.999 | 0.02 | 0.999 / 0.992 | 8 | 34 / 0.02 |
| engine_high | 7.5 | 0.999 | 0.35 | 1.000 / 0.995 | 16 | 39 / 0.02 |
| engine_cruise | 13.3 | 0.999 | 0.13 | 1.000 / 0.994 | 34 | 70 / 0.01 |
| sfx sample 164 (race) | 26.7 | 1.000 | 0.02 | 0.997 / 0.993 | 114 | 140 / 0.07 |
| sfx sample 262 (race) | 21.0 | 1.000 | 0.02 | 0.996 / 0.964 | 21 | 43 / 0.05 |
| sfx sample 269 (race) | 23.0 | 1.000 | 0.17 | 0.995 / 0.952 | 42 | 25 / 0.05 |
| menu sfx sample 255 | 58.9 | 1.000 | 0.12 | 0.999 / 0.998 | 38 | 13 / 0.00 |
| menu sfx sample 254 | 58.9 | 0.999 | 0.21 | 0.999 / 0.997 | 23 | 10 / 0.00 |

The 10 kHz spectral column is lower for low-rate sources (engine idle
0.900). The reference has 4-tap-kernel images above the source's band
(−47 dB near 7 kHz), where the sinc output has none (−82 dB). This is
expected, so it is reported but not gated. A within-subframe pitch error
(+0.6 %) is not visible at 48 kHz, because the engine re-anchors positions
every subframe. The N64-rate gate catches it (SNR 14.9 dB), which is why
both gates exist.

In-repo test, no emulator needed: `gamecore/audio/test.sh` runs
`test_mixer.c` on `fixtures/mixer_race_tasks.bin.gz` (12 race tasks, 59 KB).
It checks the N64 rate (corr 0.99992, SNR 37.7 dB), a negative control
(centre bias 0 must fail; it gives SNR 18.8 dB), and the 48 kHz bridge
(exact frame count, no drops or underruns, RMS within 0.5 dB).

## 5. Output path and the changes needed outside this lane

```
game thread:   osSpTaskStart(M_AUDTASK) shim  ->  gc_audio_submit_task(gc_rdram, data_ptr, data_size)
                                                  (mixer -> SPSC ring, 32768 frames)
CoreAudio RT:  AVAudioSourceNode render block ->  gc_audio_render(float *LR, frames)  (zero-fill on underrun)
```

`gamecore/audio/*.c` is already compiled into `libgamecore.a` by the
gamecore Makefile glob, which was checked. The symbols are not linked into
the app because nothing references them, and `AudioOutput.swift` finds
them with `dlsym`. Changes needed in other lanes:

1. **Package.swift / GameCoreBridge** (app lane), either option:
   - (a) preferred: add `#include "audio/audio_out.h"` to `gcb.h` and have Swift call the bridge directly; or
   - (b) add linker flags `-Wl,-u,_gc_audio_render -Wl,-u,_gc_audio_init -Wl,-u,_gc_audio_set_gain -Wl,-u,_gc_audio_submit_task` to the GameCoreBridge `linkerSettings`.

   Nothing else in the Package changes: `Sources/Audio/` is already inside the `Rush2049` target path. The standalone harness linked the archive with `-force_load` and the dlsym path worked.
2. **App start-up**: call `AudioOutput.shared.start()` once.
   - `RUSH_AUDIO=0` disables output.
   - `RUSH_AUDIO_GAIN` sets the master gain.
   Items 1 and 2 are done by the app lane (docs/061 sec. 0.2: `gcb_audio_*`, `main.swift`).
3. **Producer: call `gc_audio_vi_tick()` once per 60 Hz tick** (app lane, `gcb.c`; `gamecore/audio/audio_thread.h`). This replaces the idle 0x8000DF80 hook as the audio producer.
   - It runs the game's audio-side threads as their decompiled loop bodies (§7).
   - The audio task it produces goes through `gc_audio_sp_task_start` → `gc_audio_submit_task` by itself.
   - Under the boot lane's threaded `boot_run` (docs/072) the same bodies run as real thread entries instead. The RSP hook there should call `gc_audio_sp_task_start(task)` for M_AUDTASK.
4. **Shims lane (docs/060), required before audio can run in the app:** `pp_shim_osPiStartDma` passes `devAddr` to `gc_pi_read` unchanged.
   - MusyX streams its sample-cache lines with KSEG1 cartridge addresses. `func_8010FD60` makes them as `(a & 0x0FFFFFFF) | 0xB0000000`.
   - The PI manager uses `K1_TO_PHYS(0xB0000000 | devAddr) - 0x10000000` as the ROM offset. For both spellings that is `devAddr & 0x0FFFFFFF`.
   - Today the first sample stream ends in `gc_fatal("osPiStartDma shim: DMA ROM 0xB00B11A8 ... unresolved")`. That stream comes about 24 s into menu music, from the dump of §8.
   - The OSIoMesg must keep the unmasked `devAddr` (ROM-visible).
   - Tool-side workaround: `tools/audio/native` maps the KSEG1 window onto the ROM image with `gc_pi_map_file(0xB0000000, ...)`. This is not usable in the app, whose resources folder maps ROM offsets.
5. **Registry:** `gamecore/ported/hand/audio_adapters.c` (`hand_audio_register`) adds `osAiSetNextBuffer` 0x8000BE70 and `osYieldThread` 0x80010110. Both are class h (§7).
   - Inside `boot_run` the boot kernel's entries replace them (docs/072 sec. 7).
   - `make regcheck` reports nothing for them. Its 7 current errors are STALE race-lane allow-list lines (race_frame.c / race_state.c / respawn.c / stunt_frame.c), from concurrent race edits.

## 6. MusyX CPU engine: state and what remains

- **Sessions:** new w2cap entry-capture inputs (`tools/port2/musyx/emu/sessions/`): `song4`, `song1`, `song2` (races with those songs) and `pause` (pause/resume and the pause menu). The targets file `songs.targets` lists the 96 UNTESTED functions and captures their first hits.
  - **Result:** only `song4` was run, to frame 5400 of 7000, before it was stopped for time. A debugger session runs at about 13 min per 7000 frames.
  - It hit only targets already hit by the earlier race/menus/idle sessions (`func_80010A40`, `func_80010C68`, `__osContRamWrite`, `func_800143C0`, `audio_frame_sync`, `audio_thread_entry`); no new function was reached.
  - So a different song does not reach the SoundMacro command handlers. The game's 201 macros use about 15 opcodes (docs/046 §5), so the handlers for the other opcodes most likely never run in normal play.
  - Those handlers need the synthetic or perturbed contexts that docs/056 §9 allows for V3. `song1`, `song2` and `pause` are ready to run but were not run.
- **Not done:** the gate re-run (`emu/cases.py` → `choose.py` → `gamecore/wave2/musyx/test.sh` → `status.py`). `cases_entry.txt` and `STATUS.md` are unchanged at 182 PASS / 96 UNTESTED.
- **Missing songs:** songs 3, 5, 7–11 and battle, stunt, results and credits need routes. Getting them needs:
  - frontend menu state (docs/042/054), or a video plugin that renders, to steer by;
  - or the archived stunt/battle dumps (`dumps/m64-stunt`, `dumps/m64-content`) as parent-capture contexts in `discover.py`.
- **Engine residue (the 181 functions the matching repo never matched):** 179 of them are now built into the musyx batch.
  - 170 come from m2c/ghidra/attempt candidates or from earlier overrides (for example the SoundMacro VM `func_80023E9C` and its handlers, which run on designed per-opcode cases). The oracle picked the candidate only where a context exists. 57 of the 170 still have no case line, so their candidate is unverified.
  - 9 had no C anywhere. They were hand-decompiled from the disassembly into `gamecore/wave2/musyx/overrides/`:
    - voice allocation `func_8001F13C`;
    - the sample-cache/PI-DMA resolver `func_80012730`;
    - the 3D emitter `func_8001C860`;
    - the GSM 06.10 speech decoder chain `func_800268D0` → `func_80026640` / `func_80026558` → `func_80026360`;
    - two small helpers.
  - Each of the 9 is VALIDATED by the shared evidence oracle on designed `patch=` cases built from real dumps (`tools/port2/musyx/designed.py`), with manual source mutants killed. Every survivor was shown to be equivalent (table in `gamecore/wave2/musyx/STATUS.md`).
  - Evidence gate: 213 VALIDATED (was 204), 0 FAIL.
- **Superseded by §7–§10 (2026-11-09):** `func_80012D18` and `func_8001A658` are decompiled and VALIDATED. So are the 3 speech asm islands and the reach-order stubs. The song routes are in §9.
- **Pipeline once the engine runs:** the recorder is the end-to-end check. Native engine + mixer from the same state must give the same SFD voice state as `tasks.bin` (byte compare of the pre chunks) and the same audio within §4 tolerances. This is now done (§8).

## 7. The audio thread / task path (host drivers + reach-order ports)

The N64 runs the audio side on four threads. On the host, each one's decompiled loop body
runs once per message the host delivers. The bodies stay ROM code: queues, messages,
callbacks and clock are all on the RDRAM mirror through `pp_call`. Only the blocking receive
becomes a NOBLOCK receive of the message just posted (docs/060 thread policy).

| thread (ROM) | host driver | what one step does |
|---|---|---|
| audio thread `dma_wait_complete` 0x8008AA40, queue 0x80152788 | `gc_audio_post_retrace` + `gc_audio_thread_step` | retrace message → frame callback `*0x8011EAA8` = `func_80013DEC` (sequencer, subframe loop, SFD build, task to the scheduler), clock 0x80152748 += 0x8002AFB8 (wrap 14400); pre-NMI → 0x800205E4 |
| AI thread `func_80010A40`, queue 0x800381F8 | `gc_audio_ai_step` | OS_EVENT_AI → play index 0x80038288 + 1 mod nbuf, `osAiSetNextBuffer(buf[i], 768)` |
| DMA-list thread `task_complete_signal` 0x8008AC74, queue 0x80153E68 | `gc_dma_thread_step` | each PI completion → next request of the list `func_8008ABE4`; list done → idle + jam its completion message. MusyX streams sample-cache lines and codebooks through it (`*0x80038010` = `struct_init_and_call` 0x8010FD1C). **Without it only the first request of each list ran: sample bytes went wrong after 2,763 subframes.** |
| scheduler (RSP stage only) | `gc_audio_sched_audio_tasks` → `gc_audio_sp_task_start` | audio OSScTask from the scheduler queue → mixer (`gc_audio_submit_task`) → done message 0x80152750 (`__scTaskComplete`). Labelled scaffolding until the scheduler thread runs natively (docs/072 `boot_run` has it). |

`gc_audio_vi_tick()` is one 60 Hz frame. Its order follows the thread priorities:
1. pending scheduler task;
2. AI interrupts at 22047/192/60 per frame;
3. retrace → callback;
4. DMA list;
5. the new task → mixer.

Reach-order ports (the native run, `tools/audio/native`, first hit loud stubs):

- `func_8002C5E0`: D-cache walk, returns the end. MusyX override.
- `osAiSetNextBuffer` 0x8000BE70: class h. The RDRAM part (hdwrBugFlag 0x8002C3C0, the -0x2000 start fix) is ROM-exact; the AI registers become host variables. The busy path cannot happen on the host: the AI thread queues a buffer only on "buffer done".
- `osYieldThread` 0x80010110: class h, no-op. The host runs thread bodies to completion, so "yield and resume" leaves no trace.
- The last 2 are in `gamecore/ported/hand/audio_adapters.c`.

After those, 0 stubs. 3 more musyx functions ran outside the merged registry (UNTESTED): `func_80013DEC`, `func_80014650` and `func_80018B3C`. They are now VALIDATED on designed cases (§10).

Boot reach (docs/072 sec. 6), the two audio stubs of the threaded boot:
- **`0x800A5D34` audio start-up: ported** (`overrides/func_800A5D34.c`). It creates the DMA-list thread (id 3, pri 10) and the audio thread (id 9, pri 9), loads resources 6/7/8 and starts the engine. 55 oracle differentials pass:
  - the re-init path;
  - the first call with the running thread at priority 0x7F, so the two osStartThreads enqueue instead of switching;
  - a stopat prefix.
  - (2026-11-09 audit, §11.2: 36 of those 91 differentials were REF faults and every case patched 0x8002C630 = 0, so the re-init path never ran on a live engine. Fixed: 195 cases, 0 REF faults.)
- **`0x800992AC` sound-command thread: ported (§11.1).**

## 8. Headless proof: menu music from the decompiled engine (tools/audio/native)

`tools/audio/native/prove.sh [FRAMES]` builds `native` and runs it from the main-menu dump `dumps/musyx/rec/menuwav/rdram_f02400.bin.gz` (song 6, no input). It then compares against the emulator recording of the same session, `tasks_4860.bin.gz`, recorded by `tools/audio/rec/run.sh menuwav` with `M64DUMPS`.
- **What `native` links:**
  - the production library (`gamecore/ported` `make lib`: merged registry + hand adapters + shims + loud stub);
  - the musyx batch ports production lacks, counted, now none;
  - `gamecore/audio`.
- **What `native` writes:**
  - `sfd.bin`: every SFD plus the bytes each voice references;
  - `native48.wav`: the app path, `audio_out` ring, 48 kHz sinc;
  - `native22.wav`: N64 rate;
  - `calls.tsv`.
- `NATIVE_AISCHED=file` replays per-task SFD counts. It was not needed.

Results (4,500 frames = 75 s):

| check | result |
|---|---|
| stubs hit / musyx functions run outside production | **0 / 0** (114 musyx functions executed) |
| SFD gate (`compare_sfd.py`) | **8,614 / 8,614 subframes identical**: voice records (mixer-read bytes; fields a path leaves unwritten are masked: they hold whatever an earlier block left in that double buffer) **and** every sample-cache / codebook byte a voice references |
| N64 rate (`snr.py`, cubic) vs the emulator's RSP output | SNR 24.93 dB, corr 0.9985 = what the mixer gives on the emulator's own SFDs (mixval, same tasks) |
| 48 kHz (`metrics.py` + `check.py`, §4 tolerances) | **PASS**: envelope r 0.997, 0.13 dB; spectral 0.999 (10 kHz 0.996); onsets 225/225 at 0 ms; pitch 0.33 cents; balance 0.00 dB |

Two host bugs were found this way and fixed in this lane:
1. A dump can hold a pending retrace and a queued task. They are handled before the first new retrace, otherwise the task was rendered twice.
2. The DMA-list thread was missing (§7).

## 9. Captures: songs, modes (tools/audio/rec, dumps/musyx)

`m64rec` takes two new options:
- `M64STATE`: load another lane's archived savestate at frame 0.
- `M64POKE`: `frame:addr:bytes`, a designed RDRAM write.

`run.sh` now has a wall-clock cap (`M64REC_TIMEOUT`, default 60 s). A hung game keeps the audio thread running and once filled 30 GB of `tasks.bin`. Routes (`current_song` per task in `songs.txt`):

| capture (dumps/musyx/songs/…) | from | song |
|---|---|---|
| song0_t1 | `dumps/render/states/tracksel.st`, A ×5 | 0 (TRACK1) |
| song1_t2 | tracksel, D-right ×1 (150-poll spacing), A ×5 | 1 |
| song4_t3 | D-right ×2 | 4 |
| song2_t4 | D-right ×3 | 2 |
| song8_stunt | `st_stunt_start.st` | 8 (stunt) |
| battle_dm | `battle_start.st` | 0 (battle arena) |
| rec/menuwav | boot, START, no input | 6 (menu) |

Each has RDRAM dumps at frames 1500 / 3000 (gz) and the session log. Track select cycles 4 tracks (period 4).

**Not reached (superseded by §11.6: the AUDIO-menu jukebox plays every song id 0..11; the results and credits screens are still not captured):**
- Songs 3, 5, 7, 9, 10, 11; results and credits.
- TRACK5 / TRACK6 need the unlock array (0x80150DD8). Poking it at track select made the game hang (timeout), not load the track.
- Next: the unlocks lane's ALL TRACKS cheat input (docs/054), or a savestate past a finished race for results.

The dumps feed real frame-callback contexts. `capture NAME DUMP 80013DEC 4 pre=<frame-safe>` runs for every function the native run executes (`tools/port2/musyx/native_reach.txt`, 113) on the 15 menu / song / mode dumps.

## 10. Numbers (GC_BUILD_DIR=/tmp/audio-build6)

- **Batch STATUS:**
  - 464 functions: **320 PASS** (was 266), 144 UNTESTED, 0 FAIL.
  - `status.py` now takes the evidence oracle's verdict when the batch oracle has no context (designed patch= cases): 50 rows.
  - **Correction (§11.7):** the batch oracle itself passed **270** of them; the 320 counted the 50 rows `status.py` promotes from the evidence oracle. The number to quote is the batch oracle's (`test.sh`: "PASS wave2-musyx oracle: N/..."); STATUS.md now prints the split.
- **Evidence:** **228 VALIDATED** (was 213), 95 VACUOUS (was 100), 0 FAIL; 36,700 differentials.
- **Levels** (`tools/port/report.py`): musyx V2+ **106** (was 95), of which **V3 71** (was 0) and V2 35; V1 122; UNTESTED 141.
- **Mutation pass** (`tools/port/mutgate_w2.py musyx`): 228 functions, 899/1125 = 80 % killed on executed lines.
  - Hand overrides were never mutated before. `body()` looks for the generated-port marker "mechanically ported", so the pass found no body in an override.
  - Every override now has a "hand decompiled, not mechanically ported" comment above its definition, so the pass reaches them. Examples:

    | function | killed / mutants |
    |---|---|
    | func_80027B44 | 7/7 |
    | func_800277D0 | 7/8 |
    | func_8001A658 | 7/8 |
    | func_80012730 | 7/8 |
    | func_800278C4 | 6/8 |
    | func_80012D18 | 5/7 |
    | func_800A5D34 | 4/8 |

  - An example survivor that is equivalent: func_800278C4 copying 121 instead of 120 history words. The extra word is the first one the synthesis loop overwrites.
- **func_80012D18 stays V1.** Its branch-outcome ceiling is about 70/92 (IDO trap guards and the IRIX arm of the f64→u32 sequence can never execute), below the 80 % V2 bar.

New files:
- `gamecore/audio/audio_thread.{c,h}`
- `gamecore/ported/hand/audio_adapters.c`
- musyx overrides `func_80012D18`, `func_8001A658`, `func_8002C5E0`, `func_800277D0`, `func_800278C4`, `func_80027B44`, `func_800A5D34`
- `tools/audio/native/*`
- `tools/port2/musyx/designed_audio.py`, `native_reach.txt`
- `dumps/musyx/rec/menuwav`, `dumps/musyx/songs`

## 11. Boot with the audio threads running (2026-11-09, GC_BUILD_DIR=/tmp/audio-build6)

Starting point (recorded before any change, `dumps/musyx/boot/modes_table.txt`,
`baseline_logs/`): every mode's first own stub was the audio start-up's `0x80020598` at
field 1 (frames before the first own stub: **0** in all 6 modes); the title ran on with 4 stubs.

### 11.1 Ports (reach order)

| addr | function | source | evidence |
|---|---|---|---|
| 0x80020598 | MusyX init (start-up) | generated (wave-2 candidate) | PASS, real power-on entry |
| 0x80010840 | engine start (first call) | generated | VALIDATED: power-on entry, running thread at 0x7F + stopat variant |
| 0x800143C0 / 0x80010C68 / 0x80014374 / 0x80014198 / 0x80011104 / 0x800114C0 / 0x80010DD8 | its callees | generated | real power-on entries; 0x80014374 / 0x80010DD8 also designed arguments |
| 0x8000BF00 | osAiSetFrequency | hand (`overrides/osAiSetFrequency.c`) | batch PASS 12/12 (return value; evidence VACUOUS by rule: its only stores are the AI registers, host variables `gc_ai_dacrate` / `gc_ai_bitrate`) |
| 0x80010A40 | AI thread | generated | VALIDATED 27 differentials: `inject=` AI events / ignored message / paused flag / 16-24 buffers / 22050-22051-44100 Hz, the 0xFF exit on a pre-filled queue |
| 0x8001536C | resource push (x4 at start-up) | generated | 6 real entries |
| 0x80014E64 / 0x80014E1C / 0x8001671C / 0x8001605C / 0x80014CFC / 0x80015318 / 0x800156E8 | its callees | generated (0x80014CFC hand, earlier) | real entries; 0x80014CFC / 0x80014E64 stay VACUOUS (only home-slot spills / a lookup result) |
| 0x800992AC | sound-command thread | **hand** (`overrides/func_800992AC.c`) | **VALIDATED 468/468**: every captured command (power-on, menus, race, pause: ops 0-7, 9-11 real) through `inject=80007270:<msg>:0` (the oracle answers the queue and the lock receives, stops at the next receive), the retrace path (`func_80098FB8`), designed op 8, >= 12, every node state, op 2's match loops (both lists, each key), op 0 / 10 operand variants; ROM branch outcomes 115/134 |
| 0x800178B0 / 0x8001785C / 0x80014E90 / 0x80015D68 | song start (sequence constructor) | generated | real in-play entries (`dumps/musyx/cap/reach_*`) |

The thread port keeps the ROM's IPA calls (`audio_effect_setup` / `audio_pitch_adjust` take
their node in s0); `0x800959DC s0` was missing from `gamecore/wave2/musyx/ipa_maps.txt` (the
musyx oracles read only that file, and lines after its "must stay LAST" comment are not parsed).

### 11.2 0x800A5D34 audit (designed cases, `designed_audio.boot_init_cases`)

- The 36 REF faults of the old 91: the "first call" re-created threads 3 / 9 while they were
  still linked into the run queue / a message queue of the live dump, so `__osEnqueueThread`
  walked into NULL. The first-call cases now unlink both threads from their queue and from
  `__osActiveQueue` (the state power-on has), set no gfx task in flight (0x8002EB70 = 0:
  `tire_compound_set` spins on it) and the running thread at 0x7F.
- Re-init now runs on the **real engine** (0x8002C630 as dumped, 1): engine lock free and
  no waiter (`FRAME_SAFE`), voices idle so `func_800202C4`'s poll succeeds, the four
  `func_800154A4` pops on the dump's real resource stack (plus stack empty / one entry);
  a busy-voice variant stops at the 2nd poll; a "whole re-init" variant (no AI buffer, no DMA
  list in flight: nothing for `func_80014140` / `func_80011848` to wait for) runs through
  `func_800108E0` and the tail. a2 = 1 (the 0x80151960 boundary) and byte args >= 0x80 added.
- Plus the real power-on entry (w2cap), up to the first resource load (the loader thread
  answers it: a context switch).
- Result: **249/249 differentials, 0 REF faults**, ROM branch outcomes 13/16; mutation 22/31:
  the 9 survivors are the 3 home-slot spill stores (shadow stack, not RDRAM) and 6 `u8 -> s8`
  reads of the spilled byte arguments, equivalent because both callees take the low byte only
  (`andi a1,0xff`, `lbu` of the spill).

### 11.3 Captures (w2cap, own copy `W2_HOME=/tmp/m64-audio/w2`)

`tools/port2/musyx/emu`: `W2_HOME` / `W2_OUT` added (own emulator copy, capture dir name).
Sessions `bootmenus` (power-on + menus, `boot.targets`), `race` / `pause` (`cmd.targets`),
`reach_*` (`reach.targets`: the UNTESTED functions under the song-start / command / frame
paths; only 0x800178B0, 0x8001785C, 0x80014E90, 0x80015D68 are reached in play).
`tools/port2/musyx/boot_cases.py` writes `cases_boot.txt` (`entry` / `direct`: both oracles)
and `cases_boot_designed.txt` (`inject=` / `patch=` / `stopat=`: evidence oracle) from the
archive `dumps/musyx/cap` (298 files, 159 MB; the emulator is deterministic: a re-capture
regenerates identical case files). `gamecore/wave2/musyx/test.sh` runs both.

### 11.4 Hearing it: what the boot kernel still lacks (boot lane)

`tools/audio/boot/bootaudio` (+ `build.sh`) is the boot with the audio RSP task sent to the
mixer and a WAV out. On the unchanged boot kernel the audio thread runs (frame callback
0x80013DEC every retrace) but no audio task is ever built: the frame builds subframes up to
the AI play position, which only the AI "buffer done" interrupt advances, and the kernel
delivers none. `tools/audio/boot/boot_ai_event.patch` (against `gamecore/boot/boot_os.c`,
**proposal, not applied**) adds (1) the AI FIFO timing: the queued buffer plays len/4 frames at
osViClock / (AI_DACRATE + 1) (`gc_ai_dacrate` from `osAiSetFrequency`), then OS_EVENT_AI; (2)
cartridge PI reads given as `0xB0000000 | offset` (MusyX sample streaming) mapped to the
offset. With it (`BOOT_DIR=<patched copy> OUT=bootaudio_ai tools/audio/boot/build.sh`):
`title_menu` script, 1200 fields: 1197 audio tasks, song 6 from START, 0 stubs; the WAV
(`dumps/musyx/boot/boot_title_menu_48k_ai_proto.wav`) is silent until the menu, then the menu
music (RMS 5000-16000 per second; 1269 of 1.9 M samples at full scale). Not yet compared
sample-by-sample with the emulator (timing differs from the recording's).

### 11.5 Boot gate (`tools/playable/run --modes`)

| mode | frames before first own stub (was) | first own stub | stubs |
|---|---|---|---|
| title | **439 = whole run, 0 stubs** (0) | none | 0 |
| title_menu | 591, none (0) | none | 0 |
| race / stunt / obstacle / battle | 203 (0) | 0x8039842C (front-end overlay) | 1 |
| menu_audio / menu_options | 892, none | none | 0 |
| menu_video | 243 | 0x8010F218 (indirect) | 1 |
| attract | 291, dies at field 601 | (`0x80095FD8`, a heap-list routine, NULL+0xC; it died there with the audio stubs too, docs/072 sec. 5) | |

(menu_* / attract scripts were added by the boot lane during this task; the mode scripts
were lengthened to 2400 fields.) No mode reaches an audio stub; `tools/playable/other_lanes.txt`
has no audio line any more. Tables and logs: `dumps/musyx/boot/`.

### 11.6 Song routes (`tools/audio/rec`, `dumps/musyx/songs/jukebox`)

The AUDIO menu (main menu row 3, then row 2) is a jukebox: each D-right starts the next song.
`sched/jukebox.sched` (title -> START -> D-down x3 -> A -> D-down x2 -> D-right x13, 600 polls
apart) plays **every song id 0..11** in order (`songs.txt`: task index of each change);
`rdram_fNNNNN.bin.gz` is one RDRAM dump in the middle of each song (current_song checked in
each dump: f02065 = 0 ... f05236 = 11). `designed.py` picks them up as real frame-callback
contexts (1,332 case lines). Not captured: the results and credits *screens* (a
finished race; no main-menu row leads to credits: rows 4-9 probed, `sched/mmrow*.sched`);
which song ids they use is open.

### 11.7 Numbers

- **Batch oracle** (`test.sh`, the number to quote): **287 / 466 PASS** (before this task:
  270 of 464; docs/063 sec. 10 said 320 by counting the 50 rows `status.py` promotes),
  0 FAIL, 179 UNTESTED.
- STATUS.md: 344 PASS = 287 batch-oracle + 57 promoted from the evidence oracle
  (VALIDATED on designed / inject= cases); the summary now prints the split.
- **Evidence oracle:** **249 VALIDATED** (was 228), 97 VACUOUS, 0 FAIL, 38,618 differentials.
- **Levels** (`tools/port/report.py`, musyx): V2+ **112** (was 106), V3 **72**, V2 40; V1 137.
- **Mutation** (`mutgate_w2.py`): func_800992AC **212/223** (7 more equivalent: identical
  object), func_800A5D34 22/31 (9 equivalent, 11.2), func_80010A40 20/28, func_800178B0 25/38,
  func_8001536C 24/35. (The thread's helpers are mutated too: they sit after the marked
  definition, inside the range `body()` takes.)
- `func_8002C5E0.c` comment corrected: it returns `a0 + 16 k` (a0's alignment kept, not a line
  address) and its six callers use the result as a D-cache high-water mark, not a write cursor.

New / changed files: `gamecore/wave2/musyx/overrides/{func_800992AC,osAiSetFrequency}.c`,
`overrides/func_8002C5E0.c` (comment), `cases_boot.txt`, `cases_boot_designed.txt`,
`cases_designed.txt` (regenerated), `ipa_maps.txt`, `test.sh`, `STATUS.md`, `registry.c`,
`sources.mk`; `tools/port2/musyx/{boot_cases.py,designed_audio.py,status.py,engine_batch.py,
batch_engine.txt}`, `tools/port2/musyx/emu/{w2cap.c,build.sh,run_session.sh,sessions/{boot,cmd,reach}.targets,sessions/bootmenus.input}`;
`tools/audio/boot/{bootaudio.c,build.sh,oracle1.sh,rd.py,boot_ai_event.patch}`;
`tools/audio/rec/sched/{jukebox,audiomenu_probe,amprobe0-2,mmrow4-9}.sched`;
`dumps/musyx/{cap,boot,songs/jukebox}`; `tools/playable/other_lanes.txt`.

## 12. Sound in the app's race path: the sound-command thread (batch 8, GC_BUILD_DIR=/tmp/audio-build6)

### 12.1 Root cause of the "handle 0x2" faults

The app (gcb.c) STUBs four calls in its snapshot path:
- 0x800E0050, engine sound;
- 0x80091E5C `client_sync`;
- 0x80091F34;
- 0x80091CA4 `entity_transform_calc`.

With `GCB_SOUND_STUBS_OFF=1` their production ports fault as "bad address 0x00000002": 418 faults per 900 ticks on Track 2, 13,639 over the 31 start images.

Reproduced headless (`tools/audio/app`, below). The backtrace is:
car update 0x800E56F8 → 0x800E05F0 → 0x800E0050 → `client_sync` → `entity_transform_calc`.

`entity_transform_calc` does the following:
1. It takes a command block from the 128-entry pool 0x80142DD8 (`func_80091B00`: the first block with busy byte +3 == 0).
2. It stores `Msg.type` at block + 2.
3. It posts the block to CMDQ 0x801427A8.

Each block is freed (busy = 0) by the **sound-command thread** `func_800992AC` (thread 10, pri 10) after it ran the command.

The snapshot path never ran that thread. So the following happened:
- After 128 commands the pool was full.
- `func_80091B00` returned NULL.
- The store went to NULL + 2.

It was not a stale snapshot handle. The handles are live, and the same ports run fault-free once the thread runs (12.2).

Evidence that the N64 never fills the pool:
- **Thread priorities** (decompiled boot, `[boot] osCreateThread` lines):

  | thread | pri |
  |---|---|
  | game | 5 |
  | gfx list | 6 |
  | sim | 7 |
  | audio | 9 |
  | sound-command thread | 10 |
  | DMA list | 10 |
  | scheduler | 12 |
  | AI | 122 |

  So the command thread outranks every sender.
- **Mechanism:** a send wakes it at once, it takes the block, and it runs the command when the sender returns the lock 0x80142728.
- **Snapshots:** every app start image (5 inspected) has pool usage 0 and only the pending retrace on CMDQ.

### 12.2 Host model (gamecore/audio/audio_thread.{c,h})

- **`musyx_sound_cmd_handle(msg)`** (wave2/musyx override `func_800992AC.c`) is the thread's loop body, split out unchanged. It does one of two things:
  - retrace → `func_80098FB8`, the per-frame sound update with `engine_sound_sync`;
  - otherwise lock → dispatch → busy = 0 → unlock.

  The thread entry calls the same function. The batch oracle still passes, the evidence oracle still gives VALIDATED, and the mutation result is 212/223 again (11 survivors, 7 equivalent), so V3 is kept.
- **`gc_sound_cmd_step` / `gc_sound_cmd_drain`:**
  - One step takes one CMDQ message into the thread's receive slot. With the lock taken it keeps the message and returns -3, as the ROM thread blocked on the lock does.
  - The return values are 1 = retrace, 2 = command, -1 = empty, -3 = blocked.
- **`gc_sound_cmd_attach()`** (snapshot path only) wraps `osSendMesg` 0x800075E0 and `osJamMesg` 0x80007440 so that after a send to CMDQ or to the lock the thread runs. That is the context switch the priority causes on the N64.
  - It is not installed by default: under `boot_run` the real thread runs, and in the oracle the ROM side has no thread.
- **`gc_sound_cmd_post_retrace()`:** the thread is a scheduler client too.
- **`gc_audio_vi_tick` order:**
  1. retrace to both clients;
  2. the command thread (pri 10);
  3. the audio thread (pri 9).

  It also clears a "thread running" flag a fault guard's longjmp may have left set.

Checks:
- `tools/audio/native/prove.sh` still passes with the thread running and attached:
  - 8,614 / 8,614 SFDs identical;
  - 48 kHz PASS;
  - 0 stubs;
  - 115 musyx functions executed.
- **Pool and queue** (`APPAUDIO_TRACE`, 600 ticks on T1, battle 3, obstacle 1): pool usage and CMDQ length are 0 after every tick, as in the start images.
- **App path** (`tools/audio/app/sweep.sh 900`, `dumps/musyx/app/sweep_900.txt`), all 31 start images:

  | configuration | faults |
  |---|---|
  | today (STUBs) | 0 |
  | ports without the thread | 13,639 |
  | ports + thread (proposed) | **0**, 167,074 commands run |

- **Engine sound, Track 2:**

  | codebook slot | STUBs | ports + thread |
  |---|---|---|
  | engine 0x801AF7A0 | 2 distinct pitch steps | 382, 1951..7296 |
  | engine 0x801AF8A0 | 2 distinct pitch steps | 416 |

  So the pitch now follows RPM with gas from tick 30.

### 12.3 What the app lane must change (Rush2049-Mac/Sources/GameCoreBridge/gcb.c)

1. Delete the four sound STUBs: `h_engine_sound`, `h_voice_stub`, `hi_esnd`, `hi_v1`..`hi_v3`, `sound_stubs[]` and the `GCB_SOUND_STUBS_OFF` switch.
2. In `gcb_init`, inside `if (!boot)` (after `pp_hand_add(&hi_sp_task)`), call `gc_sound_cmd_attach();`. `#include "audio/audio_thread.h"` is already there.
   - Order: after `pp_hand_install()`. It chains to whatever is registered for the two sends.
   - It must stay out of the `RUSH_BOOT=1` path.
3. Replace the static `audio_vi_body` with `gc_audio_vi_tick()`, and delete `g_ai_acc`.
   - The library now does the sequence gcb copied, plus the command thread's retrace and drain.
   - Keep `vi_retrace()` before it, and keep it inside `guarded_call0`.
4. In `audio_resume`, replace `g_ai_acc = 0;` with `gc_audio_vi_reset();`. Call it whenever a start image is loaded, also when audio is not driven.
5. Keep the resume body (pending retrace / task) as it is.

`tools/audio/app/appaudio` with `APPAUDIO_NEW=1 GCB_SOUND_STUBS_OFF=1` is exactly this change applied from outside gcb. The only difference: one call earlier than gcb's field count, which nothing on the audio side reads.

### 12.4 Tools

- `tools/audio/app/build.sh`: the app's own merge script (`Rush2049-Mac/scripts/build_gamecore.sh`), run with its output redirected to `$GC_BUILD_DIR/appout`, plus gcb.c (read only). Nothing in the app tree is written.
- `tools/audio/app/appaudio RES SNAP TICKS [WAV]`. Environment options:
  - `APPAUDIO_NEW`: the proposed change;
  - `APPAUDIO_GAS`;
  - `APPAUDIO_TRACE`: pool / queue per tick;
  - `APPAUDIO_CB`: voice-subframes per codebook;
  - `APPAUDIO_VTRACE`: per voice: codebook, pitch, gain.
- `tools/audio/app/sweep.sh [TICKS]`: every start image, three configurations.

## 13. Output level: saturation, and gc_audio_vi_reset

**Saturation.** `tools/audio/rec/mixval` `MIX_CLIPSTAT=1` with `MIX_SAT=-1` checks every sample where the float mix leaves s16 against the emulator's RSP output for the same SFD:

| session | float mix outside s16 | of them reference at exactly 32767 / -32768 | all reference full-scale samples | rms error there: clamp / s16 wrap |
|---|---|---|---|---|
| race | 26,080 | 18,644 | 18,960 | 1,357 / 60,411 |
| menus | 29,594 | 24,344 | 24,637 | 1,566 / 60,158 |
| idle | 10,247 | 8,599 | 8,693 | 1,404 / 59,879 |

So the game's mix is saturating s16, not wrapping and not scaled down: 98 % of the reference's full-scale samples are where our sum overflows.

Saturating after every voice instead of once (`MIX_SAT=1`, voice order) is worse:

| session | per voice | once |
|---|---|---|
| race | 27.38 dB | 27.47 dB |
| menus | 26.45 dB | 26.76 dB |

So `mixer.c` saturates the finished mix (`gc_mixer_sat_mode` 0). It does this before the host master gain, which is a volume control: 1.0 = N64 level, and no gain is invented.

Results:
- The menu proof still passes (§8).
- The app path peak went from 2.148 (and 1.1–2.06 on race images) to **1.000**.
- Full-scale fraction: native22 0.48 % against the reference's 0.40 %.

New gate: `test_mixer.c check_clip` on `fixtures/mixer_clip_tasks.bin.gz` (race tasks 900..931, 93 KB):
- 29 reference full-scale samples, 26 reproduced, rms 108;
- 0 samples beyond s16;
- mutant `no_sat` is killed. Mixer mutants: 7/7 killed.

**`gc_audio_vi_reset()`.** It restarts the AI-interrupt carry (now a file static) and the command thread's held message and running flag. Call it after loading a start image (§12.3 step 4).

## 14. The booted game: audio tasks and the song

**AI interrupt.** The boot kernel (`gamecore/boot/boot_os.c`) still delivers no AI "buffer done" interrupt. The playable runner shows `audio=0` in every mode. "Once the frontend lane raises the AI interrupt" has not happened yet.

The proposal `tools/audio/boot/boot_ai_event.patch` still applies (`patch -p3` in a copy of gamecore/boot). With it (`BOOT_DIR=<copy> OUT=bootaudio_ai tools/audio/boot/build.sh`):
- `title_menu`, 3000 fields: 2,997 audio tasks and 5,742 AI buffers, one task per field; song 6 from the first START (field 301: `music_track_control(1.0, 100 ms, 0, 1)` / `(1.0, 50, 1, 0)`, then `func_800979A0(6, 1)`, the same arguments as the emulator's commands); 0 stubs.

**Does the song match?**

1. Reference: the emulator recording of the same route, `tools/audio/rec/sched/tmlike.sched`. On the ROM, state 4 starts song 6 by itself, then one START gives the main menu.
2. Comparison: `tools/audio/boot/compare_song.py` cuts both at the song's first sound and refines the cut by envelope cross-correlation. `metrics.py` / `check.py` then compare 37 s (`dumps/musyx/boot/batch8/metrics_boot_title_menu_song06.txt`).

| metric | value |
|---|---|
| spectrum 5k / 10k | 0.993 / 0.986 |
| onsets found | 100 % |
| pitch | 1.95 cents |
| balance | 0 dB |
| envelope r | **0.75 (FAIL)** |
| onset median | **10 ms (FAIL)** |

The cause is a steady tempo difference (`tools/audio/boot/lagscan.py`, `lag_boot_vs_emulator.txt`):
- The emulator's events fall behind the boot's by 2.5 ms per second, reaching +65 ms at 34 s.
- So the boot plays the song **0.25 % faster**.

Localised so far:
- **Native from the boot's own state, same engine** (`tools/audio/native` from the boot's field-600 RDRAM): it continues the boot's song with envelope r 1.000 and lag 0 over 16 s (`lag_native_vs_boot.txt`). Native from the emulator's state matches the emulator (§8: 225/225 onsets at 0 ms over 75 s).
- **Equal between boot and emulator:**
  - AI frequency 22047;
  - clock increment 1/60 per retrace (0x8002AFB8);
  - SFDs per retrace: 1.9146 emulator, 1.9139 boot (0.04 %);
  - the song-start command and its arguments.

So the engine steps identically, and the difference is in state that both runs give the song at its start, or in game-side timing before it. **Open.** It needs an RDRAM diff of the sequencer's song state at song start, boot against emulator. The emulator side is `M64DUMPS` at the frame of `cmdop00` (poll ~313); the boot side is `bootaudio --dump` at field 301.

**Boot vs ROM divergence found on the way (frontend / boot lane).**
- Without input, the ROM goes from the start-up screen (state 2) to state 4 at VI frame 92 / field ~229 by itself: song 6 starts, then attract (state 8) at about frame 300. Evidence: `tools/audio/rec/run.sh idle` with `M64DUMPS`; state 0x801174B4 in the dumps of frames 91 / 92 / 100 / 300.
- The decompiled boot goes from state 2 to **0x40000000** at field 210 and waits there for START. With the AI patch too, so audio is not the cause.
- So the "title" script's 0x40000000 is a state the ROM does not enter on this path.
- The attract death (0x80095FD8 NULL+0xC, a heap-pool free, docs/072 sec. 4.6) also happens with audio running. It is not audio.

## 15. Captures: the results-screen song (tools/audio/rec, dumps/musyx/songs/song5_stunt_results)

- **Route:** `sched/stuntend.sched`: the stunt arena savestate `dumps/render/states/st_stunt_start.st`, no input, 15,000 VI frames. The round runs out at task 17,670, the state becomes 0x02000000 (round over / results) and **song 5** starts.
- **Archived:** RDRAM at f08000 (round, song 8) and f10000 / f12000 (results, song 5), `songs.txt`, `session.log`.
- `designed.py` now globs `songs/*/rdram_f*.bin.gz`. It added 595 frame-callback / audio case lines (`cases_designed.txt` 19,289 lines). The evidence oracle passes them all (39,388 differentials).
- Every song id 0..11 has a real route, via the jukebox (§11.6) and this one.
- **Credits:** still no route. No main-menu row leads there (rows 4-9 probed, §11.6).

## 16. Numbers and gates (batch 8, GC_BUILD_DIR=/tmp/audio-build6)

- **Boot gate** (`tools/playable/run --modes`): identical to the start of the task.
  - Before: `dumps/musyx/boot/batch8/modes_start.txt`; after: `modes_end.txt`.
  - title: 439 frames, 0 stubs, whole run.
  - title_menu: 591, 0 stubs. menu_audio / menu_options: 892.
  - race / stunt / obstacle / battle: 203. menu_video: 243. attract: 291 (dies at 601, not audio).
  - The first stub of the four mode scripts is now 0x80394DD8. It was 0x8039842C, which other lanes ported meanwhile; their frames-before count is still 203.
- **Batch oracle:** 287 / 466 PASS, 0 FAIL.
- **Evidence oracle:** 249 VALIDATED, 97 VACUOUS, 0 FAIL, 39,389 differentials (was 38,618).
- **Evidence-directed contexts:** `tools/port/evidence_ctx.py --batch musyx`, first run for this batch, `gamecore/wave2/musyx/test/cases_gate_evidence.txt`. 6 kept lines over 234 targets: 2 second dumps and 4 branch-outcome lines.
- **Levels** (`report.py`): musyx V2+ **113** (was 112): V3 72, V2 41. V1 only 136, VACUOUS 97.
  - Most V1 rows miss V2 by one branch outcome (e.g. 15 functions at 3 of 4 outcomes). No real or one-perturbation context reaches those outcomes, so per-function designed cases are the next step.
- **Mutation:** func_800992AC 212/223 again after the split (`mutgate_w2.py --per 240`, archived).
- `gamecore/audio/test.sh`: 23 checks pass, 7/7 mixer mutants killed.
- `tools/audio/native/prove.sh 4500`: PASS.

New / changed files:
- gamecore/audio:
  - `audio_thread.{c,h}`: sound-command thread, attach, `gc_audio_vi_reset`;
  - `mixer.c`: saturation;
  - `test_mixer.c`, `test.sh`, `fixtures/mixer_clip_tasks.bin.gz`, `STATUS.md`.
- `gamecore/wave2/musyx/overrides/func_800992AC.c`: the loop body split out. Also `gamecore/wave2/musyx/test/cases_gate_evidence.txt`.
- tools:
  - `tools/audio/app/{build.sh,appaudio.c,sweep.sh}`;
  - `tools/audio/native/native.c`: KSEG1 workaround removed, per-run stub view, the thread;
  - `tools/audio/boot/{compare_song.py,lagscan.py}`, `bootaudio.c` (`BOOTAUDIO_ARGS`);
  - `tools/audio/rec/mixval.c` (`MIX_SAT`, `MIX_CLIPSTAT`), `tools/audio/rec/sched/{tmlike,stuntend}.sched`;
  - `tools/port2/musyx/designed.py`.
- dumps: `dumps/musyx/{app,boot/batch8,songs/song5_stunt_results}`.
