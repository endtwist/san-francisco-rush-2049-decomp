#!/usr/bin/env python3
"""tools/native/targeted/b1_cases.py SEED_DIR [FUNCTION ...] -- seeds of round 2, batch B1 (see synth.py for the method).

Writes SEED_DIR/s/<ROM ADDR>.dcc for the B1 functions that no session calls (or calls on too few branches). A seed is the entry of a
call: arguments, the words it reads, the callee log it will make. Nothing in it is an expectation and nothing is taken from the ROM: the
memory images are built from the record layouts the code under test reads (written here from the code); the callee log is computed
from the same code (which calls, in which order, with which arguments). `diffcheck --perturb K` has the unconverted port (the
reference) run every seed and variants of it and keeps what the reference wrote.
"""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D  # noqa: E402
import synth as S  # noqa: E402
import u5_cases as U  # noqa: E402

GEN = {}


def gen(name, addr):
    def deco(f):
        GEN[name] = (addr, f)
        return f
    return deco


VT, VSTRIDE = U.VT, U.VSTRIDE
CMD = U.CMD
A_SELECT = 0x80023754          # synth_input_select
INPUT0 = 196                   # control input 0 of a voice, the others 18 bytes apart

SELECT = {'synth_mcmd_vol_select': (0x80023818, 0, 2097152), 'synth_mcmd_pan_select': (0x80023844, 1, 4194304),
          'synth_mcmd_pitchwheel_select': (0x80023870, 3, 8388608), 'synth_mcmd_modwheel_select': (0x8002389C, 5, 16777216),
          'synth_mcmd_pedal_select': (0x800238C8, 6, 134217728), 'synth_mcmd_porta_select': (0x800238F4, 7, 67108864),
          'synth_mcmd_reverb_select': (0x80023920, 8, 33554432), 'synth_mcmd_span_select': (0x8002394C, 2, 268435456),
          'synth_mcmd_doppler_select': (0x80023978, 4, 536870912)}


def select_gen(name, addr, k, flag):
    def g():
        r = random.Random(addr)
        out = []
        for n in range(24):
            m = S.Mem()
            voice = r.choice([0, 3, 17, 31])
            U.vs_random(m, r, voice, None)
            U.cmd_put(m, U.r32(r), U.r32(r))
            va = U.vs_addr(voice)
            out.append(S.seed(addr, 'i', [va, CMD], m, [D.kid(A_SELECT, [va, va + INPUT0 + 18 * k, CMD, flag])]))
        return out
    GEN[name] = (addr, g)


for _n, (_a, _k, _f) in SELECT.items():
    select_gen(_n, _a, _k, _f)


@gen('synth_fx_ctrls_copy', 0x8001B744)
def g_fx_copy():
    r = random.Random(0x8001B744)
    out = []
    for n in range(12):
        m = S.Mem()
        d, s = r.sample(range(32), 2)
        da, sa = U.vs_addr(d), U.vs_addr(s)
        out.append(S.seed(0x8001B744, 'v', [da, sa], m, [D.kid(0x80020DA8, [c, da, sa]) for c in (7, 10, 91, 128, 132)]))
    return out


@gen('snd_group_remove_fx', 0x80015348)
def g_remove_fx():
    r = random.Random(0x80015348)
    out = []
    for n in range(12):
        m = S.Mem()
        i = r.choice([0, 1, 7, 0x1234, 0x7FFF, 0xFFFF, r.getrandbits(16)])
        out.append(S.seed(0x80015348, 'v', [i | (r.getrandbits(16) << 16 if n % 2 else 0)], m, [D.kid(0x8001661C, [i], r.choice([0, 1, 0xFFFFFFFF]))]))
    return out


