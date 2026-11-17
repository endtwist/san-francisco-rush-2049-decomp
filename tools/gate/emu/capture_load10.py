#!/usr/bin/env python3
"""tools/gate/emu/capture_load10.py NAME --venue V [--car C] [--loaddumps N] [--codes DUMP]
DEVELOPMENT ONLY. Emulator capture of the first race frame after the given
menu choices, made ONLY with controller input (no writes into game memory; the batch-9 captures
of capture_venue.py poked the track / car index bytes 0x8013A074 / 0x801427A0 / 0x8014978C /
0x8013A075 that the standalone start's scaffolding also writes, so the comparison could not see
a wrong address there).

Path (tools/gate/emu/m64sf, POWER-ON, no savestate, four pads, no Controller Pak):
  title -> START -> START -> MAIN MENU
  [venue / car locked on a fresh profile (references/unlocks-and-cheats.md: TRACK5/6, DM5-8, STUNT2-4,
   OBSTACLE, cars 6-12): the CHEATS-menu code on the main menu (code record 21), D-down x5,
   A -> CHEATS screen; for ALL CARS (item 14) / ALL TRACKS (item 15): move there, enter the
   item's code, D-right = ON; B -> main menu; D-up x5 -> PLAYERS]
  [battle: D-right = 2 players] A -> players screen A (battle: A on pad 2 too)
  -> SELECT MODE D-down x {race 0, battle 3, stunt 4, obstacle 5} A
  -> SELECT TRACK D-right x (venue - first venue of the mode) -> A
  -> car select D-right x CAR_MOVES[C] (the screen's own car order, below) -> (battle: A on pad 2) A
The unlock cheats take effect at the next unl_recompute (0x800F2A28), which the players screen
runs. The code steps are read from the CHEATS screen's code records (ovl_a data 0x803B3460,
0xA4 bytes each) in a main-menu RDRAM dump (--codes, default dumps/load10/emu/menu.bin.gz,
made by the first capture: `capture_load10.py menu --menu-only`).

Dumps (big-endian RDRAM, $CAP = $M64SF/cap, default /tmp/m64-load10/cap): NAME_track (SELECT
TRACK after the D-pad moves), NAME_car (car select after the moves), NAME_req (first poll with
state 0x40000), with --loaddumps N: NAME_load_KK every N polls while the state is not 0x200000,
NAME_grid (first poll with state 0x200000 = first race frame), NAME_grid4 (4 polls later).
The run checks that the SELECT TRACK screen itself left venue V in s8 0x8014978C (exit 3 if not)."""
import gzip, os, struct, subprocess, sys

ROM = os.environ.get('GC_ROM', '/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64')
CTL = os.environ.get('M64SF', '/tmp/m64-load10')
CAP = os.environ.get('CAP', CTL + '/cap')
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

# game button bits -> mupen64plus BUTTONS bits (tools/unlocks/emu/gen_script.py)
GAME2MUPEN = {0x1: 0x10, 0x2: 0x80, 0x4: 0x40, 0x80: 0x20, 0x100: 0x2000, 0x200: 0x1000,
              0x400: 0x8, 0x800: 0x4, 0x1000: 0x2, 0x2000: 0x1, 0x4000: 0x800,
              0x8000: 0x400, 0x10000: 0x200, 0x20000: 0x100}
LOCKED_VENUES = {4, 5, 10, 11, 12, 13, 15, 16, 17, 18}
LOCKED_CARS = set(range(6, 13))
# D-right presses from the start cursor to car C. The car-select screen's order (measured with
# --car-moves, references/race-rules.md): fresh profile 2 3 0 1 4 5; with ALL CARS 2 3 0 1 7 4 5 6 8 9 10 11 12
CAR_MOVES = {2: 0, 3: 1, 0: 2, 1: 3, 4: 4, 5: 5}
CAR_MOVES_ALL = {2: 0, 3: 1, 0: 2, 1: 3, 7: 4, 4: 5, 5: 6, 6: 7, 8: 8, 9: 9, 10: 10, 11: 11, 12: 12}


def mup(g):
    m = 0
    for b, v in GAME2MUPEN.items():
        if g & b: m |= v
    assert g & ~sum(GAME2MUPEN) == 0, hex(g)
    return m


def codes(path):
    d = gzip.open(path).read() if path.endswith('.gz') else open(path, 'rb').read()
    R = lambda a: struct.unpack('>I', d[a & 0x7FFFFF:(a & 0x7FFFFF) + 4])[0]
    def code(k):
        b = 0x803B3460 + 0xA4 * k
        return [(mup(R(b + 4 + 4 * i)), mup(R(b + 0x54 + 4 * i))) for i in range(d[b & 0x7FFFFF])]
    return code


def venue_path(v):
    if v < 6: return 'race', 0, v
    if v < 14: return 'battle', 3, v - 6
    if v < 18: return 'stunt', 4, v - 14
    return 'obstacle', 5, 0


