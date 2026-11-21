"""Seeds for blast_effect_spawn (0x800AF06C), round 5 U3-pak-save: the branches the 22 sessions never take (the sessions call it only with an
attach flag, no cue, fewer than four humans, both effect records allocated): the explosion shortcut (flag 0x80156994 clear, track 0..5, an
attach or a position source), four humans, either effect record not allocated, a follow node whose ring handle is already used, the ring
index at its end, the position source, the cue with the three levels and the sound switch. Entry only (arguments, the words the call reads,
the callee log it makes); the reference records the result (seed_cases.py)."""
import struct

FR = 0x8081A688           # the caller's frame: the source of an attach is the halfword at +2 (the low half of the word), a position three floats from +8
POS = FR + 8
CARS, RINGS, RING_TAB, XFORMS, NODES = 0x80152818, 0x80154FD8, 0x8013C238, 0x8015F740, 0x80138880
IDENT = 0x8011418C
ALLOC, COPY, SCN_NEW, SCN_FREE, EXPL, VOICE = 0x80090284, 0x8008D6B0, 0x8008E26C, 0x80090088, 0x80090308, 0x800AED64


def fbits(f):
    return struct.unpack('>I', struct.pack('>f', f))[0]


def seeds(D):
    out = []

    def put(w, addr, v, n=4):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(attach=1, car=0, flag=1, track=0, humans=0, follow_ok=True, rec_ok=True, old_handle=-1, slot_next=0, cue=0, level=1.0, sfx=1, pos=(1.5, -2.0, 7.25)):
        w = {}
        put(w, 0x80156994, flag & 0xFF, 1)
        put(w, 0x8014978C, track & 0xFF, 1)
        put(w, 0x8014A108, humans, 2)
        put(w, 0x8011B554, 0xC0DE0000 | car)
        put(w, 0x801543CC, fbits(12.5))
        put(w, 0x80123C00, fbits(0.25))
        put(w, 0x80123C04, fbits(3.0))
        put(w, 0x80142904, 0x98009801)
        put(w, 0x80142908, 0x9803AAAA)
        put(w, 0x8010FFC0, sfx & 0xFF, 1)
        put(w, 0x8013C094, slot_next, 2)
        slot = XFORMS + 48 * ((slot_next * 7 + 3) % 131)
        put(w, RING_TAB + 4 * slot_next, slot)
        if attach:
            put(w, FR + 2, car & 0xFFFF, 2)
            args = [FR + 2, 1, ('f', fbits(level)), cue]
        else:
            put(w, POS, fbits(pos[0]))
            put(w, POS + 4, fbits(pos[1]))
            put(w, POS + 8, fbits(pos[2]))
            args = [POS, 0, ('f', fbits(level)), cue]
        car_index = (car & 0xFFFF) if attach else (fbits(pos[0]) >> 16)
        car_index = car_index - 0x10000 if car_index & 0x8000 else car_index
        if 0 <= car_index < 6:
            for k in range(3):
                put(w, CARS + car_index * 0x3B8 + 8 + 4 * k, fbits(100.0 + 10 * car_index + k + 0.5))
        kids = []
        if flag == 0 and 0 <= track < 6:
            kids.append(D.kid(EXPL, [car_index]))
            return {'args': args, 'words': w, 'kids': kids}
        node_a, node_b = NODES + 24 * 11, NODES + 24 * 23
        if attach and humans < 4:
            kids.append(D.kid(ALLOC, [], node_a if follow_ok else 0))
            if follow_ok:
                ring = RINGS + 60 * car_index
                put(w, ring, old_handle & 0xFFFFFFFF)
                kids.append(D.kid(COPY, [IDENT, ring + 4]))
                if old_handle != -1:
                    kids.append(D.kid(SCN_FREE, [old_handle, 0, 0]))
                kids.append(D.kid(SCN_NEW, [0x9801, ring + 4, 0xFFFFFFFF, 0x42000], 41))
        kids.append(D.kid(ALLOC, [], node_b if rec_ok else 0))
        if not rec_ok:
            return {'args': args, 'words': w, 'kids': kids}
        kids.append(D.kid(COPY, [IDENT, slot]))
        kids.append(D.kid(SCN_NEW, [0x9803, slot, 0xFFFFFFFF, 0x50000], 53))
        if cue and sfx:
            kind = 0x2D if level >= 1.0 else (0x45 if level >= 0.5 else 0x2F)
            kids.append(D.kid(VOICE, [slot + 0x24, 0x801141B0, ('f', fbits(400.0)), ('f', 0), ('f', fbits(1.0)), ('f', 0), kind, 53, 0, 0x80], 9))
        return {'args': args, 'words': w, 'kids': kids}

    # the explosion shortcut: every track of 0..5, outside (6, -1), the flag set, with an attach and with a position
    for t in range(6):
        out.append(one(attach=1, car=t % 6, flag=0, track=t))
    out.append(one(attach=0, flag=0, track=2, pos=(float('nan') if False else 2.0, 1.0, 1.0)))
    out.append(one(attach=1, car=1, flag=0, track=6))
    out.append(one(attach=1, car=1, flag=0, track=-1))
    out.append(one(attach=1, car=2, flag=1, track=3))
    # the follow node
    for car in (0, 3, 5):
        for humans in (0, 3, 4):
            out.append(one(attach=1, car=car, humans=humans, slot_next=car * 9))
    out.append(one(attach=1, car=2, follow_ok=False))
    out.append(one(attach=1, car=4, old_handle=7))
    out.append(one(attach=1, car=4, rec_ok=False))
    out.append(one(attach=1, car=4, follow_ok=False, rec_ok=False, humans=0))
    # the ring
    for nxt in (0, 48, 49):
        out.append(one(attach=1, car=1, slot_next=nxt))
    # the position source
    for pos in ((1.5, -2.0, 7.25), (-1000.0, 0.0, 0.5), (3.25, 3.5, -0.125)):
        out.append(one(attach=0, pos=pos, slot_next=5))
    # the cue
    for level in (1.5, 1.0, 0.75, 0.5, 0.25, 0.4999):
        for sfx in (1, 0):
            out.append(one(attach=1, car=2, cue=1, level=level, sfx=sfx))
    out.append(one(attach=0, cue=1, level=2.0, pos=(9.0, 8.0, 7.0)))
    out.append(one(attach=1, car=3, cue=1, level=0.6, rec_ok=False))
    return out
