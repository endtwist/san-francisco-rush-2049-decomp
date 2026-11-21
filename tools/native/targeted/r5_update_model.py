"""Seeds for update_model (0x800E56F8): the comparisons of its mutation survivors, none of which the 22 sessions put at their boundary. The scenario builder takes
the fields the function tests (car and game record, game mode, game state, the net slot node chain, the slot kind, the grace times) and derives from them the callee log of
the call (crash_wreck_timer, check_if_finished_resurrecting, car_sound_reset + race_car_reset, update_resurrecting_car, sym or ai_drive + sym, race_car_snapshot,
car_sound_update, in the order of the function). Families:
  * the retire test: record state 1 with the speed exactly 5.0 and a selected car (no retire), below 5, at 0 and not selected; record state 0 and 2 (no retire); for
    an AI car (shift out of the AI list at the cursor, counters) and for a human car,
  * the reset test: clear 2 with the record state 0, -1, 1, 2; clear 1 and 3; the disable test: record state 2 and 3 with the car enabled, record state 1 and 0,
  * respawn exactly 0, -1 and 1 (the resurrecting branch against the selected branch),
  * the game mode 2 level test of a human car (no slot node, a node whose byte is non-negative, negative) and the other modes with the same node chain,
  * the collidable block: done_b 0 and 1, respawn 0 / -1, the elapsed time exactly 5.0 and a step below, the grace time of modes 5 and 6 exactly equal to the elapsed
    time and a step either side, the other modes at the same times, the race-over byte, the slot kinds 0, 6 and others.
The human cars take the words of a recorded human call (the player record chain) as the base. Entry only: the reference (the unconverted port) records the result
(seed_cases.py).

    seed_cases.py --cases C --ref-tree REF --fn 0x800E56F8 --spec r5_update_model.py
"""
import glob
import itertools
import os
import struct
import dcc_lib as D

ADDR = 0x800E56F8
CARS, CS = 0x8014A250, 0x808
REC, RS = 0x80152818, 952
GAME_MODE, GSTATE = 0x8014A110, 0x801174B4
SLOTS = 0x80153E88
K_CAR = 0x8012447C
RACE_OVER = 0x8013FECB
TRACK, AI_COUNT, AI_LIST = 0x801527A4, 0x8015274C, 0x80152808
SLOT_TABLE = 0x80152698
NODE_BASE = 0x80470000
CALLS = dict(wreck=0x800D138C, fin=0x800D1248, snd_reset=0x800D5828, car_reset=0x800E543C, resurrect=0x800D000C, sym=0x800E3724, ai=0x800E4B58,
             snapshot=0x800D4D84, snd_update=0x800E05F0)


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def put(w, addr, v, width=4):
    v &= (1 << (8 * width)) - 1
    for i in range(width):
        a = addr + i
        wa = a & ~3
        sh = 24 - 8 * (a & 3)
        cur = w.get(wa, 0)
        w[wa] = (cur & ~(0xFF << sh) & 0xFFFFFFFF) | (((v >> (8 * (width - 1 - i))) & 0xFF) << sh)


def rd(w, addr, width=4, signed=False):
    v = 0
    for i in range(width):
        a = addr + i
        v = (v << 8) | ((w.get(a & ~3, 0) >> (24 - 8 * (a & 3))) & 0xFF)
    if signed and v >= 1 << (8 * width - 1):
        v -= 1 << (8 * width)
    return v


def human_base():
    """the entry words of a recorded human call with the pak level on (game state 0x400000), keys as KSEG0 addresses; None without a recording"""
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '%08X.dcc' % ADDR))):
        if '/perturbed/' in f or '/targeted/' in f:
            continue
        for c in D.read(f):
            i = c['args'][0][1]
            W = {a: e for a, e, x in c['w']}
            if W.get((REC + RS * i + 0x380) & 0x1FFFFFFC, 0) and W.get(GSTATE & 0x1FFFFFFC, 0) & 0x400000:
                return i, {a | 0x80000000: e for a, e in W.items()}
    return None


DEFAULTS = dict(i=0, mode=0, gstate=0, excl=0, clear=0, human=False, magvel=10.0, selected=1, enabled=0, respawn=-1, scale=1.0, tboost=1.0, roadboost=0, rscale=0.5,
                fastin=1.0, clock=10.0, collide=9.0, done_a=0, done_b=0, flags=0, slot=0, over=0, grace=3.0, kind=0, ai_cursor=0, ai_count=0, ai_ids=(0, 1, 2, 3, 4, 5),
                sched=0, node=None, last_hit=0)


