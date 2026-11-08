# 046 — Audio: MusyX identified, every sample and song extracted from ROM

**Status (M4, partial):** the audio engine is **Factor 5 MusyX (N64 "v1")**.
The full signal chain is traced from the AI DAC back to ROM bytes, the ROM's
LZ codec is decompiled, and all audio data is decoded from the ROM alone:
**195 samples (350.9 s of PCM) as WAV, 12 songs, 119 SFX definitions, 201
sound macros, 16 instrument/SFX groups**. Decoded samples are bit-exact
against a reference decoder (community HLE code, mupen64plus-rsp-hle) and
correlate 0.997 with the emulator's DAC output, but that emulator run used
the same HLE RSP plugin, so it confirms sample identity, not the decode
against the RSP ucode (see §4). The song event parser is checked against the
game's own sequencer cursors in 64 RDRAM snapshots (§6). **Not done:** the CPU-side MusyX synth (SoundMacro VM,
sequencer, voice allocation) and the RSP mixer are not decompiled/ported, so
nothing plays music in the app yet. Everything below says how it was checked.

Code: `gamecore/audio/` (C, `test.sh` green: 406 checks). Tools:
`tools/audio/` (Python, ROM → assets). Assets: `assets/audio/`.

## 1. Signal chain (AI DAC → mixer → sample fetch → ROM)

| stage | where | evidence |
|---|---|---|
| AI DAC | 8 buffers × 0x300 B (192 stereo s16 frames) at 0x801A6D20 + n·0x300, rate 22047 Hz (dacrate 2207, NTSC clock) | capture plugin logged every AI_DRAM_ADDR/AI_LEN: exactly these 8 addresses, len 0x300 |
| RSP mixer | OSTask type 2 @0x80155248: ucode 0x8002A050 (0x1000 B), data 0x8002E210, **data_ptr 0x801A9260, data_size 2** | found by scanning RDRAM for M_AUDTASK; identical in 5 dumps |
| voice list | 2 × SFD (0x10 header + 32 voices × 0x50) — MusyX v1 layout; the last voice's +0x44 = AI buffer | `musyx_rsp.h` (offset asserts); voice out-ptrs = the AI addresses above |
| sample fetch | voice +0x40 → 0x100-B codebook copy (cache 0x801AE2A0, 0x6000 B); +0x24 catsrc → 0x600-B sample cache lines (0x801B42C0, 0x60000 B) streamed from ROM | every active voice in 4 dumps (36/40/36/34) resolves: codebook = a ROM sample's codebook, cat0 bytes = slice of that sample (`tools/audio/trace_rsp_task.py`, `test.sh`) |
| ROM | file 9 ("samp", raw, 0x2D2A30 B @ROM 0x39B40) | the driver writes 0xB0000000\|(0x39B40+offset) into each sdir entry it loads (RDRAM sdir) |

CPU side:
- `audio_thread_main` 0x8008AA40 (read from disassembly, not ported): creates
  queue 0x80152788 (8 msgs), registers with the scheduler (osScAddClient
  0x800005D4, sched 0x8002E8E8); loop: on msg type 1 (retrace) it spins while
  `sched+0x274 == *0x8002AFA0` (both non-zero; meaning not verified), then calls
  the function pointer `*0x8011EAA8` = **func_80013DEC** (MusyX per-frame
  synth update, boot segment) and accumulates `*0x80152748 += *0x8002AFB8`
  (= 1/60) wrapping at 14400.0; msg type 4 → func_800205E4.
- `music_thread_main` 0x800992AC: command queue 0x801427A8, pool of 128 × 24 B
  commands at 0x80142DD8 (doc 034; not re-verified here).
- Game-side SFX trigger: `func_80092360(sfx_id, 0, 1, 0)` — 37 call sites in
  main (e.g. func_800B5FC4 plays 0x25/0x26/0x2E). Mapping call sites → game
  events is open.
- The MusyX library occupies the boot-segment tail ≈0x8000F680–0x800277D0
  (424 functions incl. libultra; `rom_symbols.json` boundaries only).

## 2. ROM file system (all read from the ROM)

- main code = raw DEFLATE @ROM 0xB0CB10 → 0x80086A50 (647,072 B).
- **file offset table**: 183 × u32 @0x8011B5BC (main). File i =
  [tbl[i], tbl[i+1]).
