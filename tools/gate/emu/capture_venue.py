#!/usr/bin/env python3
"""tools/gate/emu/capture_venue.py NAME [--mode race|stunt|battle] [--track N] [--car-right K]
DEVELOPMENT ONLY. Drives the snapfree emulator (tools/gate/emu/m64sf, from
POWER-ON, no savestate, no Controller Pak) through the game's own menus:
title -> START -> START -> main menu -> A (PLAYERS) [battle: D-right = 2 players, A on pad 2]
-> players A -> SELECT MODE (down x item, A) -> SELECT TRACK -> (track index: D-right N
times; a locked venue is selected by writing the screen's track index words exactly as
tools/content/capture.py does, documented there) -> A -> car select (D-right K; --car C
writes the car-select cursor bytes 0x803B9FD0 / 0x8013A075 = C, the way a locked venue is
selected) -> A
and dumps RDRAM (big-endian) at: main menu, SELECT TRACK, car select, the first poll
with state 0x40000 (after the car-select confirm's state change), the first poll with
state 0x200000 (first race frame) and 4 polls later. Output: $CAP/NAME_*.bin (default
/tmp/m64-snapfree/cap), log NAME.log."""
import os, subprocess, sys
ROM = os.environ.get('GC_ROM', '/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64')
CTL = os.environ.get('M64SF', '/tmp/m64-snapfree')
CAP = os.environ.get('CAP', CTL + '/cap')
IDX_WORDS = (0x803BA84C, 0x803BAC78, 0x803BAC90)
IDX_BYTES = (0x8013A074, 0x801427A0, 0x8014978C)

def main():
    a = sys.argv[1:]
    name = a[0]
    mode = 'race'; track = 0; car = 0; poke = False; carpoke = None; drive = 0
    i = 1
    while i < len(a):
        if a[i] == '--mode': mode = a[i + 1]; i += 2
        elif a[i] == '--track': track = int(a[i + 1]); i += 2
        elif a[i] == '--car-right': car = int(a[i + 1]); i += 2
        elif a[i] == '--poke-track': poke = True; i += 1
        elif a[i] == '--car': carpoke = int(a[i + 1]); i += 2
        elif a[i] == '--drive': drive = int(a[i + 1]); i += 2
        else: raise SystemExit('bad arg ' + a[i])
    item = {'race': 0, 'stunt': 4, 'battle': 3, 'obstacle': 5}[mode]   # D-down presses; battle (2 players): 0 -> 1 -> 4 -> 6
    P = []
    P += ['wait 40000000 60', 'press 10 6', 'wait 4 60', 'press 10 6', 'wait 10 60']
    P += ['dump %s/%s_menu.bin' % (CAP, name)]
    if mode == 'battle':
        P += ['press 01 6']          # main-menu row 0 (PLAYERS): D-right -> 2 players (tools/playable/scripts/battle.txt)
    P += ['press 80 6', 'wait 20 60', 'press 80 6']
    if mode == 'battle':
        P += ['press 80 6 1']        # the second player confirms on pad 2
    P += ['wait 40 60']
    P += ['press 04 6'] * item
    P += ['press 80 6', 'wait 80 90']
    if poke:
        # the screen's own copies: race mode also keeps u8 0x8013A074 (last race track); in stunt /
        # battle the ROM leaves it untouched (seen on the D-pad captures pst / pbt, references/rom-and-resources.md)
        ib = IDX_BYTES if mode in ('race', 'obstacle') else IDX_BYTES[1:]
        P += ['poke %x %x' % (w, track) for w in IDX_WORDS] + ['pokeb %x %x' % (b, track) for b in ib] + ['frames 30']
    else:
        P += ['press 01 6'] * track
    P += ['frames 30', 'dump %s/%s_track.bin' % (CAP, name), 'press 80 6', 'wait 100 90']
    P += ['press 01 6'] * car
    if carpoke is not None:   # the car-select cursor (overlay s8 0x803B9FD0 + player, main-image mirror u8 0x8013A075)
        P += ['pokeb 803B9FD0 %x' % carpoke, 'pokeb 8013A075 %x' % carpoke]
        if mode == 'battle':
            P += ['pokeb 803B9FD1 %x' % carpoke]
    P += ['frames 30', 'dump %s/%s_car.bin' % (CAP, name)]
    if mode == 'battle':
        P += ['press 80 6 1']        # player 2 confirms first (pad 2)
    P += ['tap 80 6',
          'watchdump 801174B4 FFFFFFFF 40000 %s/%s_req.bin' % (CAP, name),
          'watchdump 801174B4 200000 200000 %s/%s_grid.bin' % (CAP, name),
          'frames 4', 'dump %s/%s_grid4.bin' % (CAP, name)]
    if drive:   # --drive N: hold A (gas) from the grid dump + 4 polls, the player car (0x8014A250) pos / vel every 2 polls
        P += ['tap 80 %d' % (drive + 10)]
        for k in range(drive // 2):
            P += ['peek 8014A470 6', 'frames 2']
    P += ['quit']
    os.makedirs(CAP, exist_ok=True)
    prog = '%s/%s.prog' % (CAP, name)
    open(prog, 'w').write('\n'.join(P) + '\n')
    with open('%s/%s.log' % (CAP, name), 'w') as lf:
        subprocess.run([CTL + '/m64sf', ROM, prog, CTL], stdout=lf, stderr=subprocess.STDOUT, timeout=900)
    for l in open('%s/%s.log' % (CAP, name)):
        if l.startswith(('STATE', 'DUMP', 'END')): print(l.rstrip())
    if drive: print('PEEK lines: %d' % sum(1 for l in open('%s/%s.log' % (CAP, name)) if l.startswith('PEEK')))

if __name__ == '__main__':
    main()
