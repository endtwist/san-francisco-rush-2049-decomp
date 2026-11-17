# Audio: MusyX engine, data formats and the audio threads

Rush 2049 uses Factor 5's MusyX sound system, the N64 "v1" version. This file covers the data files
MusyX reads (sample directory, ADPCM samples, project groups, macro pool, songs), the CPU-side engine
and its RAM layout, the audio and sound-command threads, the RSP audio task and its voice records, the
game-side sound API, and the two cartridge decompressors (LZ and DEFLATE) plus the DEFLATE compressor
used for saved ghosts.

Code: the MusyX library is in `game/audio/musyx/`, the game-side sound code in `game/audio/`, the
DEFLATE decoder in `game/boot/boot_inflate.c`, the compressor in `game/inflate/`. How resources are
found and loaded is in `rom-and-resources.md`; the thread layout of the whole game is in
`boot-and-threads.md`.

## Signal chain

```
ROM file 9 (samples) --PI DMA--> sample cache lines + codebook cache (RDRAM)
      MusyX CPU engine (audio thread) --> voice records (SFD blocks) --> RSP audio task
      RSP mixer --> AI buffers (8 x 0x300 bytes) --> AI DAC at 22047 Hz
```

| Stage | Where |
|---|---|
| AI DAC | 8 buffers of 0x300 bytes (192 stereo s16 frames) at 0x801A6D20 + n * 0x300. Rate 22047 Hz (dacrate 2207, NTSC clock 48681812 / 2208). |
| RSP task | OSTask type 2 (M_AUDTASK) at 0x80155248 (copy at 0x800382F8; the scheduler task OSScTask is 0x80155238 with the OSTask at +0x10). ucode_boot 0x80027DD0 (0xD0 bytes), ucode 0x8002A050 (0x1000 bytes), ucode_data 0x8002E210 (0x800 bytes), data_ptr 0x801A9260, data_size 2 = number of SFD blocks. |
| Voice blocks (SFD) | 0x10-byte header + 32 voices of 0x50 bytes = 0xA10 bytes each, two per task. The last voice processed carries the output pointer (+0x44), one of the AI buffers. |
| Codebook cache | 0x801AE2A0, 0x6000 bytes: 0x100-byte codebook copies |
| Sample cache | 0x801B42C0, 0x60000 bytes: 0x600-byte cache lines streamed from file 9 |
| ROM | file 9 (`samp`), raw, 0x2D2A30 bytes at ROM 0x39B40 |

When the driver loads the sample directory it writes `0xB0000000 | (0x39B40 + offset)` into each entry,
a cartridge (KSEG1) address. `rom_addr_to_pi` (0x8010FD60) makes such addresses as
`(a & 0x0FFFFFFF) | 0xB0000000`; the PI side uses `devAddr & 0x0FFFFFFF` as the ROM offset. Sample
lines and codebooks are fetched through the DMA-list thread (the request function pointer
`*0x80038010` = `dma_list_start` 0x8010FD1C).

## Audio files in the ROM

The ROM has 183 files (offset table 0x8011B5BC, load method table 0x80123564, decompressed size table
0x8002E580; see `rom-and-resources.md`). Files 0-5 are the six language text tables. The audio files:

| File | Name | Load method | Size in RAM |
|---|---|---|---|
| 6 | proj (project: groups and SFX tables) | LZ | 0x1AC8 |
| 7 | pool (sound macros, tables, keymaps, layers) | LZ | 0x30F8 |
| 8 | sdir (sample directory) | LZ | 0x1558 |
| 9 | samp (ADPCM sample bank) | raw, streamed | 0x2D2A30 |
| 10-21 | songs 0-11 (song n = file 10 + n) | | |

After loading, the driver patches two things in place: byte 9 of each of the 119 SFX entries in proj
goes from 0x00 to 0x1F, and in sdir the refcount (+2..3) and the cartridge address (+8..B) are written.
Compare against ROM bytes, not RAM, for those fields.

## Sample directory (sdir) and the ADPCM format

sdir entry, 0x1C bytes big-endian, list ended by id 0xFFFF:

| Offset | Type | Field |
|---|---|---|
| +0x00 | u16 | sample id |
| +0x02 | u16 | 0 (refcount after load) |
| +0x04 | u32 | offset into samp |
| +0x08 | u32 | 0 (cartridge address after load) |
| +0x0C | u8 | base key (60: the MIDI key at which it plays at native pitch) |
| +0x0D | u8 | 0 |
| +0x0E | u16 | sample rate in Hz |
| +0x10 | u32 | format << 24 \| number of samples (format 3 = MusyX ADPCM, the only one used) |
| +0x14 | u32 | loop start |
| +0x18 | u32 | loop length (0 = one-shot) |

The game has 195 samples (ids 1 to 298, 350.9 s of sound in all), rates 4181 to 39069 Hz, 48 of them
looped.

A sample body in samp starts with a 0x100-byte codebook: 8 predictors, each {book1[8], book2[8]} as
s16. Then come 40-byte blocks of 64 samples:

```
[hdrA 4][hdrB 4][nibA 16][nibB 16]
```

Each block holds two 32-sample frames (A and B). A frame's header is two literal s16 samples, so each
frame restarts and can be decoded on its own (random access per frame). nib[0] is
`predictor << 4 | right shift`; the other 30 nibbles are residuals placed in the top 4 bits of an s16
and shifted right by the shift. Prediction:

```
s[i] = clamp(( (r[i] << 11) + book1[i] * s[-2] + book2[i] * s[-1] + sum_k book2[k] * r[i-1-k] ) >> 11)
```

Bytes after the last block are padding (0 to 0x50 bytes). The decoder in `game/audio/musyx_adpcm.c`
reads this format.

## Project file (proj, file 6)

16 groups. Each group: `u32 length, u16 id, u16 type`, then offsets relative to group + 8.

| Group type | Offsets |
|---|---|
| 0 song | macroIds, samplIds, tableIds, keymapIds, layerIds, page, drum, midiSetup (8) |
| 1 SFX | macroIds, samplIds, tableIds, keymapIds, layerIds, sfxTable (6) |

Groups 0-11 are the song groups of songs 0-11 (the midiSetup song id equals the group id; midiSetup is
136 bytes in every song group). Groups 12-15 are SFX groups with 74, 13, 10 and 22 entries (119 SFX).

Page entry, 8 bytes: `u16 object, u8 priority, u8 max_voices, u8 0xFF, u8 program, u16 0`.

SFX entry, 12 bytes: `u16 id, u16 macro, u8 priority, u8 max_voices, u8 velocity, u8 pan, u8 key,
u8 0 (0x1F after load), u16 0`.

## Macro pool (pool, file 7)

Header: offsets of the macros (0x10), tables (0x309C), keymaps (0x30F0) and layers (0x30F4). Each
object is `u32 size, u16 id, u16 0, body`. The game has 201 sound macros, 5 tables (8-byte bodies),
no keymaps and no layers.

Macro commands are 8 bytes; the opcode is the low 7 bits of the first big-endian word. Every macro ends
with opcode 0x00 and contains exactly one 0x10 (start sample), whose bits 8..23 name a sample; the 201
macros start exactly the 195 samples. Opcode use across all macros: 0x07 x289, 0x31 x171, 0x11 x168,
0x0F x86, 0x38 x60, 0x30 x40, 0x14 x39, 0x1C x37, 0x19 x23, 0x18 x22, the rest 5 times or fewer (about
15 opcodes are used in all).

The SoundMacro interpreter is `macHandle` (0x80023E9C). It runs once per voice per tick on the 416-byte
voice state: pending start or stop requests first (flag bits 1 and 2 of +0x24), then a pending trap
jump (+0x20) if the voice was keyed off, then up to 32 commands per call dispatched to the
`synth_mcmd_*` handlers, stopping early when a handler returns non-zero. A waiting voice only advances
its clock (+0xA4, by the ticks per frame at 0x8004BE90) until its deadline (+0x9C) passes, on key-off,
or when the hardware voice ends; a deadline of 0xFFFFFFFF waits forever.

Example chain: SFX 43 (the menu cursor blip) uses macro 206, which starts sample 260 at key 60, its
native pitch.