@gen('inpSetMidiCtrl14', 0x800206AC)
def g_midi14():
    r = random.Random(0x800206AC)
    out = []
    ctrls = [0, 1, 5, 31, 32, 33, 63, 64, 65, 90, 127, 128, 129, 130, 131, 132, 133, 134, 200, 254, 255]
    for n in range(120):
        m = S.Mem()
        c = ctrls[n % len(ctrls)] if n < 63 else r.choice(ctrls + [r.getrandbits(8)])
        ch, st, v = r.choice([0, 3, 255, r.getrandbits(8)]), r.choice([0, 1, 255, r.getrandbits(8)]), r.choice([0, 127, 128, 0x3FFF, 0xFFFF, r.getrandbits(16)])
        if c < 64:
            kids = [D.kid(0x80020610, [c & 31, ch, st, (v >> 7) & 255]), D.kid(0x80020610, [(c & 31) + 32, ch, st, v & 127])]
        elif c in (128, 129, 132, 133):
            kids = [D.kid(0x80020610, [c & 254, ch, st, (v >> 7) & 255]), D.kid(0x80020610, [(c & 254) + 1, ch, st, v & 127])]
        else:
            kids = [D.kid(0x80020610, [c, ch, st, (v >> 7) & 255])]
        # arguments wider than their types: the function takes u8 / u8 / u8 / u16
        wide = (n % 5 == 0)
        args = [c | ((r.getrandbits(8) << 8) if wide else 0), ch, st, v | ((r.getrandbits(8) << 16) if wide else 0)]
        out.append(S.seed(0x800206AC, 'v', args, m, kids))
    return out


@gen('synth_mcmd_last_note', 0x8002279C)
def g_last_note():
    r = random.Random(0x8002279C)
    out = []
    for n in range(80):
        m = S.Mem()
        U.vs_random(m, r, 3, ('channel', 'set', 'key', 'cents'))
        orig = r.choice([0, 1, 60, 120, 127, 128, 200, 255, r.getrandbits(8)])
        m.u8(U.vs_addr(3) + 193, orig)
        if n % 3 == 0:
            U.vs_put(m, 3, 'channel', 255)
        w0, w1 = U.r32(r), U.r32(r)
        w0 = (w0 & 0xFFFF00FF) | (r.choice([0, 1, 5, 0x7F, 0x80, 0xFF, 0xF0, r.getrandbits(8)]) << 8)
        U.cmd_put(m, w0, w1)
        key = (orig + U.s8((w0 >> 8) & 255)) & 0xFFFF
        if key & 0x8000:
            key = 0
        elif key > 127:
            key = 127
        va = U.vs_addr(3)
        kids = []
        if U.vget(m, 3, 'channel') != 255:
            kids.append(D.kid(0x80020F4C, [U.vget(m, 3, 'channel'), U.vget(m, 3, 'set'), key & 255]))
        kids.append(D.kid(0x8002193C, [va, CMD], r.choice([0, 1])))
        out.append(S.seed(0x8002279C, 'i', [va, CMD], m, kids))
    return out


# ---- the lookup tables of the sound data (data_registry): keymaps 8 bytes {payload, id u16, references u16} from 0x8003C618 (count 0x8003C610),
#      layers 12 bytes {payload, id u16, parameter u16, references u16} from 0x8003CE20 (count 0x8003CE18); the key record is 4 bytes before its member
A_BSEARCH = 0x8001E864


def table(m, r, base, stride, count_addr, n, layer):
    ids = sorted(r.sample(range(1, 3000), n))
    for i, k in enumerate(ids):
        a = base + stride * i
        m.u32(a, r.getrandbits(32))
        m.u16(a + 4, k)
        m.u16(a + 6, r.getrandbits(16))
        if layer:
            m.u16(a + 8, r.getrandbits(16))
    m.u32(count_addr, n)
    return ids


