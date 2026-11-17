#!/usr/bin/env python3
"""Race-resident RDRAM dumps + same-frame emulator screenshots for the stunt
arenas and the obstacle course, using the private emulator copy
in /tmp/m64-stunt (emu/build.sh).

Route (references/tracks-and-roads.md selection variables): savestate at SELECT TRACK (screen idx
0x15), poke the track index into its six mirrors, A -> SELECT CAR (0x3C),
A -> race (0x66). Indices confirmed from the on-screen label after each poke
(validation/labels.png): 14 STUNT 1, 15 STUNT 2, 16 STUNT 3, 17 STUNT 4,
18 OBSTACLE (19/20 show TRACK1/TRACK2 again).

Each snap writes <name>_<tag>.png and <name>_<tag>.bin from the SAME frame
callback (emu.snap), so a render with the game's own matrices from that dump
can be pixel-diffed against that screenshot.

usage: capture.py <idx> <name> [--rice] [--snaps 2,4,8] [--drive SECS [--straight]] [--mode 4]
"""
import sys, os, time, json
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'lib'))
import emu

CTL = emu.CTL
OUT = os.environ.get('STUNT_DUMPS', CTL + '/dumps')
SHOTS = os.environ.get('STUNT_SHOTS', CTL + '/shots')
TRACKSEL = CTL + '/states/tracksel.st'
IDX_WORDS = (0x803BA84C, 0x803BAC78, 0x803BAC90)
IDX_BYTES = (0x8013A074, 0x801427A0, 0x8014978C)
RACE_IDS = (0x66, 0x17, 0x23)   # race screen ids: single race, battle, stunt mode (seen here)


def wait_idx(want, timeout=60):
    want = want if isinstance(want, tuple) else (want,)
    t0 = time.time()
    while time.time() - t0 < timeout:
        s = emu.state()
        if s and s[1] in want:
            return s
        time.sleep(0.2)
    raise RuntimeError('screen idx %s not reached (now %r)' % (want, emu.state()))


def capture(idx, name, rice=False, snaps=(2.0, 4.0, 8.0), drive=0, mode=None, straight=False):
    os.makedirs(OUT, exist_ok=True)
    os.makedirs(SHOTS, exist_ok=True)
    p = emu.start(gfx='rice' if rice else 'glide', cfg=CTL + '/cfg_rice' if rice else None)
    info = {'idx': idx, 'name': name, 'gfx': 'rice' if rice else 'glide', 'snaps': []}
    try:
        emu.cmd('load ' + TRACKSEL)
        wait_idx(0x15)
        time.sleep(1.0)
        if mode is not None:
            # STUNT 2-4 hang the game when started from SINGLE RACE (the
            # emulator stops advancing frames after A on SELECT CAR), like
            # BATTLE 7/8 in references/tracks-and-roads.md. Enter the real mode instead: SELECT MODE
            # activity row byte 0x803B4679 + 7*progress(=1) + item -> 1,
            # selection 0x803B469C = item (4 = STUNT, validation/modes.png).
            for attempt in range(4):      # the B press is sometimes eaten too
                emu.press('B')
                try:
                    wait_idx(0x03, timeout=6)
                    break
                except RuntimeError:
                    if attempt == 3:
                        raise
            time.sleep(1.0)
            emu.cmd('pokeb %x 1' % (0x803B4679 + 7 + mode))
            emu.cmd('poke 803b469c %x' % mode)
            time.sleep(1.0)
            emu.press('A')
            t0 = time.time()
            while time.time() - t0 < 20 and (not emu.state() or emu.state()[1] == 0x03):
                time.sleep(0.2)
            time.sleep(1.5)
            info['mode_track_screen'] = emu.state()[1]
        for a in IDX_WORDS:
            emu.cmd('poke %x %x' % (a, idx))
        for a in IDX_BYTES:
            emu.cmd('pokeb %x %x' % (a, idx))
        time.sleep(1.2)
        emu.shot('%s/%s_label.png' % (SHOTS, name))
        emu.press('A')
        if mode is None:
            wait_idx(0x3C)
        else:   # record whatever screen the mode's track select leads to
            t0 = time.time()
            while time.time() - t0 < 20 and emu.state()[1] == info['mode_track_screen']:
                time.sleep(0.2)
            info['mode_car_screen'] = emu.state()[1]
        time.sleep(1.5)
        for attempt in range(6):          # the A on SELECT CAR is sometimes eaten
            emu.press('A')
            try:
                wait_idx(RACE_IDS, timeout=8 if attempt < 5 else 120)
                break
            except RuntimeError:
                s = emu.state()
                if s and s[1] != info.get('mode_car_screen', 0x3C):
                    wait_idx(RACE_IDS, timeout=120)
                    break
        f0 = emu.state()[0]
        info['race_screen'] = emu.state()[1]
        info['race_start_frame'] = f0
        for t in snaps:
            emu.wait_frames(int(t * 60) - (emu.state()[0] - f0))
            tag = 't%02d' % int(t)
            emu.snap('%s/%s_%s.png' % (SHOTS, name, tag), '%s/%s_%s.bin' % (OUT, name, tag))
            info['snaps'].append({'tag': tag, 'frame_after_start': emu.state()[0] - f0})
        if drive:
            # Rice coverage run: hold A (gas) and sweep left/right so the camera
            # sees more of the arena (more textures get dumped).
            t0 = time.time()
            k = 0
            while time.time() - t0 < drive:
                steer = 0 if straight else (emu.RAW['DL'], 0, emu.RAW['DR'], 0)[k % 4]
                emu.set_buttons(emu.RAW['A'] | steer)
                time.sleep(1.5)
                k += 1
            emu.set_buttons(0)
            info['drive_secs'] = drive
            info['drive_straight'] = straight
        json.dump(info, open('%s/%s.json' % (OUT, name), 'w'), indent=1)
        print('captured', info)
    finally:
        emu.quit(p)


if __name__ == '__main__':
    a = sys.argv
    snaps = tuple(float(x) for x in a[a.index('--snaps') + 1].split(',')) if '--snaps' in a else (2.0, 4.0, 8.0)
    drive = float(a[a.index('--drive') + 1]) if '--drive' in a else 0
    mode = int(a[a.index('--mode') + 1]) if '--mode' in a else None
    capture(int(a[1]), a[2], rice='--rice' in a, snaps=snaps, drive=drive, mode=mode, straight='--straight' in a)
