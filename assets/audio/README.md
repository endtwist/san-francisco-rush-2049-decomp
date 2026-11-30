# assets/audio — decoded from the ROM by tools/audio/extract_audio.py

Source: San Francisco Rush 2049 (USA) ROM only (files 6–21 of the ROM file
table; see references/audio-musyx.md). `./extract.sh` writes this folder from your ROM; the
repository holds only this README.

- `samples/sNNN.wav` — 195 MusyX samples, 16-bit mono PCM at the sdir rate;
  loop points (if any) in the RIFF `smpl` chunk. Bit-exact decode.
- `samples.json` — sdir fields, ROM offset of each codebook, PCM sha1.
- `sfx.json` — 119 SFX: group, SFX id, sound macro, key/vel/pan, samples.
- `musyx/proj|pool|sdir.bin` — decompressed MusyX group files (+ `.json`).
- `musyx/songNN.bin|json` — the 12 songs (song n = ROM file 10+n),
  decompressed + parsed events. Tempo/tick units unverified.
- `files.json`, `songs.json` — provenance / parse summary.
