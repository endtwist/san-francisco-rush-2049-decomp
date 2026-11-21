"""Seeds for ghost_record_match (0x800F0F44): no session calls it. The slot index 0..3; the pad connected byte (0, 1, -1); the pak slot bytes 1, 5 and 6
(each clear / set: the status words -4, -1, -2, -3 and the fall-through); the game mode (2, and 0, 1, 3 which leave the scan out); the ghost list at
0x80152028 as pak_note_scan builds it (a slot of pak_entry_slots whose word is the entry of pak_entries, the entry's first word the next slot): empty,
and one to five entries, with a null note word, a note port other than idx, a track byte or a second byte other than the globals, a note name that
differs (in the first and in the last of the 14 bytes), an entry name that differs, one of the two words that differs, and several full matches (the
last wins); the reference is player 0's profile slot with its note, two words and name. The sentinel words of the two result tables are nonzero before
the call. Callee log: strncmp on the two note names (14 bytes), strcmp on the entry name and the slot name, with the values the bytes give.
Entry only; the reference records the result (seed_cases.py)."""
import random
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800F0F44, 'sym': b'game/save/ghost_record_match.c', 'ret': 'v', 'sp': 0x8081A538}
PADS, PAKS, MODE, HEAD, TRACK, HHIGH = 0x80156CF0, 0x80144030, 0x8014A110, 0x80152028, 0x8014978C, 0x80152570
RES, STATUS = 0x80146198, 0x801461C0
PLAYER0_HANDLE, DEFAULT_CAR, SLOTS = 0x8014A160, 0x80146150, 0x801391F8
POOL_H, POOL_N = 0x80144C60, 0x80144DC0
ENTRY_SLOTS, ENTRIES = 0x8013F1F8, 0x8013F390
STRNCMP, STRCMP = 0x800950AC, 0x8008AD04


class Mem:
    """words for the seed and the bytes for the simulation of the call log"""
    def __init__(self):
        self.w = {}
        self.b = {}

    def put(self, addr, v, n=1):
        P.put(self.w, addr, v, n)
        for i in range(n):
            self.b[addr + i] = (v >> (8 * (n - 1 - i))) & 0xFF

    def text(self, addr, s, size):
        data = (s.encode() + b'\0' * size)[:size]
        for i, c in enumerate(data):
            self.put(addr + i, c, 1)

    def cstr(self, addr, limit):
        out = []
        for i in range(limit):
            c = self.b.get(addr + i, 0)
            out.append(c)
            if c == 0:
                break
        return out


def s8(v):
    v &= 0xFF
    return v - 256 if v >= 128 else v


def cmp_bytes(m, a, b, n):
    """strncmp / strcmp: the difference of the bytes where the comparison stops"""
    for i in range(n):
        x, y = m.b.get(a + i, 0), m.b.get(b + i, 0)
        if x != y or x == 0:
            return x - y
    return 0