## Songs (files 10-21)

Header: `u32 trackIdx (0x18), u32 regionIdx, u32 chanMap, u32 tempoTable (0), u32 tempo_raw, u32 0`.
There are 64 track slots (11 to 16 used per song); chanMap maps a track to a MIDI channel.

A track is a list of 12-byte segments `u32 start_tick, FF FF 00 00, s16 region, s16 loop_to`, ended by
region -2. Example: song 6 has a track with an intro region 27 at tick 0, then region 26 from tick
12288, looping.

A region is `u32 8, u32 pitchWheelOffset, u32 modWheelOffset`, then an event stream:

- `u16 delta` before each command. `0xFFFF, 0x0000` adds 65535 and continues.
- Command `0xFFFF`: end of region.
- Both high bits of b0 and b1 set: controller change, value = b0 & 0x7F, controller = b1 & 0x7F.
- High bit of b0 only: program change.
- Otherwise a note: key, velocity, u16 length.

Ticks are region-local. The controllers that occur are standard MIDI: 7 volume, 10 pan, 121 reset,
RPN 100 / 101 / 6 / 38. Song 2, for example, has 15 tracks, 39,544 events and 7,372 notes.
`tempo_raw` is 32 for song 0 and 103 to 154 for the others.

The sequencer keeps per-track slots at 0x80044450 + k * 0x28:

| Offset | Meaning |
|---|---|
| +0x00 | region-local tick of the last consumed event |
| +0x04 | read pointer into the song (on the next u16 delta) |
| +0x08 | wheel-stream pointer |
| +0x1C | chanMap[track] << 24 \| ... \| track index (low byte) |

Track segment pointers (start and terminator entry) are at 0x80043FF0 + 0x10 * k.

### Which song plays where

`current_song` is the s32 at 0x80110240; song n is resident exactly when file 10 + n is loaded.

| Song | Where |
|---|---|
| 0 | TRACK 1; battle arenas |
| 1 | TRACK 2 |
| 2 | TRACK 4 |
| 4 | TRACK 3 |
| 5 | results after a stunt round (game state 0x02000000) |
| 6 | title, attract and menus |
| 8 | stunt arena |
| 3, 7, 9, 10, 11 | not tied to a screen yet; all twelve play in the AUDIO menu |

The AUDIO menu works as a jukebox: each D-right on its music row starts the next song id, so it plays
all of 0..11. The song for the credits screen is not known.

## The CPU-side engine

The MusyX library occupies the tail of the boot segment, about 0x8000F680 to 0x800277D0 (the libultra
Controller Pak routines sit at its start). Its parts, by file name prefix in `game/audio/musyx/`:

| Prefix | Part |
|---|---|
| `snd*` | public API: `sndInit` 0x80010840, `sndPushGroup` 0x8001536C, `sndPopGroup` 0x800154A4, `sndSeqPlayEx`, `sndFXStartEx`, `sndMasterVolume`, `sndSilence`, `sndIsIdle` 0x800202C4, `sndQuit` |
| `seq*` | sequencer: `seqStartPlay` 0x800178B0 (song start), `seq_program_map_build` 0x8001785C, tempo and track event handling |
| `synth*`, `synth_mcmd_*` | synth: voice update, macro command handlers |
| `mac*` | SoundMacro interpreter `macHandle` 0x80023E9C |
| `voice*`, `vid*` | voice allocation (`voiceAllocate` 0x8001F13C) and voice ids |
| `inp*` | MIDI controller inputs |
| `s3d*` | 3D emitters (`s3d_emitter_calc` 0x8001C860) |
| `data*` | resource tables of curves, FX, keymaps, layers, macros, sample directories |
| `hw*` | hardware layer: AI thread, DMA, codebook and sample caches, SFD build (`hw_voice_build_sfd` 0x80012D18), task submit |
| `stream*` | streamed samples |