- **load type table**: 183 × u32 @0x80123564 (main), used by the loader
  func_80097164: 0 = raw PI DMA, **1 = func_80002660 → func_80004AFC (LZ)**,
  2 = func_800026C0 → inflate_rom 0x80006814.
- **decompressed size table**: 183 × u32 @0x8002E580 (boot, ROM 0x2F180).
- Validation: all 183 files load to exactly the table size (Python); the C
  decomp of the LZ hits the exact size for all 48 type-1 files.

Audio files: 6 proj (0x1AC8), 7 pool (0x30F8), 8 sdir (0x1558), 9 samp (raw),
10–21 songs 0–11. (Files 0–5 are the 6 language text tables, type 2.)

## 3. The LZ codec — func_80004AFC (decompiled, T1)

Flag byte consumed LSB first; 1 = literal byte; 0 = match `b0 b1`:
`dist = ((b0&0xF0)<<4 | b1) & 0xFFF`, `len = (b0&0x0F)+2`, byte-wise copy
(overlap repeats). `dist == 0 && len nibble == 0` ends the stream; return =
bytes written. The ROM streams input through a 0x1000-byte PI-DMA double
buffer (func_80004A10, 0x80084A50/0x80085A50); the host version reads memory.

Validation (`gamecore/audio/test.sh`):
- pool (file 7) decompresses **byte-exact** to the RDRAM-resident pool
  (de-swapped menu dump 0x801A2260, 0x30F8 B);
- proj (file 6) matches RDRAM except byte 9 of each of the 119 SFX entries
  (ROM 0x00, driver writes 0x1F) — test checks exactly that mask;
- sdir (file 8) matches except +2..3 (refcount) and +8..B (driver-written
  0xB0039B40+offset);
- all 48 type-1 ROM files → exact table size.

## 4. Sample format (MusyX ADPCM) — decoder reimplemented

sdir entry (0x1C B, ends at id 0xFFFF): `u16 id, u16 0, u32 offset, u32 0,
u8 base_key(60), u8 0, u16 rate, u32 fmt<<24|num_samples (fmt 3), u32
loop_start, u32 loop_length (0 = one-shot)`. 195 entries, ids 1–298, rates
4181–39069 Hz, 48 looped.

Sample body (in samp at `offset`): 0x100-B codebook (8 predictors × {book1[8],
book2[8]} s16) + 40-B blocks of 64 samples: `[hdrA 4][hdrB 4][nibA 16][nibB
16]`; hdr = two literal s16 samples (each 32-sample frame restarts — no
state carried, random access per frame); nib[0] = predictor<<4 | rshift;
30 residual nibbles placed in the top of an s16 then `>> rshift`; prediction
`(r<<11) + b1[i]·s[-2] + b2[i]·s[-1] + Σ b2[k]·r[i-1-k]`, `>>11`, clamp. Data
after the blocks is padding (0–0x50 B).

