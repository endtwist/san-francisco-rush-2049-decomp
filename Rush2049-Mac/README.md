# San Francisco Rush 2049 — Mac app (gamecore)

The app runs **gamecore**: the decompiled ROM code (hand ports + wave-1/wave-2
ports) on an 8 MB RDRAM mirror, linked as `.gamecore/libgamecore_app.a`, which
`scripts/build_gamecore.sh` builds in place from `../gamecore`. Swift feeds pad
bytes, reads state and draws. What is ROM logic and what is a stand-in is listed
in `docs/061-app-integration.md` sec. P3 (current) and sec. 0 (pass 2).

- Per tick: ROM sim step `race_sim_step` 0x800E6AF8; every 2nd tick the ROM race
  frame update 0x800FA9B4 (checkpoints, laps, places). GO flip = bridge rule.
- Audio: gamecore mixer + CoreAudio output linked; **silent until the MusyX
  engine port runs** (music/sfx are only as complete as that port).
- Rendering: default = stand-in scene (extracted meshes, host chase camera);
  **G** / `RUSH_RENDER=hle` = the game's own captured frame DL through
  gamecore/render + `Sources/RenderHLE`.
- One resources folder: `Resources/` (README there). No ROM step.
- Start states: in-race RDRAM images captured from the ROM (`Resources/start`).

```
./build.sh                           # gamecore lib (GC_BUILD_DIR, default /tmp/app-build) + swift build
swift run                            # menus
RUSH_VENUE=track2 swift run          # straight into a venue (mesh name or index 0..18)
RUSH_VENUE=track1 RUSH_CAR=5 RUSH_AUTOPILOT=1 swift run   # test driver
swift test                           # 10 XCTests
RUSH_SELFTEST=physics .build/debug/Rush2049               # numeric check, exit 0 = pass
```

Controls, switches and the full history: docs/061. The pre-gamecore Swift
approximation (physics, generated tracks, made-up car data) is in `Legacy/` and
is not compiled.

San Francisco Rush 2049 and all related assets are trademarks of their owners.