`snd_audio_frame` (0x80013DEC) is the frame callback the audio thread calls through `*0x8011EAA8`. It
runs the hook at 0x80038024, reads how far the AI has played, updates the 3D emitters, waits for and
resets the previous DMA list, ages the codebook cache, latches voice positions, builds 192-frame
subframes (`hw_subframe_process`) from the last built buffer up to the play position (wrapping round
the ring), starts the DMA list, flushes stream buffers, switches to the other command buffer, waits for
the previous audio task and submits the new one (`hw_task_submit_frame`), then runs `streamHandle`.

`voiceAllocate` limits two classes separately: sequenced voices (in use 0x800504C3, limit 0x8004FA19)
and external / SFX voices (in use 0x800504C2, limit 0x8004FA1A). It returns -1 while allocation is
locked (0x8004BE94). When the class is full or no voice is free it steals the oldest unprotected voice
of equal or lower priority; a voice with a higher priority than the new sound is never taken.

`sndConvertTicks` (0x8001E940) converts ticks to a 24.8 time using the tick rate
`tempo * 24 * 512 / 240`.

### Engine RAM layout

| What | Address |
|---|---|
| Voice records | 0x8004BEB8 + 416 * i: +16 child, +20 parent, +24 node, +36 flags, +74 channel, +75 set, +96 id, +196 + 18 * k control input k, +368 / +380 LFO outputs |
| MIDI controller blocks | 0x80050D00 + set * 2144 + channel * 134; set 255 at 0x80055000 + channel * 134 |
| Channel map | 0x80056160 + set * 16 + channel; set 255 at 0x800561E0 + id |
| Handle list | 0x80050C50 (sorted, key +8, value +12); free nodes 0x80050C54 |
| Resource ranges | 0x8003DA28: 512 x {count, first}; entries 0x8003E228 (8 bytes each) |
| Engine lock | depth 0x8002C5DC, lock queue 0x80038368 |
| AI ring | 16 buffers of 768 bytes (24 when 0x80038290 is set, halved at 22050 Hz or lower); playing index u8 0x80038288; pause flag 0x80038291 |

A keymap id is `program >> 16`, including the 0x4000 type bits. The game never creates a 3D emitter,
and it has no keymaps or layers.

## Audio start-up (audio_init, 0x800A5D34)

On the first call (s8 0x8011EAA4 == 0):

1. creates the message queue 0x80152750, the DMA-list thread (id 3, priority 10) and the audio thread
   (id 9, priority 9);
2. requests, activates and hooks resources 6, 7 and 8 (data pointers to 0x80152464, 0x801526D8,
   0x80152690) and sets 0x801525FC to 0x39B40, the ROM offset of the sample bank;
3. calls `snd_set_hooks` and `sndInit` with the rate 0x5622 (22050). The flags word is 0x80000 when the
   third argument is below 1 (also setting u8 0x80151960), else 0x10000.

A later call re-initialises: `sndSilence`, wait until `sndIsIdle`, pop four groups, `sndQuit`,
`snd_reinit`. Either way it then pushes the sample groups for the four u16 ids at 0x8011F0A2 + 4 * k,
sets `sndVolume(0x7F, 0, 0xFF)` and `sndMasterVolume(0x7F, 0, 1, 1)`, calls `voices_init` and sets the
song handle 0x8011EAA0 to -1.

## Audio threads

| Thread | Entry | Priority | What it does |
|---|---|---|---|
| audio (id 9) | `audio_thread_main` 0x8008AA40 | 9 | Queue 0x80152788 (8 slots), scheduler client of 0x8002E8E8. On a retrace message (type 1) it waits until the scheduler's current task is no longer the retrace task, calls the frame callback `*0x8011EAA8` (`snd_audio_frame`), then adds 1/60 (f32 0x8002AFB8) to the clock 0x80152748, wrapping at 14400.0. A pre-NMI message (type 4) runs `snd_pre_nmi` 0x800205E4. |
| AI | `hw_ai_thread` 0x80010A40 | 122 | Queue 0x800381F8 (OS_EVENT_AI). Each "buffer done" advances the playing index and queues the next buffer with `osAiSetNextBuffer(buf, 768)`. Event 255 ends the thread. |
| DMA list (id 3) | `dma_thread_main` 0x8008AC74 | 10 | Queue 0x80153E68. Each PI completion starts the next request of the list the engine queued (`dma_list_next` 0x8008ABE4). When the list is done it goes idle and jams its completion message. |
| sound commands (id 10) | `sound_cmd_thread` 0x800992AC | 10 | Runs the game-side sound commands (below). |
| scheduler | | 12 | Sends the audio task to the RSP and `task->msg` to `task->msgQ` (0x80152750) when done. |

