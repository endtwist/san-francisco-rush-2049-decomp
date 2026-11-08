"""Driver for the census agent's private emulator (/tmp/m64-census, built by emu/build.sh).
Same control protocol as tools/content/emu.py (cmd file, buttons.txt, state file), plus the
PI-DMA log: every cartridge->RDRAM DMA is a line 'D <cart> <dram> <len>' in $M64_PILOG,
interleaved with 'F <frame> <screenidx>' and 'M <frame> <text>' marker lines."""
import os, subprocess, time
CTL = '/tmp/m64-census'
ROM = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'San Francisco Rush 2049 (USA).z64')
RAW = {'DR': 0x01, 'DL': 0x02, 'DD': 0x04, 'DU': 0x08, 'START': 0x10,
       'Z': 0x20, 'B': 0x40, 'A': 0x80, 'R': 0x1000, 'L': 0x2000}

def _write(path, text):
    tmp = path + '.tmp'
    open(tmp, 'w').write(text); os.replace(tmp, path)

def set_buttons(v): _write(os.path.join(CTL, 'buttons.txt'), '0 0x%08x\n' % v)

def press(name, dur=0.25, after=0.6):
    set_buttons(RAW[name]); time.sleep(dur); set_buttons(0); time.sleep(after)

def cmd(line):
    p = os.path.join(CTL, 'cmd')
    for _ in range(200):
        if not os.path.exists(p): break
        time.sleep(0.05)
    _write(p, line + '\n')
    for _ in range(600):
        if not os.path.exists(p): return True
        time.sleep(0.05)
    raise RuntimeError('emulator did not consume cmd: ' + line)

def state():
    try:
        parts = open(os.path.join(CTL, 'state')).read().split()
        return int(parts[1]), int(parts[3], 16)
    except Exception:
        return None

def wait_frames(n):
    s = state(); f0 = s[0] if s else 0
    while True:
        s = state()
        if s and s[0] >= f0 + n: return s
        time.sleep(0.1)

def wait_idx(want, timeout=90):
    want = want if isinstance(want, (tuple, set)) else (want,)
    t0 = time.time()
    while time.time() - t0 < timeout:
        s = state()
        if s and s[1] in want: return s
        time.sleep(0.2)
    raise RuntimeError('screen idx %r not reached (now %r)' % (want, state()))

def start(log, fast=True, cfg=None):
    env = dict(os.environ)
    if cfg: env['M64C_CFG'] = cfg
    env['HOME'] = os.path.join(CTL, 'home'); env['M64_PILOG'] = log; env['SDL_AUDIODRIVER'] = 'dummy'
    if fast: env['M64C_FAST'] = '1'
    set_buttons(0)
    for f in ('cmd', 'state'):
        try: os.remove(os.path.join(CTL, f))
        except FileNotFoundError: pass
    lf = open(log + '.stderr', 'w')
    p = subprocess.Popen([os.path.join(CTL, 'm64census'), os.path.abspath(ROM)], stdout=lf, stderr=lf, env=env, cwd=CTL)
    for _ in range(300):
        if state(): break
        time.sleep(0.1)
    return p

def quit(p):
    try: cmd('quit')
    except RuntimeError: pass
    try: p.wait(timeout=15)
    except subprocess.TimeoutExpired: p.kill()

def mark(text): cmd('mark ' + text)

def shot(png_path):
    """640x480 screenshot via M64CMD_READ_SCREEN (raw bottom-up RGB) -> PNG."""
    import struct, zlib
    raw = png_path + '.raw'
    cmd('shot ' + raw); time.sleep(0.3)
    d = open(raw, 'rb').read()[:640 * 480 * 3]; os.remove(raw)
    rows = [b'\x00' + d[y * 1920:(y + 1) * 1920] for y in range(479, -1, -1)]
    def chunk(t, dd):
        return struct.pack('>I', len(dd)) + t + dd + struct.pack('>I', zlib.crc32(t + dd) & 0xffffffff)
    open(png_path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 640, 480, 8, 2, 0, 0, 0)) +
                               chunk(b'IDAT', zlib.compress(b''.join(rows))) + chunk(b'IEND', b''))
