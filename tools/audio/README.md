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
