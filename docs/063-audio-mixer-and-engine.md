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
them. **Not done:** the app does not call the bridge yet (§5 lists the
changes, all outside this lane). The MusyX CPU engine is still the wave-2
state plus the engine residue: 179 of the 181 unmatched static functions are built,
9 of them hand-decompiled; two (`func_80012D18`, `func_8001A658`) remain (§6). So the app is silent today.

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
per-voice s16 clamping. `GC_MIX_INTERP_CUBIC` at out_rate 0 is the close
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
3. **Host shims** (docs/060): where the audio thread's task reaches `osSpTaskStart`, call `gc_audio_submit_task` with the task's `data_ptr`/`data_size`.
   - It needs the audio thread (`audio_thread_main` 0x8008AA40 → `func_80013DEC`) running natively.
   - Until that runs, nothing produces voice state and the app stays silent.
   - This is ROM logic still missing, not a stand-in.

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
- **Still not decompiled:** `func_80012D18` (3148 B, per-frame synth callee at 0x80013A78) and `func_8001A658` (2812 B, per-voice update loop). Both have no C candidate. They are next.
- **Still VACUOUS / UNTESTED:** 100 VACUOUS and 19 UNTESTED in the evidence report, plus 125 batch functions with no case line at all. Songs 3, 5 and 7–11 still have no recorded route.
- **Pipeline once the engine runs:** the recorder is the end-to-end check. Native engine + mixer on the same input script must give the same SFD voice state as `tasks.bin` (byte compare of the pre chunks), and the same audio within §4 tolerances.
