#!/usr/bin/env python3
"""coverage-2 capture: per track idx, race dumps at several moments/inputs."""
import sys, time, os
sys.path.insert(0, '/tmp/m64-cov2')
import nav
D = '/tmp/m64-cov2'
IDX_WORDS = (0x803BA84C, 0x803BAC78, 0x803BAC90)
IDX_BYTES = (0x8013A074, 0x801427A0, 0x8014978C)

def st():
    s = nav.state()
    try:
        p = s.split(); return int(p[1]), int(p[5], 16), int(p[7])
    except Exception: return None

def wait_idx(want, timeout=60):
    t0 = time.time()
    while time.time() - t0 < timeout:
        s = st()
        if s and s[1] == want: return True
        time.sleep(0.2)
    return False

def hold(v): nav.setbtn({0: v})
def dump(name): nav.cmd('dump %s/dumps/%s.bin' % (D, name))

def race(idx, tag, mirror_backward=False):
    nav.cmd('load %s/states/states_tracksel.st' % D)
    wait_idx(0x15); time.sleep(1.0)
    for a in IDX_WORDS: nav.cmd('poke %x %08x' % (a, idx))
    for a in IDX_BYTES: nav.cmd('poke %x %02x' % (a, idx))
    if mirror_backward:      # third row (BACKWARD / MIRROR): down, down, right
        nav.press(0x04); nav.press(0x04); nav.press(0x01); nav.press(0x01)
    time.sleep(0.8); nav.shot('%s/shots/%s_label.png' % (D, tag))
    nav.press(0x80); wait_idx(0x3C, 20); time.sleep(1.5)
    for k in range(6):
        nav.press(0x80)
        if wait_idx(0x66, 8): break
    time.sleep(0.5); dump(tag + '_load')
    time.sleep(3.5); dump(tag + '_grid')
    hold(0x80); time.sleep(5); dump(tag + '_go')
    hold(0x00400080); time.sleep(3); dump(tag + '_steer')
    hold(0x00C00080); time.sleep(4); dump(tag + '_steer2')
    hold(0x2080); time.sleep(3); dump(tag + '_ltrig')      # gas + L
    hold(0x0040); time.sleep(3); dump(tag + '_brake')
    hold(0); nav.press(0x10); time.sleep(1.2); dump(tag + '_pause')
    nav.press(0x04); nav.press(0x04); nav.press(0x04); time.sleep(0.5); dump(tag + '_pausemenu')
    nav.press(0x80); time.sleep(1.2); dump(tag + '_pausesub'); nav.shot('%s/shots/%s_pausesub.png' % (D, tag))
    nav.press(0x40); time.sleep(0.8); nav.press(0x40); time.sleep(0.8); nav.press(0x10); time.sleep(1)
    hold(0x0880); time.sleep(8); dump(tag + '_late')     # gas + C-up (view change)
    nav.shot('%s/shots/%s_late.png' % (D, tag))
    hold(0)

if __name__ == '__main__':
    for spec in sys.argv[1:]:
        idx, tag = spec.split(':')[:2]
        mb = spec.endswith(':mb')
        try:
            race(int(idx), tag, mb)
            print('ok', tag, st(), flush=True)
        except Exception as e:
            print('fail', tag, e, flush=True)