For comparison, the game thread runs at priority 5, the graphics list thread at 6 and the sim thread
at 7, so the sound-command thread outranks every thread that sends it commands.

About 1.914 subframe blocks are built per 60 Hz retrace (22047 / 192 / 60).

## The sound-command thread and the game-side API

Game code never calls MusyX directly for most sounds. It allocates a command block, fills it and posts
it to the sound-command thread.

| What | Address |
|---|---|
| Command pool | 128 blocks of 24 bytes at 0x80142DD8; byte +3 busy, byte +2 opcode, operands from +4; s16 +0 = -1 marks a command (not a scheduler tick) |
| Command queue | 0x801427A8 (128 slots, storage 0x80142B70) |
| Command lock | message queue 0x80142728 |
| Playing list | 0x80144020; waiting list 0x80144C50 |
| Priority tree | 0x80143F58 |

`snd_cmd_alloc` (0x80091B00) returns the first free block or 0 when all 128 are busy. The thread clears
the busy byte after running the command. Because of its priority, the thread runs as soon as a sender
releases the lock, so on the console the pool never fills.

Opcodes (dispatch table 0x80123A8C):

| Op | Action |
|---|---|
| 0 | start song +4 if none is playing and it differs (`music_start(song, s8 +8)`) |
| 1 | stop the current song (`music_stop` 0x80096238 when the song is >= 0, then the song becomes -1) |
| 2 | start sound +0x14 (duplicate handling in +4, see `snd_play`) |
| 3 | start the voice of sound +4 and move it to the playing list |
| 4 | update the parameters of sound +0x14 (values at +4..+0x10; -2.0 means keep) |
| 5 | stop sound +4 |
| 6 | free sound +4 |
| 7 | stop everything and free both sound lists |
| 8 | pause all sounds |
| 9 | resume all sounds |
| 10 | `snd_master_volume_set(+4, +8 * 1000.0, s8 +0xC, s8 +0xD)` |
| 11 | call 0x800954A8 with s8 +4 |
| 12+ | nothing |

Sound nodes: +0 next, +0x10 state, +0x18 paused, +0x1A pending-command count, +0x24..+0x30 parameters,
+0x3C voice handle.

On every retrace the thread runs `sound_frame_update` (0x80098FB8): when s8 0x8011023C is set it calls
`sound_emitters_spatialize` and `sound_emitter_schedule`, rebuilds the priority tree from the playing and
waiting lists (waiting sounds whose +25 byte is clear lose 1.0 from their start time each frame and
are dropped below -10.0), walks the tree with `snd_voice_rank_apply`, and sends the queued stop and
start commands.

Game-side functions:

| Function | ROM | What it does |
|---|---|---|
| `snd_play` | 0x80092360 | Starts a sound effect, returns its handle. Arguments (sfx index, other key, duplicate mode, ...). Mode 0 starts regardless, 1 stops an old one with the same keys first, 2 drops the new request. Volume 1.0. Called from 37 places in the main code. |
| `music_start` | 0x800979A0 | Starts song n: requests resource n + 10, pushes its group, `sndSeqPlayEx`. Does nothing while 0x80151960 is set or when the same song plays. Song handle 0x8011EAA0, song number 0x80151A6C. |
| `music_stop` | 0x80096238 | `sndSeqStop`, `sndPopGroup`, releases the song's resource slot, handle -1. |
| `snd_master_volume_set` | 0x80095528 | Sets the music master volume (`value * 127 * f32 0x80123A6C`) and / or the effects master volume (`value * 127`). |
| `sound_emitters_spatialize` | 0x80098AE4 | For each positioned emitter and each listener, gain falls linearly from near to far gain over the emitter's range; the summed gain is clamped to 0..1 and two pans to -1..1, then sent with `snd_params_set`. |
| `car_engine_sound_update` | 0x800E0050 | Engine sound layers of a car from its engine speed and load: rpm floored at 890 outside the race (state bit 0x400000 clear), two layers per car (sound sets at 0x80140420 + slot * 84), volume from an rpm ratio clamped to 0..2, pitch interpolated over three rpm breakpoints and scaled by load. Pitch follows the engine speed during a race. |

