# San Francisco Rush 2049 — Mac app (gamecore)

The app runs **gamecore**: the decompiled ROM code (hand ports + wave-1/wave-2
ports) on an 8 MB RDRAM mirror, linked as `.gamecore/libgamecore_app.a`, which
`scripts/build_gamecore.sh` builds in place from `../gamecore`. Swift feeds pad
bytes, reads state and draws. What is ROM logic and what is a stand-in is listed
in `docs/061-app-integration.md` sec. P5 (current), P4, P3 and sec. 0.

- Per tick: ROM sim step `race_sim_step` 0x800E6AF8; every 2nd tick the ROM race
  frame update 0x800FA9B4 (checkpoints, laps, places). GO flip = bridge rule.
- Audio: the decompiled MusyX engine is driven once per tick (gc_audio_vi_tick
  sequence in gcb) and synthesised by the high-level mixer -> CoreAudio. The
  booted game posts its own audio tasks; quick-start races play from their start.
- **Default (batch 12): the game boots from its own decompiled spine** (gamecore/boot
  `boot_run` on a host thread: power-on, start-up screens, controller-pak notice,
  title, the game's own menus, SELECT TRACK / car select, race load), shown through
  the live renderer. There is no host-drawn front end any more (the old Swift title /
  MAIN MENU / START GAME / debug selector was removed, docs/056 sec. 9).
  The app sets `RUSH_BOOT=1` itself for this run (before `gcb_init`: the validated boot
  configuration, no snapshot-path hooks; an explicit `RUSH_BOOT` is left alone).
- Developer quick start: `RUSH_VENUE=<key|index> [RUSH_CAR=n]` goes straight into a
  race started by the game's own code (docs/075). Host keys there: **R** restart,
  **H** AI on/off, **P** pause, **F5** live / captured frame, **F6** draw-time
  interpolation.
- Rendering: one view, the game's own display lists (live frame build) through
  gamecore/render + `Sources/RenderHLE`, with per-object model / texture
  replacement and draw-time interpolation (`RUSH_HLE_INTERP=0` off; F6 toggles in a
  quick-start race; F5 live / captured frame). The extracted-mesh stand-in view was
  removed (owner decision, docs/056 sec. 9; docs/084).
- Debug labels (renderer stats, audio path, boot debug line at the bottom): off by default;
  `RUSH_DEBUG_OVERLAY=1` starts with them on, F3 toggles them (docs/134).
- Optional extras, NOT original behaviour, off by default (docs/084 sec. 3):
  `RUSH_SHOW_EXIT_GAME=1` (or `defaults write Rush2049 ShowExitGame -bool YES`)
  enables the hidden MAIN MENU row EXIT GAME on the boot path, which quits to
  the desktop. `RUSH_ONLINE=1` (or `defaults write Rush2049 Online -bool YES`)
  turns MAIN MENU row 5 into ONLINE, which opens the planned online screens built on
  the game's own menu code (demo data, no networking yet; NEW, docs/103).
  `RUSH_UNLOCK_ALL=1` (or `defaults write Rush2049 UnlockAll -bool YES`) makes
  everything available: every track, stunt arena, OBSTACLE, battle arena, car,
  circuit and car part, through the game's own ALL CARS / ALL TRACKS / ALL PARTS
  cheat switches; nothing of it is saved on the Controller Pak (NEW, docs/136). The Controller Pak manager (hold START from power-on) is the
  ROM's own but not reached by the port yet (docs/084 sec. 3a).
- One resources folder: `Resources/` (README there). No ROM step at run time;
  `Resources/data` (cartridge data + code images, never committed) is written
  once by `tools/playable/make_resources.py Rush2049-Mac/Resources`.
- Venue starts: the game's own boot, menus and race load (docs/075); no RAM
  snapshots.

```
./build.sh                           # gamecore lib (GC_BUILD_DIR, default /tmp/app-build) + swift build
swift run                            # power-on boot: the game's own screens and menus (default)
RUSH_VENUE=track2 swift run          # straight into a venue (track1..6, battle1..8, stunt1..4, obstacle1, or index 0..18)
RUSH_VENUE=track1 RUSH_CAR=5 RUSH_AUTOPILOT=1 swift run   # test driver
RUSH_VENUE=track1 RUSH_XTRACK=sf swift run   # DEV-ONLY xtrack prototype (not original; docs/094)
swift test                           # 12 XCTests
RUSH_SELFTEST=physics|interp|audio|walls|framesync|hleinterp|crash .build/debug/Rush2049   # numeric checks, exit 0 = pass
RUSH_GUARD_CODE=1 RUSH_SELFTEST=physics .build/debug/Rush2049   # the same with the code guard on (docs/074 sec. 5)
RUSH_VENUE=track2 RUSH_HLE_TRACE=interp swift run   # draw-time interpolation log (F6 toggles, RUSH_HLE_INTERP=0 off)
RUSH_BOOT_SCRIPT=../tools/playable/scripts/race.txt swift run   # boot with a scripted pad (tools/playable format)
scripts/check_audio.sh               # menu music: app == native proof (step 3, the live app, now records the
                                     # booted game: start-up screens + title until START)
```

## Controls (port 1; host input only — the game decides what each N64 button does)

The keyboard and a game controller together produce **every** N64 button, so the
game's cheat codes (docs/054 sec. 2) can be entered. All held keys count in the
same frame (no key repeat), so "hold L+R+C-Up+C-Right, press Z" works by holding
Q + E + I + L and pressing Space. (Some keyboards cannot report many keys at once:
a hardware limit; a game controller avoids it.)

| N64 button | keyboard | game controller (extended gamepad) |
|---|---|---|
| analog stick | arrows / WASD (X and Y, full range; X ramps over ~0.15 s) | left stick |
| D-pad Up / Down / Left / Right | arrows / WASD (with the stick) | D-pad |
| A | X; **in a race also Up / W** (gas) | A, right trigger (gas) |
| B | Escape, Backspace; **in a race also Down / S** (brake) | B, left trigger (brake) |
| START | Return (or keypad Enter) | Menu |
| Z | Space, Z | Y |
| L | Q | L1 (left shoulder) |
| R | E (gear up in a race) | R1 (right shoulder) |
| C-Up | I | right stick up |
| C-Down | K (gear down in a race) | right stick down |
| C-Left | J (reverse in a race) | right stick left, X |
| C-Right | L | right stick right |

"In a race" = the game state word 0x801174B4 is 0x200000 (race frame before GO) or
0x400000 (racing); elsewhere (start-up screens, menus) Up / Down are only stick + D-pad.
In menus: arrows move (stick + D-pad), X sends A, Escape sends B, Return sends START; what each does on a screen is the game's own menu code.
Gas / brake / gear / reverse are what the player's control config in the game maps to A / B / R /
C-Down / C-Left (docs/075); the host only produces pad bits (`Sources/Input/PadInput.swift`).

Controls, switches and the full history: docs/061. The pre-gamecore Swift
approximation (physics, generated tracks, made-up car data) was in `Legacy/`
(never compiled); it was deleted in batch 12 (docs/056 sec. 9 "App cleanup"; git history keeps it).

San Francisco Rush 2049 and all related assets are trademarks of their owners.
