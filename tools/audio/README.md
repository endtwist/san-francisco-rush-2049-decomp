# tools/audio — ROM → audio assets (docs/046-audio.md)

| script | what |
|---|---|
| `rush_rom.py` | ROM file system: main-segment inflate, file table 0x8011B5BC, type table 0x80123564, size table 0x8002E580, rush LZ (func_80004AFC port) |
| `musyx.py` | sdir parser, MusyX ADPCM decoder, WAV writer |
| `musyx_proj.py` | proj (groups, pages, SFX tables) and pool (macros/tables) parsers |
| `musyx_song.py` | MusyX song parser (tracks, regions, events) |
| `extract_audio.py` | writes `assets/audio/` (195 WAVs, songs, SFX map, JSON) — ROM only |
| `trace_rsp_task.py` | RDRAM dumps: RSP voices → codebooks/sample bytes → ROM samples |
| `make_seq_fixture.py` | RDRAM dumps → `fixtures/seq_snapshots.bin` (game sequencer per-track slots @0x80044450, ground truth for the song parser) |
| `make_fixtures.py` | regenerates `gamecore/audio/fixtures/` (needs /tmp dumps, oracle, captures) |
| `emu/` | headless mupen64plus AI-DAC capture harness (reference only) |

`python3 -I tools/audio/extract_audio.py [--rom ROM] [--out DIR]` (~3 s).

## rec/ — mixer validation recordings (docs/063)

`rec/build.sh` builds a headless recorder in /tmp/m64-audio2 (RSP wrapper that records every
MusyX audio task and the reference block the forwarded HLE plugin writes; comparison only).
`rec/run.sh SESSION FRAMES` records `rec/sched/SESSION.sched`; `rec/validate.sh` checks
`gamecore/audio/mixer.c` against the recordings (N64-rate per-subframe + 48 kHz metrics).

## native/ — the decompiled engine, headless (docs/063 sec. 8)

- `native/build.sh`: production library (`gamecore/ported make lib`) + any musyx batch port
  production lacks (`gen_table.py`, every musyx call counted) + `gamecore/audio`.
- `native/native DUMP FRAMES OUTDIR [ROM]`: runs `gc_audio_vi_tick` per VI frame from a real
  RDRAM dump; writes `native48.wav` (48 kHz, the app path), `native22.wav` (N64 rate), `sfd.bin`
  (every SFD + referenced sample bytes), `calls.tsv`; lists loud stubs hit.
- `native/compare_sfd.py`, `native/snr.py`, `native/prove.sh` (the gate: SFDs identical to the
  emulator's, audio within the sec. 4 tolerances).

## rec/ additions

- `M64STATE=path`: load an archived savestate at frame 0 (other lanes' `dumps/*/states`).
- `M64POKE="frame:addr:hexbytes;..."`: designed RDRAM writes.
- `run.sh` wall-clock cap `M64REC_TIMEOUT` (default 60 s).
- Song routes and captures: docs/063 sec. 9, `dumps/musyx/songs/`.
