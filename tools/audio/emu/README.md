# Emulator audio capture (reference only — never shipped)

Headless mupen64plus harness used to compare ROM-decoded audio with the
emulator's AI output. **The RSP plugin is mupen64plus-rsp-hle** (m64ctl.c),
i.e. the audio is mixed by community HLE MusyX code, the same code whose
ADPCM decoder is our reference. A capture therefore proves which sample the
real game CPU code triggers (sample identity), not that our ADPCM decode
matches the RSP ucode at 0x8002A050; that would need an LLE RSP plugin
(e.g. cxd4/parallel-rsp, not installed) or hardware. Copied from /tmp/m64ctl (project harness) and retargeted to
`/tmp/m64-audio/emu` so it never touches the shared /tmp/m64ctl state.

- `m64audiocap.c` — audio plugin: writes every buffer handed to the AI DAC
  (AI_DRAM_ADDR/AI_LEN; RDRAM halfword at addr^2) to `$M64AUDIOCAP` as raw
  s16le stereo; logs the DAC rate and the first 64 AI buffer addresses.
- `m64fakeinput.c` — project input plugin + `$M64SCHED` deterministic button
  schedule ("first_poll last_poll port hexvalue", poll = GetKeys call).
- `m64ctl.c` — project driver + the capture plugin attached as AUDIO.
- `run_cap.sh NAME FRAMES` — boot the ROM headless, capture, dump RDRAM.
- `schedA.txt` / `schedB.txt` — identical except B taps D-down in the main
  menu. The emulator is deterministic, so capB − capA isolates the menu-cursor
  SFX (2304 frames at AI frame 1211136).
- `find_sfx_in_capture.py` — brute-force search of that difference over all
  195 decoded samples × ±24 semitones (result: sample 260, 0 semitones,
  corr 0.9937 raw / 0.9970 through the RSP phase-0 resample kernel; HLE RSP,
  see the caveat above).

Build (macOS, Homebrew mupen64plus 2.6.0):
```
I=/opt/homebrew/include
cc -O2 -dynamiclib -I$I/mupen64plus -I$I -o m64audiocap.dylib m64audiocap.c
cc -O2 -dynamiclib -I$I/mupen64plus -I$I -o m64fakeinput.dylib m64fakeinput.c
cc -O2 -dynamiclib -I$I/mupen64plus -I$I -o m64nullvideo.dylib m64nullvideo.c
cc -O2 -I$I/mupen64plus -I$I -o m64ctl m64ctl.c
mkdir -p /tmp/m64-audio && cp -r /tmp/m64cfg2 /tmp/m64-audio/cfg
M64SCHED=$PWD/schedA.txt ./run_cap.sh capA 2400
M64SCHED=$PWD/schedB.txt ./run_cap.sh capB 2400
```
(the scripts expect the binaries in /tmp/m64-audio/emu).
