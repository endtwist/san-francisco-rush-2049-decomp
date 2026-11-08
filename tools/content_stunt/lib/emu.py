#!/usr/bin/env python3
"""Thin driver for the content agent's private headless mupen64plus copy.

The emulator binary (m64c, built by tools/content/emu/build.sh from emu/m64c.c, a copy of
/tmp/m64ctl/m64play.c with the control dir moved) polls CTL/cmd at each frame
boundary and writes CTL/state ("frame N idx XXXXXXXX", screen index read from
0x801613AC) every 10 frames. Input comes from CTL/buttons.txt via the copied
m64fakeinput plugin.

RDRAM dumps written by `dump` are WORD-SWAPPED (mupen stores RDRAM as host
little-endian words); rdram.load_rdram() de-swaps them.
"""
import os, struct, subprocess, time, zlib

CTL = os.environ.get('M64C_CTL', '/tmp/m64-stunt')
ROM = '/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64'

BTN = {'A': 0x8000, 'B': 0x4000, 'Z': 0x2000, 'START': 0x1000,
       'DU': 0x0800, 'DD': 0x0400, 'DL': 0x0200, 'DR': 0x0100,
       'R': 0x0010, 'L': 0x0020}
# NOTE: m64fakeinput passes the low 16 bits straight into BUTTONS.Value, whose
# bitfield order on a little-endian host is R_DPAD=bit0 ... A=bit7, START=bit4
# (that is why the legacy scripts press 0x10=START, 0x80=A, 0x01=RIGHT).
RAW = {'DR': 0x01, 'DL': 0x02, 'DD': 0x04, 'DU': 0x08, 'START': 0x10,
       'Z': 0x20, 'B': 0x40, 'A': 0x80, 'R': 0x1000, 'L': 0x2000}


def _write(path, text):
    tmp = path + '.tmp'
    with open(tmp, 'w') as f:
        f.write(text)
    os.replace(tmp, path)


def set_buttons(v):
    _write(os.path.join(CTL, 'buttons.txt'), '0 0x%08x\n' % v)


def press(name, dur=0.25, after=0.6):
    set_buttons(RAW[name])
    time.sleep(dur)
    set_buttons(0)
    time.sleep(after)


def cmd(line):
    p = os.path.join(CTL, 'cmd')
    # wait until previous cmd consumed
    for _ in range(200):
        if not os.path.exists(p):
            break
        time.sleep(0.05)
    _write(p, line + '\n')
    for _ in range(400):
        if not os.path.exists(p):
            return True
        time.sleep(0.05)
    raise RuntimeError('emulator did not consume cmd: ' + line)


def state():
    try:
        parts = open(os.path.join(CTL, 'state')).read().split()
        return int(parts[1]), int(parts[3], 16)
    except Exception:
        return None


def wait_frames(n):
    s = state()
    f0 = s[0] if s else 0
    while True:
        s = state()
        if s and s[0] >= f0 + n:
            return s
        time.sleep(0.1)


def start(gfx='glide', cfg=None, fast=False, log='run.log'):
    env = dict(os.environ)
    env['HOME'] = os.path.join(CTL, 'home')      # keeps Rice texture dumps private
    if gfx:
        env['M64C_GFX'] = gfx
    if cfg:
        env['M64C_CFG'] = cfg
    if fast:
        env['M64C_FAST'] = '1'
    set_buttons(0)
    for f in ('cmd', 'state'):
        try:
            os.remove(os.path.join(CTL, f))
        except FileNotFoundError:
            pass
    lf = open(os.path.join(CTL, log), 'w')
    p = subprocess.Popen([os.path.join(CTL, 'm64c'), ROM], stdout=lf, stderr=lf, env=env, cwd=CTL)
    for _ in range(300):
        if state():
            break
        time.sleep(0.1)
    return p


def quit(p):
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
    rows = []
    for y in range(479, -1, -1):           # bottom-up
        rows.append(b'\x00' + d[y * 1920:(y + 1) * 1920])

    def chunk(t, dd):
        c = t + dd
        return struct.pack('>I', len(dd)) + c + struct.pack('>I', zlib.crc32(c) & 0xffffffff)
    open(png_path, 'wb').write(b'\x89PNG\r\n\x1a\n' +
                               chunk(b'IHDR', struct.pack('>IIBBBBB', 640, 480, 8, 2, 0, 0, 0)) +
                               chunk(b'IDAT', zlib.compress(b''.join(rows))) + chunk(b'IEND', b''))


def shot(png_path):
    raw = png_path + '.raw'
    cmd('shot ' + raw)
    time.sleep(0.2)
    raw_to_png(raw, png_path)
    os.remove(raw)


def dump(path):
    cmd('dump ' + path)
    time.sleep(0.3)


def snap(png_path, dump_path):
    """Screenshot AND RDRAM dump executed in the SAME frame callback (both
    lines go into one cmd file; m64c's poll_cmd processes every line before
    returning), so the image and the dump belong to the same frame."""
    raw = png_path + '.raw'
    cmd('shot %s\ndump %s' % (raw, dump_path))
    time.sleep(0.3)
    raw_to_png(raw, png_path)
    os.remove(raw)
