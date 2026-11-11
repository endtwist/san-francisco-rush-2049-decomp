#!/usr/bin/env python3
"""tools/gate/crash_capture.py SCENARIO [...] — DEVELOPMENT ONLY (docs/078).

Records deliberate wrecks on the ROM in the crash10 emulator driver (tools/gate/crash_m64.c,
built by tools/gate/crash_emu_build.sh into $M64CRASH, default /tmp/m64-crash10): power-on, the
game's own menus with the menu choices of tools/gate/emu/capture_venue.py (no savestate, no
Controller Pak), then a scripted pad sequence until the player car's crash byte car+0x640
(0x8014A250 + 0x640) becomes non-zero. The frame stream (recwin: PRE polls before the trigger,
the trigger poll, POST polls after it, every poll's full RDRAM + the pad words the game read) is
written to $CAP/NAME.crf.gz (default $M64CRASH/cap). The first race frame is also dumped
(NAME_grid.bin) so the standalone start can be compared with it.

Scenarios (all inputs are pad words: buttons | stick x << 16 | stick y << 24; A = 0x80 here):
  wall      TRACK 1, car 0: full gas from the first race frame, at GO + 181 polls full right
            stick -> head-on into the right-hand wall (crash at ~poll 1700).
  jump      TRACK 1, car 0: full gas; 300 polls after the first race frame the player car is
            lifted 600 ft (addf car+0x230; a velocity poke is overwritten by the ROM's next tick) and
            lands after a ~6 s fall (designed: no Track 1 jump in reach of a scripted pad sequence).
  flip      BATTLE 1 (arena, 2 players), car 0: full gas; 300 polls after the first race frame the
            player car is lifted 30 ft and turned upside down (rows 0 and 1 of its rotation
            car+0x2EC negated: 180 deg about its forward row 2) -> lands on its roof.
  carcar    TRACK 1, car 0: full gas; 400 polls after the first race frame the player car is put
            150 ft ahead of AI car 1, facing it, with car 1's velocity reversed (crash_m64 'ahead')
            -> head-on car-on-car impact.
  stuck     TRACK 1, car 0, no input at all: the stuck-car check 0x800CF69C (race frame update)
            sends the standing car to the respawn (rec+0x358 = 2, no crash byte); trigger = the
            wreck-state byte rec+0x358 (TRIG env: ADDR MASK, default the crash byte).
  drop      TRACK 1, car 0, no input: 30 polls after the first race frame (pre-GO, the car at
            rest on the grid) the player car is lifted 600 ft and lands at ~200 ft/s on its grid
            spot -> wreck -> respawn. The reference of RUSH_SELFTEST=crash: a stationary pre-GO
            car is the same in the app's standalone start and in the ROM (docs/075 sec. 4), so
            the whole sequence can be compared with no trajectory drift.
Scenario definitions live in SCEN below; each is (menu, [(pad word, polls), ...], pokes)."""
import os, subprocess, sys
ROM = os.environ.get('GC_ROM', '/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64')
CTL = os.environ.get('M64CRASH', '/tmp/m64-crash10')
CAP = os.environ.get('CAP', CTL + '/cap')
CAR0 = 0x8014A250
CRASH = CAR0 + 0x640
IDX_WORDS = (0x803BA84C, 0x803BAC78, 0x803BAC90)
IDX_BYTES = (0x8013A074, 0x801427A0, 0x8014978C)

def menu(mode, track):
    """The menu program of capture_venue.py (race / battle), up to the first race frame."""
    item = {'race': 0, 'battle': 3}[mode]
    P = ['wait 40000000 60', 'press 10 6', 'wait 4 60', 'press 10 6', 'wait 10 60']
    if mode == 'battle':
        P += ['press 01 6']
    P += ['press 80 6', 'wait 20 60', 'press 80 6']
    if mode == 'battle':
        P += ['press 80 6 1']
    P += ['wait 40 60'] + ['press 04 6'] * item + ['press 80 6', 'wait 80 90']
    if track:
        ib = IDX_BYTES if mode == 'race' else IDX_BYTES[1:]
        P += ['poke %x %x' % (w, track) for w in IDX_WORDS] + ['pokeb %x %x' % (b, track) for b in ib] + ['frames 30']
    P += ['frames 30', 'press 80 6', 'wait 100 90', 'frames 30']
    if mode == 'battle':
        P += ['press 80 6 1']
    P += ['tap 80 6', 'watchdump 801174B4 200000 200000 %s/%%s_grid.bin' % CAP]
    return P

# (menu mode, track, phases [(pad0 word, polls, pad1 word or None)], extra program lines before recwin)
CAR0Y = CAR0 + 0x230
CAR0M = CAR0 + 0x2EC
SCEN = {
    'wall':   ('race', 0, [(0x80, 400), (0x00500080, 0)], []),
    'jump':   ('race', 0, [(0x80, 300)], ['addf %X 600' % CAR0Y]),
    'flip':   ('battle', 6, [(0x80, 300, 0x80)], ['addf %X 30' % CAR0Y, 'negf %X 6' % CAR0M]),
    'carcar': ('race', 0, [(0x80, 400)], ['ahead 0 1 150']),
    'drop':   ('race', 0, [(0x00, 30)], ['addf %X 600' % CAR0Y]),
    'stuck':  ('race', 0, [(0x00, 0)], []),
}

def main():
    a = sys.argv[1:]
    name = a[0]
    pre = int(os.environ.get('PRE', '60')); post = int(os.environ.get('POST', '900'))
    mode, track, phases, extra = SCEN[name]
    P = [l.replace('%s', name) for l in menu(mode, track)]
    for w, n, *p1 in phases:
        P += ['hold %X 0' % w]
        if p1 and p1[0] is not None: P += ['hold %X 1' % p1[0]]
        if n: P += ['frames %d' % n]
    P += extra
    trig = {'stuck': (0x80152818 + 0x358, 0xFF000000)}.get(name, (CRASH, 0xFF000000))
    P += ['recwin %s/%s.crf.gz %d %d %X %X 0' % (CAP, name, pre, post, trig[0], trig[1]), 'quit']
    os.makedirs(CAP, exist_ok=True)
    prog = '%s/%s.prog' % (CAP, name)
    open(prog, 'w').write('\n'.join(P) + '\n')
    with open('%s/%s.log' % (CAP, name), 'w') as lf:
        subprocess.run([CTL + '/m64sf', ROM, prog, CTL], stdout=lf, stderr=subprocess.STDOUT, timeout=1800)
    for l in open('%s/%s.log' % (CAP, name)):
        if l.startswith(('TRIGGER', 'RECEND', 'END', 'DUMP')): print(l.rstrip())

if __name__ == '__main__':
    main()