def seeds(D):
    rnd = random.Random(0xF0F44)
    out = []

    def scene(idx, pad, b1, b5, b6, mode, entries, ref_slot, track=3, hhigh=5, salt=0):
        """entries: list of dicts (note: None or pool index, port, track, hh, note_name, name, wa, wb)"""
        m = Mem()
        m.put(PADS + 16 * idx, pad & 0xFF, 1)
        for i in range(4):
            m.put(PADS + 16 * i + 4, 0x11111111 * (i + 1), 4)
            for j in (1, 5, 6):
                m.put(PAKS + 772 * i + j, 0, 1)
        m.put(PAKS + 772 * idx + 1, b1, 1)
        m.put(PAKS + 772 * idx + 5, b5, 1)
        m.put(PAKS + 772 * idx + 6, b6, 1)
        m.put(MODE, mode, 4)
        m.put(TRACK, track, 1)
        m.put(HHIGH, hhigh, 1)
        for i in range(4):
            m.put(RES + 4 * i, 0x70000000 + i, 4)
        for i in range(10):
            m.put(STATUS + 4 * i, 0x60000000 + i, 4)
        # the reference: player 0 -> default_car[ref_slot] -> slot record -> note handle -> note
        slot = SLOTS + 48 * ref_slot
        m.put(PLAYER0_HANDLE, DEFAULT_CAR + 4 * ref_slot, 4)
        m.put(DEFAULT_CAR + 4 * ref_slot, slot, 4)
        rn = 40 + ref_slot
        m.put(slot + 8, POOL_H + 4 * rn, 4)
        m.put(POOL_H + 4 * rn, POOL_N + 76 * rn, 4)
        m.text(POOL_N + 76 * rn + 18, 'GHOSTNOTE-REF', 14)
        m.put(slot + 12, 0x1234, 4)
        m.put(slot + 16, 0x5678, 4)
        m.text(slot + 20, 'RACER', 13)
        kids = []
        n = len(entries)
        m.put(HEAD, ENTRY_SLOTS + 4 * 5 if n else 0, 4)
        for j, e in enumerate(entries):
            sl = ENTRY_SLOTS + 4 * (5 + j)
            en = ENTRIES + 44 * (7 + j)
            m.put(sl, en, 4)
            m.put(en, ENTRY_SLOTS + 4 * (5 + j + 1) if j + 1 < n else 0, 4)
            if e['note'] is None:
                m.put(en + 4, 0, 4)
            else:
                k = e['note']
                m.put(en + 4, POOL_H + 4 * k, 4)
                m.put(POOL_H + 4 * k, POOL_N + 76 * k, 4)
                m.put(POOL_N + 76 * k + 16, e['port'], 1)
                m.text(POOL_N + 76 * k + 18, e['note_name'], 14)
            m.put(en + 8, e['track'], 1)
            m.put(en + 9, e['hh'], 1)
            m.text(en + 10, e['name'], 13)
            m.put(en + 24, e['wa'], 4)
            m.put(en + 28, e['wb'], 4)
        status = 0
        result = 0
        # the path the function takes: only for the call log
        if mode == 2 and (pad & 0xFF) != 0 and b1 != 0 and b5 == 0 and b6 == 0:
            for j, e in enumerate(entries):
                if e['note'] is None or e['port'] != idx or s8(e['track']) != s8(track) or s8(hhigh) != (e['hh'] & 0xFF):
                    continue
                a, b = POOL_N + 76 * e['note'] + 18, POOL_N + 76 * rn + 18
                r = cmp_bytes(m, a, b, 14)
                kids.append(D.kid(STRNCMP, [a, b, 14], r))
                if r != 0:
                    continue
                en = ENTRIES + 44 * (7 + j)
                r2 = cmp_bytes(m, en + 10, slot + 20, 13)
                kids.append(D.kid(STRCMP, [en + 10, slot + 20], r2))
        return m.w, kids

    def entry(note=0, port=0, track=3, hh=5, note_name='GHOSTNOTE-REF', name='RACER', wa=0x1234, wb=0x5678):
        return {'note': note, 'port': port, 'track': track, 'hh': hh, 'note_name': note_name, 'name': name, 'wa': wa, 'wb': wb}

    def add(idx, pad=1, b1=1, b5=0, b6=0, mode=2, entries=(), ref_slot=0, **kw):
        w, kids = scene(idx, pad, b1, b5, b6, mode, list(entries), ref_slot, **kw)
        out.append({'args': [idx], 'words': w, 'kids': kids})

    # the early exits
    for idx in range(4):
        for pad in (0, 1, -1):
            for b1 in (0, 1):
                for b5 in (0, 1, 0x80):
                    for b6 in (0, 1, 0xFF):
                        add(idx, pad, b1, b5, b6, entries=[entry(note=3, port=idx)])
    # the modes
    for mode in (0, 1, 2, 3, 4, -1):
        for idx in (0, 2):
            add(idx, mode=mode, entries=[entry(note=3, port=idx)])
    # the list
    add(1, entries=[])
    for idx in range(4):
        for variant in range(60):
            n = 1 + variant % 5
            es = []
            for j in range(n):
                pick = rnd.randrange(12)
                kw = {}
                note = 3 + j + 5 * (variant % 3)
                port = idx
                if pick == 0:
                    note = None
                elif pick == 1:
                    port = (idx + 1) % 4
                elif pick == 2:
                    kw['track'] = 4
                elif pick == 3:
                    kw['hh'] = 6
                elif pick == 4:
                    kw['note_name'] = 'XHOSTNOTE-REF'
                elif pick == 5:
                    kw['note_name'] = 'GHOSTNOTE-REX'
                elif pick == 6:
                    kw['name'] = 'RACEX'
                elif pick == 7:
                    kw['wa'] = 0x1235
                elif pick == 8:
                    kw['wb'] = 0x5679
                # picks 9..11 match completely
                es.append(entry(note=note, port=port, **kw))
            add(idx, entries=es, ref_slot=variant % 4, salt=variant)
    # a track byte or second byte of the entry that differs only in the sign / high bit (the compares promote a s8 and a u8)
    for tr, th in ((-1, 255), (127, 128), (-128, 0)):
        add(0, entries=[entry(note=3, port=0, track=tr, hh=th)], track=tr, hhigh=th)
        add(0, entries=[entry(note=3, port=0, track=tr, hh=th)], track=tr, hhigh=th & 0x7F)
    return out