def main():
    a = sys.argv[1:]
    name = a[0]
    venue = 0; car = 0; loaddumps = 0; menu_only = False; car_moves = None; force_cars = False; force_tracks = False
    cfile = os.path.join(ROOT, 'dumps/load10/emu/menu.bin.gz')
    i = 1
    while i < len(a):
        if a[i] == '--venue': venue = int(a[i + 1]); i += 2
        elif a[i] == '--car': car = int(a[i + 1]); i += 2
        elif a[i] == '--loaddumps': loaddumps = int(a[i + 1]); i += 2
        elif a[i] == '--codes': cfile = a[i + 1]; i += 2
        elif a[i] == '--menu-only': menu_only = True; i += 1
        elif a[i] == '--car-moves': car_moves = int(a[i + 1]); i += 2   # probe: raw D-right count (negative: D-left)
        elif a[i] == '--all-cars': force_cars = True; i += 1
        elif a[i] == '--all-tracks': force_tracks = True; i += 1   # the cheat on an unlocked venue (the cheat-path reference, references/race-rules.md)
        else: raise SystemExit('bad arg ' + a[i])
    mode, item, right = venue_path(venue)
    P = ['wait 40000000 60', 'press 10 6', 'wait 4 60', 'press 10 6', 'wait 10 60']
    if menu_only:
        P += ['dump %s/%s.bin' % (CAP, name), 'quit']
    else:
        cheats = ([14] if car in LOCKED_CARS or force_cars else []) + ([15] if venue in LOCKED_VENUES or force_tracks else [])
        if cheats:
            code = codes(cfile)
            def enter(steps):
                out = []
                for hold, press in steps:
                    if hold: out.append('btn %x 4' % hold)
                    out += ['btn %x 6' % (hold | press), 'btn 0 8']
                return out
            P += ['frames 20'] + enter(code(21)) + ['frames 30']     # CHEATS-menu code on the main menu
            P += ['press 04 6'] * 5 + ['frames 20', 'press 80 6', 'frames 60']   # down x5 -> CHEATS, A
            sel = 0
            for k in cheats:
                while sel < k: P.append('press 04 6'); sel += 1
                P += ['frames 10'] + enter(code(k)) + ['frames 10', 'press 01 6', 'frames 10']
            P += ['frames 20', 'press 40 6', 'frames 60']             # B -> main menu
            P += ['press 08 6'] * 5 + ['frames 20']                   # up x5 -> PLAYERS
            P += ['dump %s/%s_cheat.bin' % (CAP, name)]
        if mode == 'battle':
            P += ['press 01 6']          # PLAYERS row: D-right -> 2 players
        P += ['press 80 6', 'wait 20 60', 'press 80 6']
        if mode == 'battle':
            P += ['press 80 6 1']        # the second player confirms on pad 2
        P += ['wait 40 60']
        P += ['press 04 6'] * item
        P += ['press 80 6', 'wait 80 90']
        P += ['press 01 6'] * right
        P += ['frames 30', 'dump %s/%s_track.bin' % (CAP, name), 'press 80 6', 'wait 100 90']
        # the car-select cursor starts on car 2 on a fresh profile (u8 0x8013A075, seen in the capture)
        mv = car_moves if car_moves is not None else (CAR_MOVES_ALL if 14 in cheats else CAR_MOVES)[car]
        P += (['press 01 6'] * mv) if mv >= 0 else (['press 02 6'] * -mv)
        P += ['frames 30', 'dump %s/%s_car.bin' % (CAP, name)]
        if mode == 'battle':
            P += ['press 80 6 1']        # player 2 confirms first (pad 2)
        P += ['tap 80 6', 'watchdump 801174B4 FFFFFFFF 40000 %s/%s_req.bin' % (CAP, name)]
        if loaddumps:
            P += ['everydump 801174B4 FFFFFFFF 200000 %d %s/%s_load' % (loaddumps, CAP, name)]
        P += ['watchdump 801174B4 200000 200000 %s/%s_grid.bin' % (CAP, name),
              'frames 4', 'dump %s/%s_grid4.bin' % (CAP, name), 'quit']
    os.makedirs(CAP, exist_ok=True)
    prog = '%s/%s.prog' % (CAP, name)
    open(prog, 'w').write('\n'.join(P) + '\n')
    with open('%s/%s.log' % (CAP, name), 'w') as lf:
        subprocess.run([CTL + '/m64sf', ROM, prog, CTL], stdout=lf, stderr=subprocess.STDOUT, timeout=900)
    for l in open('%s/%s.log' % (CAP, name)):
        if l.startswith(('STATE', 'DUMP', 'END')): print(l.rstrip())
    if menu_only:
        return 0
    t = open('%s/%s_track.bin' % (CAP, name), 'rb').read()
    got = struct.unpack('>b', t[0x14978C:0x14978D])[0]
    g = open('%s/%s_grid.bin' % (CAP, name), 'rb').read()
    print('CHECK venue s8 0x8014978C=%d (want %d) u8 0x8013A074=%d s8 0x801427A0=%d player 1 car (slot 0x80153E88 +1)=%d (want %d) game mode %d'
          % (got, venue, t[0x13A074], struct.unpack('>b', t[0x1427A0:0x1427A1])[0], g[0x153E89], car, g[0x14A113]))
    return 0 if got == venue and g[0x153E89] == car else 3


if __name__ == '__main__':
    sys.exit(main())
