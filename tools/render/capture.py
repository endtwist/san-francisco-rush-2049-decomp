#!/usr/bin/env python3
"""Paired emulator captures for the renderer lane.

Uses the private emulator copy built by tools/render/emu/build.sh
(/tmp/m64-render/m64r, one instance at a time). The "pair" command writes the
screen and the RDRAM in the SAME frame callback, so the screenshot and the
frame DLs in the dump belong to the same moment (tools/content captures take
them one or more frames apart).

  capture.py menu  [OUTDIR]   # title -> START -> main menu, + SELECT TRACK
  capture.py race[N] [OUTDIR] # TRACK N race (default 1), ~12 s after the race screen
  capture.py phase2 [OUTDIR]  # references/display-lists-and-textures.md phase 2: pause, battle, stunt, results pairs
                              # (savestates copied from the battle/modes/race lanes
                              # into /tmp/m64-render/states, archived in dumps/render/states)
Outputs OUTDIR/<name>.png + <name>.bin (word-swapped RDRAM, like every dump).
"""
import os, struct, subprocess, sys, time, zlib

CTL = '/tmp/m64-render'
ROM = '/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64'
RAW = {'DR': 0x01, 'DL': 0x02, 'DD': 0x04, 'DU': 0x08, 'START': 0x10, 'Z': 0x20, 'B': 0x40, 'A': 0x80}


def _write(path, text):
    tmp = path + '.tmp'
    with open(tmp, 'w') as f:
        f.write(text)
    os.replace(tmp, path)


def buttons(v):
    _write(os.path.join(CTL, 'buttons.txt'), '0 0x%08x\n' % v)


def press(name, dur=0.25, after=0.6):
    buttons(RAW[name]); time.sleep(dur); buttons(0); time.sleep(after)


def cmd(line, timeout=20):
    p = os.path.join(CTL, 'cmd')
    t0 = time.time()
    while os.path.exists(p) and time.time() - t0 < timeout:
        time.sleep(0.05)
    _write(p, line + '\n')
    while os.path.exists(p):
        if time.time() - t0 > timeout:
            raise RuntimeError('emulator did not consume: ' + line)
        time.sleep(0.05)


def state():
    try:
        w = open(os.path.join(CTL, 'state')).read().split()
        return int(w[1]), int(w[3], 16)
    except Exception:
        return None


def wait_idx(want, timeout=60):
    t0 = time.time()
    while time.time() - t0 < timeout:
        s = state()
        if s and s[1] == want:
            return s
        time.sleep(0.2)
    raise RuntimeError('screen idx 0x%x not reached (now %r)' % (want, state()))


def wait_frames(n):
    s = state(); f0 = s[0] if s else 0
    while True:
        s = state()
        if s and s[0] >= f0 + n:
            return s
        time.sleep(0.1)


def start():
    env = dict(os.environ, HOME=os.path.join(CTL, 'home'), M64C_GFX='glide', M64C_CFG=os.path.join(CTL, 'cfg'))
    buttons(0)
    for f in ('cmd', 'state'):
        try:
            os.remove(os.path.join(CTL, f))
        except FileNotFoundError:
            pass
    log = open(os.path.join(CTL, 'run.log'), 'w')
    p = subprocess.Popen([os.path.join(CTL, 'm64r'), ROM], stdout=log, stderr=log, env=env, cwd=CTL)
    for _ in range(300):
        if state():
            break
        time.sleep(0.1)
    return p


def stop(p):
    try:
        cmd('quit')
    except RuntimeError:
        pass
    try:
        p.wait(timeout=10)
    except subprocess.TimeoutExpired:
        p.kill()


def raw_to_png(raw_path, png_path):
    d = open(raw_path, 'rb').read()[:640 * 480 * 3]
    rows = [b'\x00' + d[y * 1920:(y + 1) * 1920] for y in range(479, -1, -1)]   # bottom-up

    def chunk(t, dd):
        c = t + dd
        return struct.pack('>I', len(dd)) + c + struct.pack('>I', zlib.crc32(c) & 0xffffffff)
    open(png_path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 640, 480, 8, 2, 0, 0, 0)) +
                               chunk(b'IDAT', zlib.compress(b''.join(rows))) + chunk(b'IEND', b''))


def pair(out, name):
    raw, binp = os.path.join(out, name + '.raw'), os.path.join(out, name + '.bin')
    cmd('pair %s %s' % (raw, binp))
    time.sleep(0.5)
    raw_to_png(raw, os.path.join(out, name + '.png'))
    os.remove(raw)
    print('captured', name, state())