Validation:
- **bit-exact** vs the mupen64plus-rsp-hle MusyX v1 `adpcm_decode_frames`
  (built standalone in /tmp as an oracle; rush-2049-recomp compared that HLE
  against the game's own recompiled microcode) for **all 195 samples**
  (4,634,958 PCM samples): Python decoder and C decoder (CRC32 list fixture).
- **emulator end-to-end (sample identity only)**: two deterministic headless runs (capture plugin,
  scheduled inputs) differing only by one D-down press in the main menu;
  capB − capA isolates the menu-cursor sound (2304 frames). Searching all 195
  decoded samples × ±24 semitones: **sample 260 at native pitch, corr 0.9937**;
  through the RSP resampler's phase-0 4-tap kernel **0.9970** with a constant
  gain 0.657 over the whole note (fixture `emu_blip_diffL.s16`, checked in
  test.sh). The proj/pool chain agrees independently: SFX 43 → macro 206 →
  StartSample 260, key 60 = base key (native pitch).
- **What this does NOT prove (review, doc 051):** the capture ran with
  `RspPlugin = mupen64plus-rsp-hle.dylib` (`/tmp/m64-audio/cfg`, m64ctl.c),
  so the AI output was mixed by the same HLE MusyX code that is the ADPCM
  reference. The CPU side was real game code, so the capture proves *which*
  sample the game plays (SFX 43 → sample 260), not an independent hardware
  or LLE check of the decode. The ADPCM ground truth is community HLE code,
  not the RSP ucode at 0x8002A050, and no RSP disassembly was compared. No
  LLE RSP plugin (cxd4 / parallel-rsp) is installed here; downloading and
  building one was out of scope this session. Status: **decode validated vs
  the HLE reference only; ucode-level decode unvalidated.**

## 5. MusyX group data (proj / pool)

proj (file 6): 16 groups; header `u32 length, u16 id, u16 type`, then offsets
**relative to group+8**: song groups (type 0) 8 offsets (macroIds, samplIds,
tableIds, keymapIds, layerIds, page, drum, midiSetup), SFX groups (type 1) 6
(… sfxTable). Groups 0–11 = songs 0–11 (midiSetup song id = gid); 12–15 =
SFX (74+13+10+22 = 119). Page entry 8 B: `u16 object, u8 priority, u8
max_voices, u8 0xFF, u8 program, u16 0`. SFX entry 12 B: `u16 id, u16
macro, u8 priority, max_voices, velocity, pan, key, u8 0(→0x1F), u16 0`.
Structural checks: SFX tables end exactly at group end; midiSetup is 136 B in
every song group; song n ↔ group n confirmed from RDRAM: voices playing in the
T4 dump (song 2) and car-select dump (song 6) are fully explained by groups
2 and 6 (+ SFX groups).

pool (file 7): header `macros 0x10, tables 0x309C, keymaps 0x30F0, layers
0x30F4`; objects `u32 size, u16 id, u16 0, body`. 201 sound macros, 5 tables
(8-byte bodies, meaning not decoded), 0 keymaps, 0 layers. Commands are 8 B; **opcode = low byte
of the first big-endian word**: every macro ends with opcode 0x00 and contains
exactly one 0x10, whose bits 8..23 name a sample — the 201 macros start
exactly the 195 sdir samples. Opcode histogram: 0x07 ×289, 0x31 ×171, 0x11
×168, 0x0F ×86, 0x38 ×60, 0x30 ×40, 0x14 ×39, 0x1C ×37, 0x19 ×23, 0x18 ×22,
others ≤5. Semantics beyond 0x00/0x10 are **not validated** (stored raw).

## 6. Songs (files 10–21)

Header `u32 trackIdx(0x18), regionIdx, chanMap, tempoTable(0), tempo_raw,
0`; 64 track slots (11–16 used), chanMap track→MIDI channel. Track = 12-B
segments `u32 start_tick, FF FF 00 00, s16 region, s16 loop_to` ended by
region −2. Region = `u32 8, u32 pitchWheelOff, u32 modWheelOff` + event
stream: `u16 delta` (0xFFFF,0x0000 = +65535 continue), command: 0xFFFF end;
both high bits = CC (value=b0&0x7F, ctrl=b1&0x7F); b0 high = program; else
note (key, velocity, u16 length). Validation: all 12 songs parse with every
region's terminator landing exactly on the next data block (wheel stream or
next region); CCs found are standard MIDI (7 volume, 10 pan, 121 reset, RPN
100/101/6/38); C and Python parsers agree on all counts (e.g. song 2: 15
tracks, 39,544 events, 7,372 notes) — a regression lock only (same author,
not ground truth). `current_song` (0x80110240) = n ⇔ file 10+n resident in
RDRAM (checked for 0, 2, 6, 8).