@gen('dataGetKeymap', 0x80016EE0)
def g_keymap():
    r = random.Random(0x80016EE0)
    out = []
    for n in range(40):
        m = S.Mem()
        cnt = r.choice([0, 1, 2, 5, 9])
        ids = table(m, r, 0x8003C618, 8, 0x8003C610, cnt, False)
        key = r.choice(ids + [0, 1, 0xFFFF]) if ids else r.choice([0, 7, 0xFFFF])
        hit = r.choice([0, 1]) and ids
        idx = ids.index(key) if key in ids else r.randrange(max(cnt, 1))
        ret = 0x8003C618 + 8 * idx if (hit and cnt) else 0
        a = key | (r.getrandbits(16) << 16 if n % 4 == 0 else 0)
        out.append(S.seed(0x80016EE0, 'i', [a], m, [D.kid(A_BSEARCH, [0x80042680, 0x8003C618, cnt, 8, 0x80016E40], ret)]))
    return out


@gen('dataGetLayer', 0x80016F80)
def g_layer():
    r = random.Random(0x80016F80)
    out = []
    for n in range(40):
        m = S.Mem()
        cnt = r.choice([0, 1, 2, 5, 9])
        ids = table(m, r, 0x8003CE20, 12, 0x8003CE18, cnt, True)
        key = r.choice(ids + [0, 1, 0xFFFF]) if ids else r.choice([0, 7, 0xFFFF])
        hit = r.choice([0, 1]) and ids
        idx = ids.index(key) if key in ids else r.randrange(max(cnt, 1))
        ret = 0x8003CE20 + 12 * idx if (hit and cnt) else 0
        m.u16(0x80042648, r.getrandbits(16))
        out.append(S.seed(0x80016F80, 'i', [key, 0x80042648], m, [D.kid(A_BSEARCH, [0x80042690, 0x8003CE20, cnt, 12, 0x80016F58], ret)]))
    return out


# ---- the sequence engine: contexts 0x80043EB8 + 4088 * i (identifier +0, active +4032, inactive +4033, flags +4078, pending +4080), the note lists
A_KILLSOUND, A_FXCHECK = 0x8001FA18, 0x800201D0
CTXS = U.CTXS


def ctx_table(m, r, idx):
    """identifiers, active and inactive bytes of the 8 contexts; returns the identifiers"""
    ids = r.sample(range(1, 0x7FFFFFFF), 8)
    for i in range(8):
        c = CTXS + 4088 * i
        m.u32(c, ids[i])
        m.u8(c + 4032, r.choice([0, 1, 1]))
        m.u8(c + 4033, r.choice([0, 0, 0, 1]) if i != idx else r.choice([0, 0, 1]))
        m.u32(c + 4080, r.getrandbits(32))
        m.u8(c + 4078, r.getrandbits(8))
    return ids


def kill_kids(m, act, pend, r):
    return [D.kid(A_KILLSOUND, [m.get32(U.node_addr(i) + 8)], r.choice([0, 1])) for i in act + pend]


def seq_stop_pause(name, addr, is_stop):
    def g():
        r = random.Random(addr)
        out = []
        for n in range(80):
            idx = r.randrange(8)
            m, act, pend, free = U.seq_lists(r, ctx=idx, na=r.choice([0, 1, 3]), np_=r.choice([0, 1, 2]), nf=r.choice([0, 2]))
            ids = ctx_table(m, r, idx)
            c = CTXS + 4088 * idx
            ident = ids[idx]
            # the scan takes the first context with that id that is not marked inactive
            inactive = [(m.get32((CTXS + 4088 * i + 4033) & ~3) >> (24 - 8 * ((CTXS + 4088 * i + 4033) & 3))) & 255 for i in range(8)]
            active = [(m.get32((CTXS + 4088 * i + 4032) & ~3) >> (24 - 8 * ((CTXS + 4088 * i + 4032) & 3))) & 255 for i in range(8)]
            pending_bit = r.choice([0, 0x80000000])
            arg = ident | pending_bit
            if n % 11 == 0:
                arg = r.getrandbits(32)
            found = next((i for i in range(8) if inactive[i] == 0 and ids[i] == (arg & 0x7FFFFFFF)), None)
            kids = []
            if found is not None and (arg & 0x80000000) == 0 and active[found] and not inactive[found]:
                if found == idx:
                    kids = kill_kids(m, act, pend, r)
                else:
                    # the lists of the other contexts are empty: nothing to kill
                    pass
            out.append(S.seed(addr, 'v', [arg], m, kids))
        return out
    GEN[name] = (addr, g)


