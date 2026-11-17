#!/usr/bin/env python3
"""Capture race-resident RDRAM dumps + emulator screenshots per track / car.

Recipe (validated 2026-11-07, see references/tracks-and-roads.md):
  * savestate at SELECT TRACK (screen idx 0x15) = /tmp/m64-content/states/tracksel.st
  * track index (0-5 TRACK 1-6, 6-13 BATTLE 1-8, 14.. STUNT; read from the
    on-screen label after poking) is mirrored in 6 places; poking all of them
    before pressing A loads that track even if it is locked:
        u32 0x803BA84C, 0x803BAC78, 0x803BAC90 (ovl1 module state)
        u8  0x8013A074, 0x801427A0, 0x8014978C
  * A -> SELECT CAR (idx 0x3C), A -> race (idx 0x66).

usage:
  capture.py track <idx> <name> [--rice] [--secs N]
  capture.py battle <idx> <name> [--rice] [--secs N]   # BATTLE-mode route (needed for BATTLE 7/8)
  capture.py cars                 # car-select dumps for all 14 cars
  capture.py drive <idx> <name> [--battle]   # driven dumps at 6..66 s into dumps/content/drive
  CONTENT_DUMPS / CONTENT_SHOTS override the output dirs.
"""
import sys, os, time, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import emu

OUT = os.environ.get('CONTENT_DUMPS', '/tmp/m64-content/dumps')
SHOTS = os.environ.get('CONTENT_SHOTS', '/tmp/m64-content/shots')
TRACKSEL = '/tmp/m64-content/states/tracksel.st'
IDX_WORDS = (0x803BA84C, 0x803BAC78, 0x803BAC90)
IDX_BYTES = (0x8013A074, 0x801427A0, 0x8014978C)


def wait_idx(want, timeout=60):
    t0 = time.time()
    while time.time() - t0 < timeout:
        s = emu.state()
        if s and s[1] == want:
            return s
        time.sleep(0.2)
    raise RuntimeError('screen idx 0x%x not reached (now %r)' % (want, emu.state()))


def capture_track(idx, name, rice=False, secs=8.0):
    p = emu.start(gfx='rice' if rice else 'glide',
                  cfg='/tmp/m64-content/cfg_rice' if rice else None)
    try:
        emu.cmd('load ' + TRACKSEL)
        wait_idx(0x15)
        time.sleep(1.0)
        for a in IDX_WORDS:
            emu.cmd('poke %x %x' % (a, idx))
        for a in IDX_BYTES:
            emu.cmd('pokeb %x %x' % (a, idx))
        time.sleep(1.0)
        emu.shot('%s/%s_label.png' % (SHOTS, name))
        emu.press('A')
        wait_idx(0x3C)
        time.sleep(1.5)
        for attempt in range(6):        # the A on SELECT CAR is sometimes eaten
            emu.press('A')
            try:
                wait_idx(0x66, timeout=8 if attempt < 5 else 120)
                break
            except RuntimeError:
                if emu.state() and emu.state()[1] != 0x3C:
                    wait_idx(0x66, timeout=120)
                    break
        f0 = emu.state()[0]
        emu.wait_frames(int(secs * 60))
        emu.shot('%s/%s_race_a.png' % (SHOTS, name))
        emu.dump('%s/%s_race.bin' % (OUT, name))
        emu.wait_frames(60)
        emu.shot('%s/%s_race_b.png' % (SHOTS, name))
        info = {'idx': idx, 'name': name, 'race_start_frame': f0,
                'dump_frame_after_start': int(secs * 60), 'gfx': 'rice' if rice else 'glide'}
        json.dump(info, open('%s/%s_race.json' % (OUT, name), 'w'))
        print('captured', info)
    finally:
        emu.quit(p)


CAR_BYTES = (0x8013A075, 0x803B9FD0)   # car index = CARn - 1 (0..12), found by diffing
CAR_HALFS = (0x803BA018,)               # car-select dumps cs_0..5 (ROCKET ZX..BRUISER)


