# Battle-mode capture harness (private emulator copy)

Sources for the `/tmp/m64-battle/` mupen64plus driver used to capture the
battle RDRAM fixtures in `gamecore/battle/fixtures/` (doc 047 §3). Derived from
`/tmp/m64ctl/m64play.c` + `m64fakeinput.c` with all paths moved to
`/tmp/m64-battle` and these commands added to the `cmd` file:
`dump <path>`, `dumpn <prefix> <n> [stride]` (one full RDRAM dump every
`stride` frames), `poke <hexaddr> <hexbytes>`, `shot <raw>`, `save/load`.

Build (macOS, Homebrew mupen64plus 2.6.0):

    mkdir -p /tmp/m64-battle/{cfg,play,sram,shared,cap,cap2}
    cp /tmp/m64cfg3/mupen64plus.cfg /tmp/m64-battle/cfg/   # then point SaveStatePath/ScreenshotPath/SaveSRAMPath/SharedDataPath at /tmp/m64-battle
    cc -O2 -I/opt/homebrew/Cellar/mupen64plus/2.6.0/include -o /tmp/m64-battle/m64b m64b.c
    cc -O2 -shared -I/opt/homebrew/Cellar/mupen64plus/2.6.0/include -o /tmp/m64-battle/m64bin.dylib m64bin.c
    cp nav.py capture.sh capture2.sh /tmp/m64-battle/

Navigation to a battle (see nav.py): `start`; wait ~25 s; `press 0x10`
(START); `press 0x01` (players 2); `press 0x80`; `press 0x80 0`, `press 0x80 1`
(JUST PLAY both); `save modesel_2p.st`; `press 0x08` (up wraps to BATTLE);
`press 0x80` x2 (track BATTLE 1); `press 0x80 0`, `press 0x80 1` (cars) ->
gameplay mode 6; `save battle_start.st`. Fire = Z (mupen bit 0x20).
RDRAM dumps are word-swapped (mupen quirk); the harness de-swaps on load.
