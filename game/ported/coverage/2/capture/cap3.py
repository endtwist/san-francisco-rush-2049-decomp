#!/usr/bin/env python3
"""coverage-2 capture part 3: results/lap paths, battle, stunt, ghost, 2P, attract."""
import sys, time
sys.path.insert(0, '/tmp/m64-cov2')
import nav
from cap2 import st, wait_idx, hold, dump, IDX_WORDS, IDX_BYTES
D = '/tmp/m64-cov2'
CAR0 = 0x8014A250

def poke(a, hexs): nav.cmd('poke %x %s' % (a, hexs))
def shot(n): 
    try: nav.shot('%s/shots/%s.png' % (D, n))
    except Exception: pass

def start_race(idx):
    nav.cmd('load %s/states/states_tracksel.st' % D)
    wait_idx(0x15); time.sleep(1.0)
    for a in IDX_WORDS: poke(a, '%08x' % idx)
    for a in IDX_BYTES: poke(a, '%02x' % idx)
    time.sleep(0.5); nav.press(0x80); wait_idx(0x3C, 20); time.sleep(1.5)
    for k in range(6):
        nav.press(0x80)
        if wait_idx(0x66, 8): break
    time.sleep(2.0)

def results(idx, laps, tag):
    start_race(idx)
    poke(0x80152734, '%04x' % laps)        # laps to win
    poke(CAR0 + 0x7DC, '01')               # lap counting armed
    poke(CAR0 + 0x7E4, '0000')             # next checkpoint = finish line (T1 finish = 0)
    dump(tag + '_armed')
    hold(0x80)
    for i in range(10):
        time.sleep(2.0); dump('%s_run%d' % (tag, i))
        if i in (2, 5, 9): shot('%s_run%d' % (tag, i))
    hold(0)
    for i in range(3):
        nav.press(0x80); time.sleep(2.5); dump('%s_after%d' % (tag, i)); shot('%s_after%d' % (tag, i))

def battle():
    nav.cmd('load %s/states/m64-battle_battle_start.st' % D); time.sleep(2)
    dump('bt_start')
    nav.setbtn({0: 0x80, 1: 0x80}); time.sleep(3); dump('bt_drive')
    nav.setbtn({0: 0x00500080, 1: 0x00B000A0}); time.sleep(3); dump('bt_fire')
    nav.setbtn({0: 0x000000A0, 1: 0x00000080}); time.sleep(4); dump('bt_fire2'); shot('bt_fire2')
    nav.setbtn({0: 0x2080, 1: 0x1080}); time.sleep(3); dump('bt_trig')
    nav.setbtn({}); nav.press(0x10); time.sleep(1.2); dump('bt_pause'); shot('bt_pause'); nav.press(0x10)

def stunt(st_name, tag):
    nav.cmd('load %s/states/%s' % (D, st_name)); time.sleep(1.5)
    shot(tag + '_0')
    for k in range(6):
        nav.press(0x80)
        if wait_idx(0x66, 8): break
    time.sleep(2); dump(tag + '_load')
    hold(0x80); time.sleep(4); dump(tag + '_go')
    hold(0x00600080); time.sleep(3); dump(tag + '_turn')
    hold(0x1080); time.sleep(3); dump(tag + '_r')       # gas + R (stunt/wings)
    hold(0x0480); time.sleep(3); dump(tag + '_cdown')
    hold(0x80); time.sleep(6); dump(tag + '_late'); shot(tag + '_late')
    hold(0)

def two_player():
    nav.cmd('load %s/states/m64-battle_modesel_2p.st' % D); time.sleep(1.5)
    for k in range(14):
        s = st()
        if s and s[1] == 0x66: break
        nav.setbtn({0: 0x80, 1: 0x80}); time.sleep(0.3); nav.setbtn({}); time.sleep(1.5)
    shot('mp_0'); time.sleep(3); dump('mp_load')
    nav.setbtn({0: 0x80, 1: 0x80}); time.sleep(5); dump('mp_go')
    nav.setbtn({0: 0x00500080, 1: 0x00B00080}); time.sleep(4); dump('mp_steer'); shot('mp_steer')
    nav.setbtn({}); nav.press(0x10, 1); time.sleep(1.2); dump('mp_pause2'); nav.press(0x10, 1)

def attract():
    nav.cmd('reset'); nav.setbtn({})
    for t in (20, 40, 60, 80, 100):
        time.sleep(20); dump('at_%d' % t); shot('at_%d' % t)

if __name__ == '__main__':
    for what in sys.argv[1:]:
        try:
            if what == 'results1': results(0, 1, 'rs1')
            elif what == 'results2': results(2, 2, 'rs2')
            elif what == 'battle': battle()
            elif what == 'stunt': stunt('m64-modes_st_stunt_start.st', 'su')
            elif what == 'ghost': stunt('m64-modes_st_ghost_start.st', 'gh')
            elif what == '2p': two_player()
            elif what == 'attract': attract()
            print('ok', what, st(), flush=True)
        except Exception as e:
            print('fail', what, e, flush=True)
