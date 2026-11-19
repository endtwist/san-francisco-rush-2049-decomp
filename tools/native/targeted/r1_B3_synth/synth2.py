#!/usr/bin/env python3
# synth2.py: base cases for voiceKill (ROM 0x8001F9D0)
import os, sys
import importlib.util, random
spec = importlib.util.spec_from_file_location('synth_base', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'synth_lib.py'))
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
Rec, write, ph, VOICES, VOICE = m.Rec, m.write, m.ph, m.VOICES, m.VOICE
rnd = random.Random(77)
NONE = 0xFFFFFFFF
NODES = 0x80050A50
HEAD = 0x80050C50
FREE = 0x80050C54


def voice(i):
    return VOICES + i * VOICE


def case(kind):
    sv = rnd.randint(0, 8)
    st = voice(sv)
    words = {}
    flags = rnd.getrandbits(32)
    age = rnd.getrandbits(32)
    ex = {}
    def put(a, entry, exit_=None):
        a = ph(a)
        words[a] = entry
        ex[a] = entry if exit_ is None else exit_
    put(st + 36, flags, flags & ~3)
    put(st + 40, age, 0)
    node = NODES + 16 * rnd.randint(0, 20)
    j = rnd.choice([x for x in range(9, 20)])
    k = rnd.choice([x for x in range(20, 30)])
    ident = (rnd.getrandbits(16) << 8) | sv
    if kind == 'a':
        put(st + 96, NONE)
    elif kind == 'b1':           # parent, no next
        put(st + 96, ident)
        par = (rnd.getrandbits(16) << 8) | j
        put(st + 20, par)
        put(st + 16, NONE)
        pn = rnd.getrandbits(32)
        put(voice(j) + 16, pn, NONE)
    elif kind == 'b2':           # parent and next
        put(st + 96, ident)
        par = (rnd.getrandbits(16) << 8) | j
        nxt = (rnd.getrandbits(16) << 8) | k
        put(st + 20, par)
        put(st + 16, nxt)
        put(voice(j) + 16, rnd.getrandbits(32), nxt)
        put(voice(k) + 20, rnd.getrandbits(32), par)
    elif kind == 'c':            # head of a chain with a successor
        put(st + 96, ident)
        nxt = (rnd.getrandbits(16) << 8) | k
        put(st + 20, NONE)
        put(st + 16, nxt)
        put(st + 24, node)
        put(node + 12, rnd.getrandbits(32), nxt)
        put(voice(k) + 20, rnd.getrandbits(32), NONE)
        put(voice(k) + 24, rnd.getrandbits(32), node)
    else:                         # d1..d4: the only voice of its chain: the node goes back to the free list
        put(st + 96, ident)
        put(st + 20, NONE)
        put(st + 16, NONE)
        put(st + 24, node)
        prev = NODES + 16 * 21 if kind in ('d1', 'd3') else 0
        nxt = NODES + 16 * 22 if kind in ('d1', 'd2') else 0
        free = NODES + 16 * 23 if kind in ('d1', 'd4') else 0
        put(node + 4, prev, 0)
        put(node + 0, nxt, free)
        if prev:
            put(prev + 0, rnd.getrandbits(32), nxt)
        else:
            put(HEAD, node, nxt)
        if nxt:
            put(nxt + 4, rnd.getrandbits(32), prev)
        put(FREE, free, node)
        if free:
            put(free + 4, rnd.getrandbits(32), node)
    allw = [(a, words[a], ex[a]) for a in words]
    kids = [(0x80021844, [st], 0), (0x8001F6EC, [st], 0)]
    return Rec(0x8001F9D0, [st], 'v', 0, allw, kids)


recs = []
for kind in ['a', 'b1', 'b2', 'c', 'd1', 'd2', 'd3', 'd4'] * 2:
    recs.append(case(kind))
write(0x8001F9D0, recs)
print('voiceKill', len(recs))