def menu(out):
    p = start()
    try:
        wait_frames(60 * 8)
        pair(out, 'boot_8s')
        press('START'); time.sleep(2.0)
        pair(out, 'menu_after_start')
        press('START'); time.sleep(2.0)
        pair(out, 'menu_main')
        cmd('load ' + os.path.join(CTL, 'states', 'tracksel.st'))
        wait_idx(0x15); time.sleep(1.5)
        pair(out, 'menu_tracksel')
    finally:
        stop(p)


IDX_WORDS = (0x803BA84C, 0x803BAC78, 0x803BAC90)   # track selection
IDX_BYTES = (0x8013A074, 0x801427A0, 0x8014978C)


def race(out, track=0):
    p = start()
    try:
        cmd('load ' + os.path.join(CTL, 'states', 'tracksel.st'))
        wait_idx(0x15); time.sleep(1.0)
        if track:
            for a in IDX_WORDS:
                cmd('poke %x %x' % (a, track))
            for a in IDX_BYTES:
                cmd('pokeb %x %x' % (a, track))
            time.sleep(1.0)
        press('A')
        wait_idx(0x3C); time.sleep(1.5)
        for attempt in range(6):          # the A on SELECT CAR is sometimes eaten
            press('A')
            try:
                wait_idx(0x66, timeout=8 if attempt < 5 else 120)
                break
            except RuntimeError:
                pass
        wait_frames(60 * 8)
        buttons(RAW['A'])                 # hold gas so the car moves
        wait_frames(60 * 4)
        name = 'race_t%d' % (track + 1)
        pair(out, name + '_a')
        wait_frames(30)
        pair(out, name + '_b')
        buttons(0)
    finally:
        stop(p)


def from_state(st, settle=60 * 3):
    cmd('load ' + os.path.join(CTL, 'states', st))
    time.sleep(1.0)
    wait_frames(settle)


CAR0 = 0x80152744           # references/race-rules.md: car array pointer ... (cars are 0x808 B)


def phase2(out):
    """Pause / battle / stunt / results pairs (references/display-lists-and-textures.md 2)."""
    p = start()
    try:
        # battle arena, gas held
        from_state('battle_start.st', 60)
        buttons(RAW['A']); wait_frames(60 * 4)
        pair(out, 'battle_a')
        buttons(0)
        # stunt arena, gas held (airborne / stunt HUD)
        from_state('st_stunt_start.st', 60)
        buttons(RAW['A']); wait_frames(60 * 5)
        pair(out, 'stunt_a')
        buttons(0)
        # in-race pause menu
        from_state('race_state.st', 60)
        buttons(RAW['A']); wait_frames(60 * 2); buttons(0)
        press('START', 0.2, 1.5)
        pair(out, 'pause_a')
        press('DD', 0.15, 0.8)            # move the pause cursor (second pair, different item)
        pair(out, 'pause_b')
    finally:
        stop(p)


def results(out, timeout_s=240):
    """Race results screen. From the player_race state (Track 1, start grid)
    the ROM's own lap logic finishes the race: laps-to-win 1 and the player's
    lap counting armed (car+0x7DC, references/race-rules.md), gas held, so the first crossing
    of the finish checkpoint completes the race and the ROM runs its finish /
    results flow. (Handing car 0 to the AI driver, kind 1, hangs the game.)"""
    p = start()
    try:
        from_state('player_race.st', 30)
        cmd('pokeb %x %x' % (0x80152735, 1))           # laps to win (s16 at 0x80152734) = 1
        cmd('pokeb %x %x' % (0x8014A250 + 0x7DC, 1))   # player lap counting armed
        idx0 = state()[1]
        print('state', state())
        buttons(RAW['A'])
        t0 = time.time()
        while time.time() - t0 < timeout_s:
            s = state()
            if s and s[1] != idx0:
                break
            time.sleep(0.5)
        print('screen change at', state())
        wait_frames(60 * 4)
        buttons(0)
        pair(out, 'results_a')
        wait_frames(60 * 2)
        pair(out, 'results_b')
    finally:
        stop(p)


if __name__ == '__main__':
    what = sys.argv[1] if len(sys.argv) > 1 else 'menu'
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(CTL, 'pairs')
    os.makedirs(out, exist_ok=True)
    if what.startswith('race'):
        race(out, int(what[4:] or '1') - 1)
    elif what == 'phase2':
        phase2(out)
    elif what == 'results':
        results(out)
    else:
        menu(out)
