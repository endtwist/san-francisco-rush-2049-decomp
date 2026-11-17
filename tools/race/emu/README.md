# m64race — per-frame race-logic tracer (mupen64plus, headless)

Copy of /tmp/m64ctl's m64play/m64fakeinput, re-pathed to its own control dir
`/tmp/m64-race` (never touches /tmp/m64ctl). Adds a `trace <path>` command:
every frame callback appends `u32 'RTRC', u32 frame` + the raw (word-swapped)
RDRAM ranges 0x8002EB80+0x20, 0x8010FFC0+0x740, 0x8014A100+0x41A0,
0x80151C00+0x2C00 (read by tools/race/tracelib.py and game/race/test_race.c).

Build (macOS, mupen64plus 2.6.0 from Homebrew):

    mkdir -p /tmp/m64-race/cfg && cp tools/race/emu/*.c tools/race/emu/*.sh /tmp/m64-race/
    sed 's|/tmp/m64ctl|/tmp/m64-race|g' /tmp/m64cfg3/mupen64plus.cfg > /tmp/m64-race/cfg/mupen64plus.cfg
    cd /tmp/m64-race
    cc -O2 -shared -I/opt/homebrew/include -o m64fakeinput.dylib m64fakeinput.c
    cc -O2 -I/opt/homebrew/include -o m64race m64race.c

Commands (write to /tmp/m64-race/cmd): `load P`, `save P`, `dump P` (8 MB),
`trace P`, `untrace`, `fast` (speed limiter off), `quit`. Input plugin reads
/tmp/m64-race/buttons.txt and its own command file /tmp/m64-race/icmd.

Captures used by references/race-rules.md:

    ./run_trace.sh player_race.st /tmp/m64-race/trace_race1.bin 9000   # T1 race, 6 cars, 3 laps
    ./run_boot_trace.sh /tmp/m64-race/trace_attract.bin 7000            # 7 attract demo races, 6 tracks
    ./run_boot_dump.sh /tmp/m64-race/trace_attract2.bin 700 1700 2700 3700 4700 5700 7000

(`player_race.st` = copy of /tmp/m64ctl/player_race.st; probe full dump via run1.sh.)
The attract sequence is deterministic by emulator frame number (143 sampled
frames of two runs byte-identical), so the full dumps of run 2 match run 1.
