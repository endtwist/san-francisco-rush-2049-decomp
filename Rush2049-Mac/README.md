# San Francisco Rush 2049 — Mac app (gamecore)

The app runs **gamecore**: the decompiled ROM code (hand ports + wave-1/wave-2
ports) on an 8 MB RDRAM mirror, linked as `.gamecore/libgamecore_app.a`, which
`scripts/build_gamecore.sh` builds in place from `../gamecore`. Swift feeds pad
bytes, reads state and draws. What is ROM logic and what is a stand-in is listed
in `docs/061-app-integration.md` sec. P5 (current), P4, P3 and sec. 0.

- Per tick: ROM sim step `race_sim_step` 0x800E6AF8; every 2nd tick the ROM race
  frame update 0x800FA9B4 (checkpoints, laps, places). GO flip = bridge rule.
- Audio: the decompiled MusyX engine is driven once per tick (gc_audio_vi_tick
  sequence in gcb) and synthesised by the high-level mixer -> CoreAudio. Menus
  play the menu song from the main-menu image; races play from their start image.
  Engine-sound / voice calls are still STUBs (their handles fault, docs/061 P5).
- `RUSH_BOOT=1`: the game boots from its **own decompiled spine** (gamecore/boot
  `boot_run` on a host thread: title, controller-pak screen, menus), shown
  through the HLE renderer; keyboard = pad 1 (Enter = START).
- Rendering: default = stand-in scene (extracted meshes, host chase camera);
  **G** / `RUSH_RENDER=hle` = the game's own captured frame DL through
  gamecore/render + `Sources/RenderHLE`.
- One resources folder: `Resources/` (README there). No ROM step at run time;
  `Resources/data` (cartridge data + code images, never committed) is written
  once by `tools/playable/make_resources.py Rush2049-Mac/Resources`.
- Start states: in-race RDRAM images captured from the ROM (`Resources/start`).

```
./build.sh                           # gamecore lib (GC_BUILD_DIR, default /tmp/app-build) + swift build
swift run                            # menus
RUSH_VENUE=track2 swift run          # straight into a venue (mesh name or index 0..18)
RUSH_VENUE=track1 RUSH_CAR=5 RUSH_AUTOPILOT=1 swift run   # test driver
RUSH_BOOT=1 swift run                # boot through the game's own main loop
swift test                           # 12 XCTests
RUSH_SELFTEST=physics|interp|audio|walls|framesync|hleinterp .build/debug/Rush2049   # numeric checks, exit 0 = pass
RUSH_VENUE=track2 RUSH_RENDER=hle RUSH_HLE_TRACE=interp swift run   # HLE view, draw-time interpolation log (I toggles, RUSH_HLE_INTERP=0 off)
scripts/check_audio.sh               # menu music: app == native proof, live app vs emulator
```

Controls, switches and the full history: docs/061. The pre-gamecore Swift
approximation (physics, generated tracks, made-up car data) is in `Legacy/` and
is not compiled.

San Francisco Rush 2049 and all related assets are trademarks of their owners.
