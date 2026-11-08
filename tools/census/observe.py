#!/usr/bin/env python3
"""Drive the census emulator through the shipped game's load paths and log every PI DMA.

usage: observe.py <scenario> [args]   (logs -> /tmp/m64-census/logs/<scenario>[_arg].log)
  boot [frames]          cold boot, title, attract-mode demo cycle
  level <idx> [mode]     race on level idx (0-5 TRACK1-6, 6-13 BATTLE1-8, 14-17 STUNT1-4, 18 OBSTACLE)
                         mode = race (SINGLE RACE route) | battle | stunt | obstacle
  car <c>                player car c (0..12) on TRACK 1
  backward <idx>         race on track idx with the BACKWARD option flag poked (0x80152570)
Navigation recipe = tools/content/capture.py (docs/050): savestate at SELECT TRACK, the 6 mirrored
track-index variables, car index variables, SELECT MODE activity/selection bytes."""
import os, sys, time, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cemu

LOGS = '/tmp/m64-census/logs'
TRACKSEL = '/tmp/m64-census/states/tracksel.st'
IDX_WORDS = (0x803BA84C, 0x803BAC78, 0x803BAC90)
IDX_BYTES = (0x8013A074, 0x801427A0, 0x8014978C)
CAR_BYTES = (0x8013A075, 0x803B9FD0); CAR_HALFS = (0x803BA018,)
RACE_IDX = (0x66, 0x17, 0x23)   # race, battle race, stunt race screen ids

def poke_track(idx):
    # bytes first: poking the ovl1 word 0x803BAC90 before the bytes stops the emulator for idx 4
    # (observed twice, frame ~291); byte-first order works for every index.
    for a in IDX_BYTES: cemu.cmd('pokeb %x %x' % (a, idx))
    for a in IDX_WORDS:
        if a in [int(x, 16) for x in os.environ.get('CENSUS_SKIPWORD', '').split(',') if x]: continue
        cemu.cmd('poke %x %x' % (a, idx))

def to_race(timeout=120):
    for attempt in range(8):
        cemu.press('A')
        t0 = time.time()
        while time.time() - t0 < 8:
            s = cemu.state()
            if s and s[1] in RACE_IDX: return s
            time.sleep(0.2)
    return cemu.wait_idx(RACE_IDX, timeout)

def mode_select(item):
    """From SELECT TRACK: back to SELECT MODE, unlock + select activity item, A."""
    cemu.press('B'); cemu.wait_idx(0x03); time.sleep(1.0)
    cemu.cmd('pokeb %x 1' % (0x803B4679 + 7 * 1 + item))
    cemu.cmd('poke 803b469c %x' % item); time.sleep(1.0)
    cemu.press('A'); time.sleep(2.0)

REQ = 0x80156D38   # 64 x 20-byte resource request records (+6 id, +0xC dest; dest != 0 = in use)

def snapshot_requests(name):
    """Dump RDRAM, record the resident resource ids from the loader's request table, delete the dump."""
    import struct
    tmp = os.path.join(LOGS, name + '.rdram.tmp')
    cemu.cmd('dump ' + tmp); time.sleep(1.0)
    raw = open(tmp, 'rb').read(); os.remove(tmp)
    n = len(raw) // 4
    be = struct.pack('>%dI' % n, *struct.unpack('<%dI' % n, raw))   # mupen stores host-LE words
    assert be[0x400:0x404] == bytes.fromhex('3C088003'), 'dump byte order'
    ids = []
    for k in range(64):
        o = (REQ & 0x7FFFFF) + 20 * k
        if struct.unpack_from('>I', be, o + 0xC)[0]: ids.append(be[o + 6])
    cemu.mark('resident %s' % ','.join(map(str, sorted(ids))))
    return ids

def run(name, body, cfg=None):
    log = os.path.join(LOGS, name + '.log')
    if os.path.exists(log): os.remove(log)
    p = cemu.start(log, cfg=cfg)
    ok = True
    try:
        body()
    except Exception as e:
        ok = False; print('FAILED', name, e)
        try: cemu.mark('FAILED %s' % e)
        except Exception: pass
    finally:
        cemu.quit(p)
    print(name, 'ok' if ok else 'failed', log)
    return ok

def scen_boot(frames=7000):
    def body():
        cemu.mark('boot'); cemu.wait_frames(frames); snapshot_requests('boot'); cemu.mark('end')
    return run('boot', body)

def scen_boot4mb(frames=9000):
    """Cold boot with the Expansion Pak disabled (DisableExtraMem, 4 MB RDRAM): attract demos."""
    def body():
        cemu.mark('boot 4MB'); cemu.wait_frames(frames); cemu.mark('end')
    return run('boot4mb', body, cfg='/tmp/m64-census/cfg4mb')