def scenario(**kw):
    p = dict(DEFAULTS)
    p.update(kw)
    base = human_base() if p['human'] else None
    if p['human']:
        if base is None:
            return None
        p['i'] = base[0]
        w = dict(base[1])
    else:
        w = {}
    i = p['i']
    car, rec = CARS + CS * i, REC + RS * i
    put(w, GAME_MODE, p['mode'])
    put(w, GSTATE, p['gstate'])
    put(w, rec + 0x359, p['excl'], 1)
    put(w, rec + 0x358, p['clear'], 1)
    put(w, rec + 0x30C, fb(p['collide']))
    put(w, rec + 0x388, p['last_hit'], 2)
    if not p['human']:
        put(w, rec + 0x380, 0)
    put(w, car + 0x3F0, fb(p['magvel']))
    put(w, car + 0x71C, p['selected'], 2)
    put(w, car + 0x640, p['enabled'], 1)
    put(w, car + 0x6C4, p['respawn'], 2)
    put(w, car + 0x400, fb(p['scale']))
    put(w, car + 0x7F0, fb(p['tboost']))
    put(w, car + 0x624, p['roadboost'], 2)
    put(w, K_CAR, fb(p['rscale']))
    put(w, K_CAR + 4, fb(p['grace']))
    put(w, car + 0x718, fb(p['fastin']))
    put(w, car + 0x714, fb(p['clock']))
    put(w, car + 0x7EA, p['done_a'], 1)
    put(w, car + 0x7EB, p['done_b'], 1)
    put(w, car + 0x7D4, p['flags'])
    put(w, car + 0x7C6, p['slot'], 2)
    put(w, RACE_OVER, p['over'], 1)
    put(w, SLOTS + 8 * p['slot'] + 7, p['kind'], 1)
    put(w, AI_COUNT, p['ai_count'], 2)
    put(w, TRACK + 0x179C, p['ai_cursor'], 2)
    put(w, TRACK + 0x1764, p['sched'], 2)
    for k, v in enumerate(p['ai_ids']):
        put(w, AI_LIST + 2 * k, v, 2)
    # the net slot node chain (game mode 2): table word -> node -> a -> b -> c, the byte at c + 4 + 1
    node = p['node']
    if node is not None:
        slot_word = SLOT_TABLE + 4 * p['slot']
        if node == 'none':
            put(w, slot_word, 0)
        else:
            n, a, b, c = NODE_BASE, NODE_BASE + 0x100, NODE_BASE + 0x200, NODE_BASE + 0x300
            put(w, slot_word, n)
            put(w, n, a)
            put(w, a + 40, b)
            put(w, b, c)
            put(w, c + 4, (node & 0xFF) << 16)
    # the callee log, in the order of the function
    kd = []

    def K(name, *args):
        kd.append(D.kid(CALLS[name], list(args), 0, []))

    pl = rd(w, rec + 0x380)
    excl = rd(w, rec + 0x359, 1, True)
    clear = rd(w, rec + 0x358, 1)
    magvel = struct.unpack('>f', struct.pack('>I', rd(w, car + 0x3F0)))[0]
    selected = rd(w, car + 0x71C, 2, True)
    if excl == 1 and (magvel < 5.0 or selected == 0):
        return {'args': [i], 'words': w, 'kids': []}
    K('wreck', i)
    K('fin', car)
    if clear == 2 and excl <= 0:
        K('snd_reset', i)
        K('car_reset', 2, i)
    clock_bits = rd(w, car + 0x714)
    respawn = rd(w, car + 0x6C4, 2, True)
    if respawn >= 0:
        K('resurrect', car)
        K('snapshot', i, clock_bits)
    elif selected != 0:
        if pl:
            K('sym', car)
        else:
            K('ai', car)
            K('sym', car)
        K('snapshot', i, clock_bits)
    if p['mode'] != 2 or p['slot'] == 0:
        K('snd_update', car)
    return {'args': [i], 'words': w, 'kids': kd}


def seeds(D_):
    out = []

    def add(**kw):
        s = scenario(**kw)
        if s is not None:
            out.append(s)

    # the retire test (AI and human)
    for human in (False, True):
        for excl, mag, sel in itertools.product((0, 1, 2, 3, -1), (5.0, 4.999999, 5.000001, 0.0, 100.0), (0, 1)):
            for cursor, cnt in ((0, 3), (1, 4)):
                if human and (cursor, cnt) != (0, 3):
                    continue
                add(human=human, excl=excl, magvel=mag, selected=sel, ai_cursor=cursor, ai_count=cnt, sched=9, ai_ids=(3, 4, 5, 1, 2, 0), enabled=1)
    # the reset and disable tests
    for clear, excl, en in itertools.product((0, 1, 2, 3), (-1, 0, 1, 2, 3), (0, 1)):
        add(clear=clear, excl=excl, enabled=en, magvel=20.0)
    # respawn against the selected branch
    for respawn, sel, human, gs in itertools.product((-1, 0, 1, 30), (0, 1), (False, True), (0, 0x400000)):
        add(respawn=respawn, selected=sel, human=human, gstate=gs, mode=3)
    # the game mode 2 net slot node and the pak level of a human car (every mode with the same chain)
    for mode, node, slot in itertools.product((0, 2, 3, 5, 6), ('none', 0, 5, 0x80, 0xFF), (0, 1, 3)):
        add(human=True, mode=mode, node=node, slot=slot, gstate=0x400000, magvel=20.0)
    for mode, node in itertools.product((2, 6), ('none', 0, 0xFF)):
        for lh, clr in ((0, 1), (7, 0), (0, 0)):
            add(human=True, mode=mode, node=node, slot=0, gstate=0x400000, last_hit=lh, clear=clr)
    # the collidable block
    times = ((7.5, 2.5), (7.5, 2.5000002), (7.5, 2.4999998), (12.0, 6.0), (4.0, 2.0), (10.0, 9.0), (3.5, 0.5))
    for done_b, respawn, mode, (clock, coll), over, kind in itertools.product((0, 1), (-1, 0), (0, 3, 5, 6), times, (0, 1), (0, 6, 3)):
        add(done_b=done_b, done_a=0, respawn=respawn, mode=mode, clock=clock, collide=coll, over=over, kind=kind, grace=3.0)
    for mode, grace, (clock, coll) in itertools.product((5, 6, 0, 3), (3.0, 2.9999998, 3.0000002), ((6.0, 3.0), (6.0, 2.9999998), (6.0, 3.0000002), (13.0, 10.0))):
        for kind in (0, 6, 1):
            add(mode=mode, grace=grace, clock=clock, collide=coll, kind=kind, slot=2)
    return out