Some sound effect numbers seen in the code: 0x27 and 0x28 for the menu cursor, 0x2D / 0x45 / 0x2F for
effect impacts by strength (1.0 or more, 0.5 or more, less), 98 to 100 random extra engine voices.
Engine idle uses samples 213 and 239.

Before a game state change the menus usually send opcode 10 (volume) followed by a song start; for
example the main menu starts song 6 with `snd_master_volume_set(1.0, 100 ms, 0, 1)`,
`(1.0, 50, 1, 0)` and `music_start(6, 1)`.

## The voice records the RSP mixes

The RSP mixer reads the SFD blocks. The fields below were matched against the mixer's output; the
field names follow the community HLE description of MusyX.

| Voice offset | Meaning |
|---|---|
| +0x00 u32 env[4] | Q16.16 gains {left, right, send cc0, send e50}; gain = (env >> 16) / 32768 |
| +0x10 s32 step[4] | per-DAC-frame ramp of each gain |
| +0x20 u16 | start phase, Q0.16 |
| +0x22 u16 | pitch step, Q4.12 source samples per DAC frame |
| +0x24 catsrc[2] | ADPCM block bytes as two cache-line pieces p1[n1] ++ p2[n2]; [1] = the loop-start blocks |
| +0x3C frames[2], +0x3E skip[2] | frames to decode; skip >= 32 starts at the block's B frame, skip & 31 is the offset in the first frame |
| +0x40 | codebook pointer |
| +0x44 | output pointer (last voice only) |
| +0x48 end, +0x4A restart | crossing `end` jumps to `restart` (bit 15 set: catsrc[1] frames, else catsrc[0]); can wrap several times in one subframe |
| +0x4E bias | added to the start offset (short loops resident in one cache window) |

SFD header: +0x04 is the mask of voices released this subframe; +0x0C is the delay-effect pointer
(always 0 in this game).

Mixer behaviour:

- Source position for output frame i is `offset + bias + 1 + phase + i * step` (the centre of the 4-tap
  resampling window).
- A released voice's last value is added to a DC offset that decays by `0xF850 / 0x10000` per subframe
  and is output on both channels (it avoids a click).
- The cc0 send of the previous subframe is fed back into left and minus right (a surround effect).
- The e50 send (env[3]) is zero in all game audio, and no voice uses 16-bit PCM.
- The finished mix saturates to s16; voices are not clamped one by one.

`game/audio/mixer.c` synthesises these blocks on the host with a 16-tap windowed sinc instead of the
RSP's 4-tap kernel; the RSP microcode itself is not decompiled.

## Speech decoder

A GSM 06.10 speech decoder (0x800268D0, calling 0x80026640 / 0x80026558, then 0x80026360; more
routines at 0x800277D0 to 0x80027B44) sits after MusyX in the boot segment. No game code calls it, and
no speech data has been found.

## LZ decompressor (load method 1)

`lzss_decode` (0x80004AFC, 596 bytes; called by `lzss_decompress` 0x80002660). 48 ROM files use it,
including the three MusyX files.

- A flag byte is read, then up to eight items, least significant flag bit first.
- Flag bit 1: copy one literal byte.
- Flag bit 0: read b0, b1. `distance = (((b0 & 0xF0) << 4) | b1) & 0xFFF`, `count = (b0 & 0x0F) + 2`.
  Copy count bytes from `dst - distance` one byte at a time, so overlapping copies repeat.
- distance 0 with count nibble 0 ends the stream. The return value is the number of bytes written.