def capture_car(c, secs=1.5, track=0):
    """Race-start dump with player car index c on TRACK 1 (grid: player + AI
    cars drawn in the frame DL with their wheels)."""
    p = emu.start()
    name = 'car_%02d' % c
    try:
        emu.cmd('load /tmp/m64-content/states/carsel.st')
        wait_idx(0x3C)
        time.sleep(1.0)
        for a in CAR_BYTES:
            emu.cmd('pokeb %x %x' % (a, c))
        for a in CAR_HALFS:
            emu.cmd('pokeh %x %x' % (a, c))
        time.sleep(1.5)
        emu.shot('%s/%s_select.png' % (SHOTS, name))
        emu.dump('%s/%s_select.bin' % (OUT, name))
        for attempt in range(6):
            emu.press('A')
            try:
                wait_idx(0x66, timeout=8 if attempt < 5 else 120)
                break
            except RuntimeError:
                if emu.state() and emu.state()[1] != 0x3C:
                    wait_idx(0x66, timeout=120)
                    break
        emu.wait_frames(int(secs * 60))
        emu.shot('%s/%s_race_a.png' % (SHOTS, name))
        emu.dump('%s/%s_race.bin' % (OUT, name))
        json.dump({'car_index': c, 'secs_after_race_idx': secs}, open('%s/%s_race.json' % (OUT, name), 'w'))
        print('captured', name)
    finally:
        emu.quit(p)


def capture_battle_mode(idx, name, secs=8.0, rice=False):
    """BATTLE 7/8 hang the game when started from SINGLE RACE; enter real
    BATTLE mode instead: SELECT MODE activity row byte 0x803B4679 + 7*progress
    (0x8014A108 = 1) + item 6 -> 1 (game/frontend/fe_mode_select.c),
    selection 0x803B469C = 6, A -> battle SELECT TRACK (idx 0x14), poke the
    track index like capture_track, A -> SELECT CAR (0x3C), A -> race (screen idx 0x17 in battle mode)."""
    p = emu.start(gfx='rice' if rice else 'glide',
                  cfg='/tmp/m64-content/cfg_rice' if rice else None)
    try:
        emu.cmd('load ' + TRACKSEL)
        wait_idx(0x15)
        time.sleep(1.0)
        emu.press('B')
        wait_idx(0x03)
        time.sleep(1.0)
        emu.cmd('pokeb 803b4686 1')
        emu.cmd('poke 803b469c 6')
        time.sleep(1.0)
        emu.press('A')
        wait_idx(0x14)
        time.sleep(1.5)
        for a in IDX_WORDS:
            emu.cmd('poke %x %x' % (a, idx))
        for a in IDX_BYTES:
            emu.cmd('pokeb %x %x' % (a, idx))
        time.sleep(1.0)
        emu.shot('%s/%s_label.png' % (SHOTS, name))
        emu.press('A')
        wait_idx(0x3C)
        time.sleep(1.5)
        for attempt in range(6):           # battle-mode race screen idx = 0x17
            emu.press('A')
            t0 = time.time()
            while time.time() - t0 < 8 and (not emu.state() or emu.state()[1] not in (0x17, 0x66)):
                time.sleep(0.2)
            if emu.state() and emu.state()[1] in (0x17, 0x66):
                break
        if emu.state()[1] not in (0x17, 0x66):
            raise RuntimeError('battle race screen not reached (%r)' % (emu.state(),))
        f0 = emu.state()[0]
        emu.wait_frames(int(secs * 60))
        emu.shot('%s/%s_race_a.png' % (SHOTS, name))
        emu.dump('%s/%s_race.bin' % (OUT, name))
        json.dump({'idx': idx, 'name': name, 'mode': 'BATTLE', 'race_start_frame': f0,
                   'dump_frame_after_start': int(secs * 60), 'gfx': 'rice' if rice else 'glide'},
                  open('%s/%s_race.json' % (OUT, name), 'w'))
        print('captured', name)
    finally:
        emu.quit(p)


DRIVE = os.environ.get('CONTENT_DRIVE', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..',
                                                    'dumps', 'content', 'drive'))


