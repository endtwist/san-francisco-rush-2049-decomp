# 136 — "Unlock all" (optional extra, NEW, not original behaviour)

**Use:** Mac `RUSH_UNLOCK_ALL=1` or `defaults write Rush2049 UnlockAll -bool YES`; Windows
`RUSH_UNLOCK_ALL=1`; headless runner `tools/playable/run --unlock-all`. Off by default; with it off
nothing changes. Boot path only (the apps' normal run, not the `RUSH_VENUE` quick start).

**Code:** `Rush2049-Mac/Sources/GameCoreBridge/gcb_unlock_all.h` (header-only, so the bridge and the
runner run the same code), wired in `gcb.c` (`gcb_set_unlock_all_option`, the boot path's port
reach hook) and `tools/playable/run.c`. `gamecore/` and `game/` are not touched.

## 1. What it sets

The game's own mechanism, the one the developer-name backdoor uses (docs/054 sec. 2: profile
`000F1CC5 EJK` makes 0x800CCEFC set ALL CARS / ALL TRACKS / ALL PARTS):

| what | address | value |
|---|---|---|
| ALL CARS (CHEATS item 14) | s16 0x801164C0 | 1 |
| ALL TRACKS (item 15) | s16 0x801164C2 | 1 |
| ALL PARTS (item 16) | s16 0x801164C4 | 1 |

Their only reader is the unlock recompute 0x800F2A28 (`unl_recompute`), which rebuilds every per-player
unlock array (tracks 0x80150DD8, cars, circuits, transmissions, engines, tires, frames) from the
profile and these switches. With them on: every track, battle arena, stunt arena and OBSTACLE, all 13
cars, all 4 circuits, and every car part except the BATTLE transmissions (the game forces those to 0
even with ALL PARTS; they are the battle mode's own).

**Not set** (the backdoor sets them too): 0x801164A1 (shows CHEATS on the main menu; not needed) and
0x801148E4. The results flow 0x800F64D4 reads 0x801148E4: in game mode 2 with a ghost pending, set
means 0x800F1210(4) instead of the ghost save 0x800CC040 (docs/048), i.e. the ghost is not saved (read
from the ported code, not run). Leaving it 0 keeps saving exactly as without the option.

## 2. When

From the port dispatch's reach hook, at the game-loop entry 0x800FD464 (once per game frame, between
frames):

1. if any of the three switches is not 1, all three are set to 1 and a recompute is owed. This covers
   power-on, the defaults init 0x800DE45C (which zeroes them; one caller, 0x800EED3C) and a player
   turning one OFF on the CHEATS screen;
2. every entry to the MAIN MENU (state 0x801174B4 == 0x10) also owes a recompute;
3. an owed recompute runs only in a front-end menu state (MAIN MENU, PLAYERS, SELECT MODE, SELECT
   TRACK, car select, CHEATS; never in a race or the results flow) and only when every active
   player's profile handle chain points into RDRAM: the game's own 0x800F2A28 through the port
   dispatch (`pp_call_v`), as the game's own callers do.

The game also runs 0x800F2A28 itself when the PLAYERS screen is left and after each race, with the
switches already on, so SELECT TRACK, car select and car setup always see the full arrays. Because the
arrays are already full before a race, the post-race "CONGRATULATIONS! YOU JUST UNLOCKED" screen does
not appear for them.

## 3. Why saves are safe

The switches and the unlock arrays are not part of the 0x810-byte player profile (docs/054 sec. 2)
and the option writes nothing else, so no unlock state reaches the Controller Pak. The profile's own
progress (miles, coins, stunt / battle points, circuit placings, records) is only written by the
game, as without the option; turning the option off brings back the real progress.

One effect of using unlocked things is the game's own: each car's stored set-up in the profile
(records of 0x10 bytes at profile +0x760.., written when a race starts) keeps the parts the player
chose. Without the option the game checks those against the profile's unlocked parts and steps a
locked one down before saving (seen below on a fresh profile); with it, nothing is locked, so a
chosen part stays. Loaded later without the option, the same check should step it down again
(**inferred** from the fresh-profile case, not run). The original CHEATS screen has the same effect.

## 4. Verification

Headless runner, own build dir, gamecore tree (`race_t6` also with `GC_TREE=game`):

* **SELECT TRACK, no pak** (power-on, JUST PLAY, SELECT TRACK; RDRAM dump at the first 0x80 frame):
  off: tracks `1111 00 1111 0000 1 000` (TRACK 1-4, BATTLE 1-4, STUNT 1), cars 0-5, circuit BEGINNER,
  base parts; on: all 19 tracks, 13 cars, 4 circuits, transmissions 0-5, all engines, tires and frames.
* **Locked venues and cars reach the race** (session scripts, `waitw` on the venue s8 0x8014978C
  and the car slot 0x80153E88 + 8p, +1): TRACK 6 + PANTHER, STUNT 4 + MINI XS, OBSTACLE + LOCUST LX,
  2P BATTLE 8 + VENOM / EURO LX: all ok with the option; without it TRACK 6 and STUNT 4 are not
  selectable (both waits time out). 0 stubs in every run; `applied=1 recomputes=1`.
* **App bridge**: a throwaway harness linking `gcb.c` + `.gamecore/libgamecore_app.a` (the boot path,
  `gcb_boot_start`, no pak) to SELECT TRACK shows the same arrays off / on.
* **Fresh Controller Pak** (CREATE PLAYER session of the pak gate, `--pak-dump`): the pak images
  with and without the option are byte-identical, and the profile's arrays at car select are full
  with the option. The ghost-race pak session (ghost note saved, raced against): byte-identical.
  CREATE PLAYER + a 3-lap race to the results: identical except four bytes in three car set-up
  records (sec. 3): without the option the game rewrote them at race start (two extra note writes,
  part choices stepped down), with it the profile's defaults stayed. Race results, miles and records
  are identical.
* **Option off, unchanged**: playthrough gate 6/6 PASS, `run --modes` PASS, pak gate PASS (all
  rows). `run --modes --unlock-all`: PASS as well.
* **Builds**: Mac app `./build.sh` (own `GC_BUILD_DIR`) OK. Windows: no Windows toolchain here;
  `src/game.c` passes a host-clang `-fsyntax-only` check with SDL2 headers, and `gcb.c` is the same
  file the Mac build compiles.
