#!/usr/bin/env python3
"""Private navigator for /tmp/m64-cov2 (battle-mode RDRAM capture)."""
import subprocess, time, os, sys, struct, zlib
D = "/tmp/m64-cov2"
ROM = "/Users/joshuagross/Source/rush-2149-rebuild/San Francisco Rush 2049 (USA).z64"
BTN = D + "/buttons.txt"; CMD = D + "/cmd"; STATE = D + "/play/state"

def setbtn(vals):
    with open(BTN, "w") as f:
        for p in range(4): f.write("%d 0x%08x\n" % (p, vals.get(p, 0)))

def press(h, port=0, dur=0.35, after=0.6):
    setbtn({port: h}); time.sleep(dur); setbtn({}); time.sleep(after)

def cmd(s):
    while os.path.exists(CMD): time.sleep(0.05)
    open(CMD, "w").write(s + "\n")
    t0 = time.time()
    while os.path.exists(CMD) and time.time() - t0 < 10: time.sleep(0.05)

def raw2png(rawpath, pngpath):
    d = open(rawpath, 'rb').read()
    w, h = 640, 480
    rows = []
    for y in range(h):
        sy = h - 1 - y
        rows.append(b'\x00' + d[sy*w*3:(sy+1)*w*3])
    def chunk(t, dd):
        c = t + dd
        return struct.pack('>I', len(dd)) + c + struct.pack('>I', zlib.crc32(c) & 0xffffffff)
    open(pngpath, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(b''.join(rows))) + chunk(b'IEND', b''))

def shot(png):
    raw = D + "/play/shot.raw"
    if os.path.exists(raw): os.remove(raw)
    cmd("shot " + raw)
    t0 = time.time()
    while not os.path.exists(raw) and time.time() - t0 < 5: time.sleep(0.05)
    time.sleep(0.3)
    raw2png(raw, png)

def state():
    try: return open(STATE).read().strip()
    except Exception: return None

if __name__ == "__main__":
    a = sys.argv[1:]
    if a[0] == "start":
        setbtn({})
        for f in (CMD,):
            if os.path.exists(f): os.remove(f)
        log = open(D + "/emu.log", "w")
        p = subprocess.Popen([D + "/m64cov", ROM, D], stdout=log, stderr=log, start_new_session=True)
        open(D + "/pid", "w").write(str(p.pid)); print("pid", p.pid)
    elif a[0] == "press":
        press(int(a[1], 16), int(a[2]) if len(a) > 2 else 0, float(a[3]) if len(a) > 3 else 0.35)
    elif a[0] == "hold":
        vals = {}
        for i in range(1, len(a), 2): vals[int(a[i])] = int(a[i+1], 16)
        setbtn(vals)
    elif a[0] == "shot": shot(a[1])
    elif a[0] in ("save", "load", "dump", "quit", "poke"): cmd(" ".join(a))
    elif a[0] == "dumpn": cmd(" ".join(a))
    elif a[0] == "state": print(state())
    elif a[0] == "wait": time.sleep(float(a[1]))