seq_stop_pause('seqPause', 0x80018C2C, False)
seq_stop_pause('seqStop', 0x80018D40, True)


@gen('seq_notes_kill', 0x8001734C)
def g_notes_kill():
    r = random.Random(0x8001734C)
    out = []
    for n in range(40):
        idx = r.randrange(8)
        m, act, pend, free = U.seq_lists(r, ctx=idx, na=r.choice([0, 1, 4]), np_=r.choice([0, 1, 3]))
        out.append(S.seed(0x8001734C, 'v', [CTXS + 4088 * idx], m, kill_kids(m, act, pend, r)))
    return out


@gen('seq_keyoff_notes_reap', 0x80017540)
def g_reap():
    r = random.Random(0x80017540)
    out = []
    for n in range(40):
        m, act, pend, free = U.seq_lists(r, ctx=r.randrange(8), na=r.choice([0, 1]), np_=r.choice([0, 1, 2, 4, 6]), nf=r.choice([0, 1, 3]))
        kids = [D.kid(A_FXCHECK, [m.get32(U.node_addr(i) + 8)], r.choice([0xFFFFFFFF, 0xFFFFFFFF, 0, 3])) for i in pend]
        out.append(S.seed(0x80017540, 'i', [], m, kids))
    return out


# ---- synth_legato_retrigger(key, channel, set): the voice table 0x8004BEB8 (416 bytes), voice count 0x8004FA18
A_HWACTIVE, A_VIDREMOVE, A_VIDNEW, A_LASTSTARTED, A_LASTNOTE = 0x8001467C, 0x8001EB10, 0x8001ECE0, 0x800217E4, 0x80020F4C


@gen('synth_legato_retrigger', 0x80019C8C)
def g_legato():
    r = random.Random(0x80019C8C)
    out = []
    for n in range(80):
        m = S.Mem()
        count = r.choice([1, 3, 6, 9, 32])
        m.u8(0x8004FA18, count)
        key, ch, st = r.choice([0, 60, 127, 200, r.getrandbits(8)]), r.choice([0, 2, 5]), r.choice([0, 1])
        voices = []
        for i in range(32):
            U.vs_random(m, r, i, ('channel', 'set', 'key', 'base_key', 'cents', 'flags', 'next_identifier', 'parent_identifier', 'glide' if False else 'cents'))
            ident = 0xFFFFFFFF if r.random() < 0.2 else (r.getrandbits(24) << 8) | r.randrange(32)
            U.vs_put(m, i, 'identifier', ident)
            if r.random() < 0.75:
                U.vs_put(m, i, 'channel', ch)
            if r.random() < 0.75:
                U.vs_put(m, i, 'set', st)
            f = 16 if r.random() < 0.85 else 0
            f |= 8 if r.random() < 0.5 else 0
            f |= 0x40000000 if r.random() < 0.5 else 0
            U.vs_put(m, i, 'flags', f | (r.getrandbits(32) & 0x0FF00000))
            m.u8(U.vs_addr(i) + 193, r.getrandbits(8))
            m.u32(U.vs_addr(i) + 140, r.getrandbits(32))
            m.u32(U.vs_addr(i) + 148, r.getrandbits(32))
        # simulate the walk to write the callee log
        kids = []
        result = 0xFFFFFFFF
        last = None
        lastkey = 0
        for i in range(count):
            va = U.vs_addr(i)
            ident = U.vget(m, i, 'identifier')
            flags = U.vget(m, i, 'flags')
            if ident != 0xFFFFFFFF and U.vget(m, i, 'channel') == ch and U.vget(m, i, 'set') == st and (flags & 16) and (not (flags & 8) or (flags & 0x40000000)):
                active = r.choice([0, 1, 1, 1])
                kids.append(D.kid(A_HWACTIVE, [i], active))
                if not active:
                    continue
                last = i
                oldkey = U.vget(m, i, 'key')
                newkey = (key + (oldkey & 255) - (U.vget(m, i, 'base_key') & 255)) & 0xFFFF
                lastkey = newkey
                kids.append(D.kid(A_VIDREMOVE, [va]))
                if result == 0xFFFFFFFF:
                    result = r.choice([0xFFFFFFFF, 0x1234, 0x40000001, 0x00FFFF05])
                    kids.append(D.kid(A_VIDNEW, [va], result))
        if result != 0xFFFFFFFF:
            kids.append(D.kid(A_LASTSTARTED, [U.vs_addr(last)]))
            kids.append(D.kid(A_LASTNOTE, [U.vget(m, last, 'channel'), U.vget(m, last, 'set'), lastkey & 255]))
        out.append(S.seed(0x80019C8C, 'i', [key | (r.getrandbits(8) << 8 if n % 6 == 0 else 0), ch, st], m, kids))
    return out