def capture_drive(idx, name, battle=False, times=(6, 14, 24, 36, 50, 66)):
    """Driven-race dumps for render-state / prop observations.
    Same route as capture_track (or capture_battle_mode), then A (gas, references/input-and-controls.md)
    held with a slow left/right sweep so the camera passes more of the venue;
    an RDRAM dump + screenshot at each time (s after the race screen) into
    dumps/content/drive/<name>_tNN.bin (archived: the observation index scans it)."""
    os.makedirs(DRIVE, exist_ok=True)
    p = emu.start()
    try:
        emu.cmd('load ' + TRACKSEL)
        wait_idx(0x15)
        time.sleep(1.0)
        race = (0x66,)
        if battle:
            emu.press('B')
            wait_idx(0x03)
            time.sleep(1.0)
            emu.cmd('pokeb 803b4686 1')
            emu.cmd('poke 803b469c 6')
            time.sleep(1.0)
            emu.press('A')
            wait_idx(0x14)
            time.sleep(1.5)
            race = (0x17, 0x66)
        for a in IDX_WORDS:
            emu.cmd('poke %x %x' % (a, idx))
        for a in IDX_BYTES:
            emu.cmd('pokeb %x %x' % (a, idx))
        time.sleep(1.0)
        emu.press('A')
        wait_idx(0x3C)
        time.sleep(1.5)
        for attempt in range(6):
            emu.press('A')
            t0 = time.time()
            while time.time() - t0 < 8 and (not emu.state() or emu.state()[1] not in race):
                time.sleep(0.2)
            if emu.state() and emu.state()[1] in race:
                break
        if emu.state()[1] not in race:
            raise RuntimeError('race screen not reached (%r)' % (emu.state(),))
        f0 = emu.state()[0]
        info = {'idx': idx, 'name': name, 'mode': 'BATTLE' if battle else 'RACE', 'race_start_frame': f0,
                'input': 'A held from the race screen; DL/DR alternated every 1.5 s', 'dumps': {}}
        steer = (0, emu.RAW['DL'], 0, emu.RAW['DR'])
        t_prev, k = 0.0, 0
        for t in times:
            while t_prev < t:
                emu.set_buttons(emu.RAW['A'] | steer[k % 4])
                emu.wait_frames(90)
                t_prev += 1.5
                k += 1
            emu.set_buttons(emu.RAW['A'])
            fn = '%s_t%02d' % (name, t)
            emu.shot('%s/%s.png' % (DRIVE, fn))
            emu.dump('%s/%s.bin' % (DRIVE, fn))
            info['dumps'][fn] = emu.state()[0] - f0
        emu.set_buttons(0)
        json.dump(info, open('%s/%s.json' % (DRIVE, name), 'w'), indent=1)
        print('captured', info)
    finally:
        emu.quit(p)


def capture_cars():
    p = emu.start()
    try:
        emu.cmd('load ' + TRACKSEL)
        wait_idx(0x15)
        time.sleep(1.0)
        for a in IDX_WORDS:
            emu.cmd('poke %x 0' % a)
        for a in IDX_BYTES:
            emu.cmd('pokeb %x 0' % a)
        emu.press('A')
        wait_idx(0x3C)
        time.sleep(3.0)
        emu.cmd('save /tmp/m64-content/states/carsel.st')
        print('saved carsel state')
    finally:
        emu.quit(p)


if __name__ == '__main__':
    if sys.argv[1] == 'track':
        secs = 8.0
        if '--secs' in sys.argv:
            secs = float(sys.argv[sys.argv.index('--secs') + 1])
        capture_track(int(sys.argv[2]), sys.argv[3], rice='--rice' in sys.argv, secs=secs)
    elif sys.argv[1] == 'cars':
        capture_cars()
    elif sys.argv[1] == 'battle':
        secs = float(sys.argv[sys.argv.index('--secs') + 1]) if '--secs' in sys.argv else 8.0
        capture_battle_mode(int(sys.argv[2]), sys.argv[3], secs=secs, rice='--rice' in sys.argv)
    elif sys.argv[1] == 'drive':           # drive <idx> <name> [--battle]
        capture_drive(int(sys.argv[2]), sys.argv[3], battle='--battle' in sys.argv)
    elif sys.argv[1] == 'car':
        capture_car(int(sys.argv[2]))
