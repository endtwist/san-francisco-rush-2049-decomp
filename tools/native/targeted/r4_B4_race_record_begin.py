"""Seeds for race_record_begin (0x800FDF88): the sessions call it once (track 0, the current player 0, one profile). Here: each of the four
current players (byte 0x801543D4) with the handle word of that player (0x8014A160 + 76 * p) pointing at a profile entry, the track argument 0..3
(the byte of 0x801117B4 + 4 * track goes to record +7), the elimination option byte (0x80146127) zero and non-zero, the clock word (0x8002EB90, a
float whose bits make the stamp: small, with bits above the low 20, negative, zero), a record that held old words (the memset zeroes them, the
callee log says which), and a note handle that is zero (mark_dirty returns at once) or a pool handle (mark_dirty and pak_dirty_mark run for real).
Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x800FDF88, 'sym': b'', 'ret': 'v'}

PLAYER_SEL, HANDLE_BASE, OPT_WORD, CLOCK, ARR = 0x801543D4, 0x8014A160, 0x80146124, 0x8002EB90, 0x801117B4
SLOT_TABLE = 0x80146150           # default_car: the profile entries a player's handle points at
SLOT, OWNER, BLK = 0x801391F8, 0x801392F0, 0x8013A028   # as in the session: entry -> note object -> (+44) data link -> (+0) the 0x810-byte block
REC = BLK + 1780
MEMSET, MARK, DMARK = 0x80002790, 0x800A2504, 0x800A1DD4
POOL_H, POOL_N = 0x80144C60, 0x80144DC0
LEN = 0x810


def seeds(D):
    out = []

    def fb(x):
        return struct.unpack('>I', struct.pack('>f', x))[0]

    def put(w, addr, v, n=1):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(player=0, track=0, elim=0, clock=fb(6.3333335), arr_val=0, old=False, note=False, k=3, arr_fill=True):
        w = {}
        put(w, PLAYER_SEL, player, 1)
        put(w, HANDLE_BASE + 76 * player, SLOT_TABLE, 4)
        put(w, SLOT_TABLE, SLOT, 4)
        put(w, SLOT + 44, OWNER, 4)
        put(w, OWNER, BLK, 4)
        put(w, OPT_WORD, elim, 1)
        put(w, CLOCK, clock, 4)
        if arr_fill:
            put(w, ARR + 4 * track, arr_val, 4)
        nh = 0
        if note:
            nh = POOL_H + 4 * k
            n = POOL_N + 0x4C * k
            put(w, SLOT + 8, nh, 4)
            put(w, nh, n, 4)
            put(w, n + 0x10, 1, 1)
            put(w, n + 0x11, 2, 1)
            put(w, n + 0x40, LEN, 4)
            put(w, n + 0x48, SLOT + 0x100, 4)
            put(w, SLOT + 0x100, BLK, 4)
        chg = []
        if old:
            for j in range(19):
                v = 0x11223344 + j * 0x01010101
                w[REC + 4 * j] = v
                chg.append((REC + 4 * j, 0))
        kids = [D.kid(MEMSET, [REC, 0, 76], REC, chg), D.kid(MARK, [nh, REC, 76])]
        if note:
            kids.append(D.kid(DMARK, [nh, REC, 76, 1]))
        out.append({'args': [track], 'words': w, 'kids': kids})

    for p in range(4):
        for t in range(4):
            one(player=p, track=t, arr_val=0x7F + t)
    for elim in (0, 1, 0xFF, 0x80):
        one(elim=elim)
    for clock in (0, fb(1.0), fb(1000000.0), fb(-3.5), 0xFFFFFFFF, 0x00100000, 0x000FFFFF, 0x80000000, fb(6.3333335)):
        one(clock=clock)
    for v in (0, 1, 0x7F, 0x80, 0xFF, 0x100, 0x1FF, 0xFFFFFF80, 0xFFFFFFFF, 0x12345678):
        one(arr_val=v, track=2)
    one(old=True)
    one(old=True, elim=1, track=3, arr_val=5, player=2)
    one(note=True)
    one(note=True, old=True, elim=1, track=1, arr_val=0x44, player=3, k=17)
    one(note=True, k=63, player=1)
    return out