# ---- hw_ai_thread(argument): the ring of AI buffers (hw 0x80038008: alloc_fn +0x10, sample rate +0x284, ring_24 +0x288, paused +0x289, count +0x28A,
#      playing index +0x280), the queue 0x800381F8, its message (the address of the event byte 0x80038220) in the frame slot 8 bytes below the stack pointer
HW = 0x80038008
A_ALLOC, A_BZERO, A_WRITEBACK, A_SETNEXT, A_RECV = 0x8010FC80, 0x80008590, 0x80007CA0, 0x8000BE70, 0x80007270


@gen('hw_ai_thread', 0x80010A40)
def g_ai_thread():
    r = random.Random(0x80010A40)
    out = []
    slot = 0x8081A000 - 8
    for n in range(60):
        m = S.Mem()
        rate = r.choice([22050, 22051, 11025, 32000, 44100, 8000])
        ring = r.choice([0, 1])
        paused = r.choice([0, 0, 1])
        m.u32(HW + 0x10, A_ALLOC)
        m.u32(HW + 0x284, rate)
        m.u32(HW + 0x288, (ring << 24) | (paused << 16))
        m.u32(HW + 0x280, r.getrandbits(8) << 24)
        m.u32(0x80038220, 0)
        count = 24 if ring else 16
        if rate <= 22050:
            count >>= 1
        base = r.choice([0x80300000, 0x80123480, 0x80700000])
        kids = [D.kid(A_ALLOC, [count * 768, 128], base), D.kid(A_BZERO, [base, count * 768]), D.kid(A_WRITEBACK, [base, count * 768]),
                D.kid(A_SETNEXT, [base, 768], 0)]
        index = 0
        events = [r.choice([1, 1, 1, 0, 7, 255]) for _ in range(r.randrange(0, 9))]
        for e in events:
            if e == 255 and paused:
                continue
            word = (ring << 24) | (0 << 16) | count
            chg = [(slot, 0x80038220), (0x80038220, e << 24)]
            if paused and r.choice([0, 1]):
                chg.append((HW + 0x288, word))
                paused = 0
            kids.append(D.kid(A_RECV, [0x800381F8, slot, 1], 0, chg))
            if not paused:
                if e == 1:
                    index = (index + 1) % count
                    kids.append(D.kid(A_SETNEXT, [base + 768 * index, 768], 0))
        # the thread ends on the event 255 while not paused
        word = (ring << 24) | count
        kids.append(D.kid(A_RECV, [0x800381F8, slot, 1], 0, [(slot, 0x80038220), (0x80038220, 255 << 24), (HW + 0x288, word)]))
        out.append(S.seed(0x80010A40, 'v', [0], m, kids, sp=0x8081A000))
    return out


def main():
    outdir = sys.argv[1]
    want = sys.argv[2:] or sorted(GEN)
    by_addr = {}
    for n in want:
        addr, f = GEN[n]
        by_addr[addr] = f()
        print('%-28s 0x%08X %d seeds' % (n, addr, len(by_addr[addr])))
    S.write_seeds(outdir, by_addr)


if __name__ == '__main__':
    main()