The ROM streams its input through a 0x1000-byte PI DMA double buffer (0x80084A50 / 0x80085A50).
`inflate_io_wait` (0x80004A10) waits for the transfer in flight on queue 0x80035428, starts the next
4096-byte read from the source pointer 0x800354A0 (toggle 0x80035480) and returns the buffer that is
ready. It returns that buffer in register t1, which `lzss_decode` reads. A host version in
`game/audio/rush_lz.c` reads from memory instead. Decompression is serialised by a lock (queue
0x8002F190).

## DEFLATE decoder (load method 2)

The decoder is gzip 1.2.4's `inflate.c` (Mark Adler) compiled with IDO, with three N64 changes:

1. the bit buffer is filled 16 bits at a time (two input bytes, low byte first);
2. Huffman tables come from a bump allocator over one block supplied by the caller (no free; the pool
   is reset);
3. output goes straight to memory with no sliding window: back references read the output itself.

| Function | ROM | Role |
|---|---|---|
| `huft_pool_init` | 0x80004D50 | set the table pool (base, size) |
| `huft_alloc` | 0x80004D6C | bump allocator |
| `huft_build` | 0x80004D98 | build a Huffman table (codes up to 16 bits, up to three table levels) |
| `inflate_codes` | 0x80005464 | decode literals and length / distance pairs; returns 0 or 1 |
| `inflate_stored` | 0x8000595C | stored block |
| `inflate_fixed` | 0x80005B7C | fixed-Huffman block |
| `inflate_dynamic` | 0x80005D44 | dynamic-Huffman block |
| `inflate_block` | 0x800064D4 | block header dispatch |
| `inflate_loop` | 0x80006678 | blocks until the last; returns 1 on a bad block |
| `inflate_refill` | 0x800066D4 | input exhausted: wait for the cartridge DMA, swap the two 4 KB buffers, start the next read, return the first 16-bit word |
| `inflate_ram` | 0x8000697C | entry for a source already in RAM (`ghost_load_inflate` 0x800CBE08 uses it for saved ghosts) |
| `inflate_rom` | 0x80006814 | entry for a cartridge source (through `inflate_decompress` 0x800026C0) |

Globals: input pointer / end 0x800354B0 / 0x800354B4, output pointer 0x800354B8, bit buffer
0x800354BC, bit count 0x800354C0, pool base / used / size 0x800354C4 / C8 / CC, cartridge address
0x800354D0, buffer toggle 0x800354D4, PI message block 0x800354D8, DMA queue 0x80035428, input buffers
0x80084A50 / 0x80085A50. The DEFLATE tables are game data: border 0x8002B040, cplens / cplext / cpdist
/ cpdext 0x8002B08C..0x8002B148, mask_bits 0x8002B184, lbits / dbits 0x8002B1A8 / 0x8002B1AC.

`huft_build` copies its stack temporary `struct huft r` whole into the tables, so two padding bytes and
the unused half of `r.v` carry whatever that stack slot held. Nothing reads them.

134 of the ROM's resources are DEFLATE streams; the main code segment is one too (ROM 0xB0CB10,
inflated to 0x80086A50).

## DEFLATE compressor (saved ghosts)

When the game saves a ghost to the Controller Pak it compresses it with zlib 1.0.x deflate:
`pak_ghost_compress` (0x800CC50C) calls `deflate_mem` (0x800AAE68) with level 9, windowBits 10 and
memLevel 4. `deflate_mem` is a one-shot compress: state, window and symbol buffers from the heap, match
parameters from the config table 0x8011E838, `_tr_init`, one `deflate_slow` pass, then free. The ROM's
`deflate_slow` has no flush argument and always acts as Z_FINISH. `_tr_tally` (0x800AA028) and
`longest_match` (0x800AA224) are the usual zlib routines; a length-3 match more than 4096 bytes back is
dropped. The ghost format itself is in `stunt-mode-and-ghosts.md` and `controller-pak-and-saves.md`.

## Not known

- Tempo: how `tempo_raw` and ticks map to seconds was not decoded from the data alone.
- The meaning of pitch-wheel and mod-wheel streams (stored but not decoded), the 5 pool tables, and
  most macro opcodes beyond 0x00 (end) and 0x10 (start sample).
- Which SFX number belongs to which game event, beyond the few listed above.
- The song used by the credits screen.