def scen_level(idx, mode='race', secs=6):
    def body():
        cemu.cmd('load ' + TRACKSEL); cemu.wait_idx(0x15); time.sleep(1.0)
        if mode == 'battle': mode_select(6); cemu.wait_idx(0x14)
        elif mode == 'stunt': mode_select(4)
        elif mode == 'obstacle': mode_select(5)
        s = cemu.state(); cemu.mark('screen %x' % s[1])
        if mode == 'late':          # select TRACK1, then set the game-side track bytes at SELECT CAR
            cemu.press('A'); cemu.wait_idx(0x3C); time.sleep(1.0)
            for a in IDX_BYTES: cemu.cmd('pokeb %x %x' % (a, idx))
        elif mode == 'nav':           # move the SELECT TRACK cursor with the d-pad instead of poking
            for _ in range(idx): cemu.press('DR', after=0.8)
        else:
            poke_track(idx)
        time.sleep(1.0)
        cemu.mark('level %d mode %s' % (idx, mode))
        cemu.press('A')
        time.sleep(2.0)
        s = to_race()
        cemu.mark('race screen %x' % s[1])
        cemu.wait_frames(secs * 60)
        os.makedirs('/tmp/m64-census/shots', exist_ok=True)
        cemu.shot('/tmp/m64-census/shots/level%02d_%s.png' % (idx, mode))
        snapshot_requests('level%02d_%s' % (idx, mode)); cemu.mark('end')
    return run('level%02d_%s' % (idx, mode), body)

def scen_car(c, secs=4):
    def body():
        cemu.cmd('load ' + TRACKSEL); cemu.wait_idx(0x15); time.sleep(1.0)
        poke_track(0); cemu.press('A'); cemu.wait_idx(0x3C); time.sleep(1.5)
        for a in CAR_BYTES: cemu.cmd('pokeb %x %x' % (a, c))
        for a in CAR_HALFS: cemu.cmd('pokeh %x %x' % (a, c))
        time.sleep(1.5); cemu.mark('car %d' % c)
        s = to_race(); cemu.mark('race screen %x' % s[1])
        cemu.wait_frames(secs * 60); snapshot_requests('car%02d' % c); cemu.mark('end')
    return run('car%02d' % c, body)

def scen_backward(idx, secs=5):
    def body():
        cemu.cmd('load ' + TRACKSEL); cemu.wait_idx(0x15); time.sleep(1.0)
        poke_track(idx); time.sleep(0.5)
        cemu.cmd('pokeb 80152570 1'); cemu.mark('backward level %d' % idx)
        cemu.press('A'); cemu.wait_idx(0x3C); time.sleep(1.0)
        cemu.cmd('pokeb 80152570 1')
        # the menu rewrites the option byte while leaving SELECT CAR: keep re-poking it each frame
        # through the screen change until the race screen is up (the load happens in between)
        cemu.set_buttons(cemu.RAW['A'])
        t0 = time.time(); s = None
        while time.time() - t0 < 40:
            cemu.cmd('pokeb 80152570 1')
            s = cemu.state()
            if time.time() - t0 > 0.3: cemu.set_buttons(0)
            if s and s[1] in RACE_IDX: break
        cemu.set_buttons(0)
        s = to_race(); cemu.mark('race screen %x' % s[1])
        cemu.wait_frames(secs * 60); snapshot_requests('backward%02d' % idx); cemu.mark('end')
    return run('backward%02d' % idx, body)

def scen_lang(k, secs=3):
    """Language setting 0x8013FEC8 (s16; settings byte 0x80146118) poked at SELECT TRACK, then a race:
    0x800A510C swaps the string table (0x800A501C: request record +6 = new language id)."""
    def body():
        cemu.cmd('load ' + TRACKSEL); cemu.wait_idx(0x15); time.sleep(1.0)
        cemu.cmd('pokeh 8013fec8 %x' % k); cemu.cmd('pokeb 80146118 %x' % k); cemu.mark('language %d' % k)
        poke_track(0); cemu.press('A'); time.sleep(2.0)
        s = to_race(); cemu.mark('race screen %x' % s[1])
        cemu.wait_frames(secs * 60)
        os.makedirs('/tmp/m64-census/shots', exist_ok=True)
        cemu.shot('/tmp/m64-census/shots/lang%d.png' % k)
        snapshot_requests('lang%d' % k); cemu.mark('end')
    return run('lang%d' % k, body)

if __name__ == '__main__':
    os.makedirs(LOGS, exist_ok=True)
    a = sys.argv[1:]
    if a[0] == 'boot': scen_boot(int(a[1]) if len(a) > 1 else 7000)
    elif a[0] == 'boot4mb': scen_boot4mb(int(a[1]) if len(a) > 1 else 9000)
    elif a[0] == 'level': scen_level(int(a[1]), a[2] if len(a) > 2 else 'race')
    elif a[0] == 'lang': scen_lang(int(a[1]))
    elif a[0] == 'car': scen_car(int(a[1]))
    elif a[0] == 'backward': scen_backward(int(a[1]))