**Ground truth from the running game (added after review, doc 051).** The
MusyX sequencer keeps per-track slots at **0x80044450 + k·0x28** (found by
scanning RDRAM for pointers into the resident song; layout observed, not
decompiled): `+0x00` region-local tick of the last consumed event, `+0x04`
read pointer into the song (sits on the next u16 delta), `+0x08` wheel-stream
pointer, `+0x1C` = chanMap[track]<<24 | … | track index (low byte). Track
segment pointers (start / terminator entry) sit at 0x80043FF0 + 0x10·k.
`tools/audio/make_seq_fixture.py` extracts these slots from every 8 MB dump
in /tmp (word order auto-detected; song must be byte-identical in RDRAM and
named by current_song) → `fixtures/seq_snapshots.bin`, 64 distinct snapshots
covering **songs 0, 2, 6, 8**. test.sh runs the C parser and requires, for
all **909** active slots: the read pointer equals a C event's `next_off` in
one of that track's segment regions (or the region's first delta, with tick
0), the slot tick equals the C `rtick` of that event, and the slot channel
byte equals the C chanMap entry. 701 slots have nonzero ticks; the stream
prefixes before the cursors contain ~39k notes, ~90k CCs and 877 program
changes. Mutation check (each makes test.sh fail): note 4→2 B (106/909),
program 2→4 B (150/909), CC 2→4 B (91/909), no delta accumulation (233/909),
chanMap off by one (0/909).

Validated by this: event byte lengths, delta accumulation and that the
tick unit is the unit the game's sequencer counts in (region-local), chanMap,
and the track → segment-region list (song 6 shows a two-segment track:
intro region 27 at tick 0, then region 26 from tick 12288, looping; the
cursors sit in region 26 as the parse predicts). **Not validated:**
- the long-delta escape (`0xFFFF,0x0000` = +65535): 23 uses in songs 1, 2,
  3, 4, 7, 9, none before any captured cursor (song 2's track 0 cursor sits
  at 0x29B20, the escape is at 0x29B66). Mutating it to +65536 passes the
  test. Needs a dump ≥ ~40 s later in a song-2 race (or songs 1/3/4/7/9).
- the meaning of the fields: cc vs program classification (both 2 B, so a
  swap is invisible to this check), key / velocity / note length;
- tempo and tick → time (raw tempo 32 / 103–154; the slot clock advanced
  ~9,445 then ~9,082 ticks over two 300-frame intervals, so it is not a fixed
  rate per frame here and is left undecoded);
- songs 1, 3, 4, 5, 7, 9, 10, 11 against game state (structural only).

## 7. Assets produced (`tools/audio/extract_audio.py`, ~3 s)

`assets/audio/samples/sNNN.wav` (195, 16-bit mono, loop in `smpl`),
`samples.json` (sdir + ROM codebook offset + PCM sha1), `sfx.json` (119 SFX →
macro → sample), `musyx/{proj,pool,sdir}.bin+json`, `musyx/songNN.bin+json`,
`songs.json`, `files.json`. Only ROM-decoded data; captures stay in /tmp.

## 8. Constraints / gotchas

- RDRAM dumps: `rdram_*_true.bin`, `rdram_menu.bin`, `*_ds.bin` are already
  de-swapped; `rdram_race2.bin`, `fr_*.bin` are raw (word-swapped).
- mupen RDRAM in a plugin is host-endian per word: s16 at `addr ^ 2`.
- The headless emulator is deterministic: identical inputs → identical AI
  output, which makes A/B capture subtraction exact.
- The driver patches proj/sdir in place after load — compare against ROM
  bytes, not RDRAM, for those fields.
- Song `tempo_raw` (32 for song 0, 103–154 others) and tick → time are
  **not verified** (ticks are the sequencer's own region-local unit, §6); do
  not derive playback timing from them until the sequencer is decompiled.

## 9. Open items (where I stopped)

1. **MusyX CPU synth** (func_80013DEC and callees, boot tail): SoundMacro VM
   (opcode semantics), sequencer tick/tempo, voice allocation, envelope →
   SFD fields. This is the next decomp target; the data side is ready.
2. **RSP mixer**: port the MusyX v1 voice stage (resample LUT, envelopes,
   base volumes, cc0/e50 subframes, delay effect, interleave) as a host
   mixer; validate per subframe against AI captures (capture tooling exists).
3. Pitch/mod-wheel streams are stored raw (format not decoded).
4. Map the 37 `func_80092360` call sites (and ovl1/ovl2 wrappers) to SFX ids
   / game events.
5. Song long-delta escape and cc/program/note field meaning are unvalidated
   (§6): capture an RDRAM dump late in a song-2 race (or songs 1/3/4/7/9) and
   rerun `tools/audio/make_seq_fixture.py`; an LLE RSP capture would give an
   independent ADPCM check (§4).
6. GSM 06.10 speech (asm islands 0x800277D0.., doc 034) — speech data not
   located yet.
