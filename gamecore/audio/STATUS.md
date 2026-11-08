# gamecore/audio — STATUS

Docs: `docs/046-audio.md` (data, decode), `docs/063-audio-mixer-and-engine.md`
(high-level mixer, output bridge, recordings). Test: `./test.sh` (406 checks with
ROM; 162 fixture-only checks without it; + 8 mixer/bridge checks, always).
Engine: Factor 5 MusyX v1.

| function / unit | addr | tier | validation | state |
|---|---|---|---|---|
| rush LZ decompress (`rush_lz.c`) | func_80004AFC (boot, 0x254 B) | T1 hand | pool byte-exact vs RDRAM; proj/sdir exact except driver-patched fields (masked precisely); 48/48 type-1 ROM files hit the ROM size table | **validated** |
| LZ DMA window refill | func_80004A10 | — | replaced by memory reads (host has the ROM image) | not ported (by design) |
| MusyX ADPCM decode (`musyx_adpcm.c`) | RSP ucode @0x8002A050 (not CPU code) | reimpl. | bit-exact vs the mupen64plus-rsp-hle MusyX v1 decoder (community HLE code), 195/195 samples (CRC list). The emulator AI capture (corr 0.997, sample 260) was produced with that **same HLE RSP plugin**, so it proves sample identity (game CPU picks sample 260 for SFX 43), not the decode. No LLE/hardware capture, no comparison with the RSP ucode disassembly | **validated vs HLE reference only** (ucode-level decode unvalidated: no LLE RSP plugin available) |
| sdir parser (`musyx_data.c`) | data format | — | 195 entries vs RDRAM sdir; driver address = 0xB0039B40+offset | **validated** |
| proj group/SFX parser | data format | — | 16 groups, 119 SFX = the 119 driver-patched bytes; SFX 43 → macro 206 → sample 260 (= emulator capture) | **validated** |
| pool macro lookup + StartSample | data format | — | every macro: one opcode 0x10, ends 0x00; 201 macros start exactly the 195 samples | structurally validated (other opcodes NOT) |
| song parser (event stream) | data format | — | **vs game sequencer state**: 909/909 per-track cursors in 64 RDRAM snapshots (songs 0, 2, 6, 8; slots @0x80044450, stride 0x28) land on a C-parser delta boundary in one of the track's segment regions, with the slot's last-event tick == the C region-local tick, and slot channel byte == C chanMap. Mutations (note/cc/prog sizes, delta accumulation, chanMap) fail it. Also: exact region termination in 12/12 songs; C == Python counts (regression lock only, same author) | **validated: event byte lengths, delta accumulation (region-local ticks), chanMap, track→segment-region list (songs 0/2/6/8)**. NOT validated: long-delta escape (0xFFFF,0 — 23 uses in songs 1/2/3/4/7/9, none before any captured cursor; mutation survives), cc-vs-program and key/velocity/length field meaning (only sizes checked), tempo / tick→time, songs 1/3/4/5/7/9/10/11 against game state |
| RSP task / SFD layout (`musyx_rsp.h`) | OSTask 0x80155248, SFD 0x801A9260 | — | offset asserts; 36 voices of the race dump resolve to ROM samples; out ptrs = AI buffers (also 3 more dumps via tools/audio/trace_rsp_task.py) | **validated** (marked fields) |
| audio_thread_main | 0x8008AA40 (0x1A4) | — | behaviour read from disassembly (doc 046 §1) | **not ported** |
| MusyX per-frame synth | func_80013DEC (0x30C) + callees | — | — | **not decompiled** (next target) |
| SoundMacro VM, sequencer, voice alloc | boot tail ~0x8000F680–0x800277D0 | — | — | **not decompiled** |
| RSP mixer stage → **high-level mixer** (`mixer.c`) | replaces ucode 0x8002A050 | host synth | N64 rate: every recorded SFD of 3 emulator sessions (39,567 SFDs; menus, attract, Track-1 race) vs the block the reference RSP (HLE, comparison only) wrote: SNR 26.8–27.5 dB, subframe corr median 0.9995, p10 ≥ 0.997; 48 kHz: 11 cases (menu song, race mix, engine at 4 RPM ranges, 5 SFX isolated by replaying the tasks through the reference with only those voices) pass envelope/onset/pitch/spectral tolerances (`tools/audio/rec/validate.sh`); fixture test in `test.sh` (+ negative control) | **validated within tolerance vs emulator captures** (docs/056 §9 audio rule; V-levels do not apply: replaces RSP microcode, not a CPU function; not sample-exact by design: band-limited sinc at 48 kHz). Not modelled (never present in any recording): e50 send, delay effect (SFD +0x0C), PCM16 voices |
| host output bridge (`audio_out.c`) | — | host | SPSC ring, 48 kHz pull; fixture test: exact frame count, no drops/underruns, RMS within 0.5 dB; Swift CoreAudio pull checked with a standalone AVAudioEngine harness | **works**; not yet called by the app (docs/063 §5) |
| SFX trigger API | func_80092360 (37 call sites) | — | — | not analysed |

The mixer synthesises whatever voice state is in the RDRAM mirror; in the app
nothing submits audio tasks yet (the MusyX CPU engine / audio thread is not
running natively, docs/063 §6), so the app is silent. No stubs are exported.
