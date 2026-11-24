"""Seeds for car_respawn_start (0x800C54F0): no session calls it. Arguments: the car slot (s16) and a flag. Below race_clock 5.0 (0x801543CC) nothing happens;
from 5.0 on (a NaN is not below) the call runs the stunt abort in game mode 4 (0x8014A110), the battle player reset in game mode 6, places the car
with car_place_on_path mode 2 (the car's saved position 0x794..0x79C to its resurrect position 0x66C.., the saved clock 0x714 to the resurrect speed
0x6C0), sets the player record's clear byte (0x80152818 + 952 * slot + 0x358) to 2 and its pl_excluded byte (+0x359) to 0 when elimination_rule
(0x80142760) is non-zero and the flag is non-zero, else to -1. Car_place_on_path and stunt_abort run for real in both builds (dc-direct in dc_headers.tsv; stunt_abort's memset, 0x80002790, and the overlay routine 0x8038CA24 are
declared by the seed with the effect the original's code has: the record cleared, the player/HUD/lock fields set to the values of the hand port); the stunt
records (0x80152038, 120 bytes each; 0x801569B8, 124 bytes each) and the battle records (hud 0x80399550, 328 bytes; lock 0x80399120, 268 bytes;
marker bytes 0x80399118) are seeded with junk so the clears show. Slots 0 to 5 outside modes 4 and 6, 0 to 3 in them (the stunt and battle
tables have four records; a higher slot is a fault of the native code). Clocks 0, 1, 4.9999995, 5.0, 5.0000005, 100, negative, a NaN, infinities;
game modes 0 to 8; the neighbouring car and player record hold junk. Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x800C54F0, 'sym': b'car_respawn_start', 'ret': 'v', 'sp': 0x8081A000}
CLOCK, MODE, ELIM = 0x801543CC, 0x8014A110, 0x80142760
CARS, CAR_STRIDE = 0x8014A250, 2056
GCAR, GCAR_STRIDE = 0x80152818, 952
SCORES, SCORE_STRIDE = 0x80152038, 120
TRICKS, TRICK_STRIDE = 0x801569B8, 124
HUD, HUD_STRIDE = 0x80399550, 328
LOCK, LOCK_STRIDE = 0x80399120, 268
MARK = 0x80399118
MEMSET, BATTLE_RESET = 0x80002790, 0x8038CA24
_D = None


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def junk(n):
    return (0x9E3779B1 * (n + 1) + 0x7F4A7C15) & 0xFFFFFFFF


def car_words(slot, tag):
    b = CARS + CAR_STRIDE * slot
    w = {}
    for k, off in enumerate((0x66C, 0x670, 0x674)):
        w[b + off] = fb(7.5 + k + tag)                  # resurrect position: overwritten by mode 2
    w[b + 0x6C0] = fb(-3.25 - tag)                      # resurrect speed: overwritten
    w[b + 0x714] = fb(12.5 + tag)                       # saved speed
    for k, off in enumerate((0x794, 0x798, 0x79C)):
        w[b + off] = fb(100.0 * (k + 1) + tag)          # saved position
    return w


def clock_ok(c):
    """the call goes on from race_clock 5.0 (not below; a NaN is not below)"""
    if isinstance(c, int):
        c = struct.unpack('>f', struct.pack('>I', c))[0]
    return not (c < 5.0)


def put_byte(word, pos, val):
    """byte `pos` (0 = most significant) of a big-endian word replaced"""
    sh = 24 - 8 * pos
    return (word & ~(0xFF << sh) & 0xFFFFFFFF) | ((val & 0xFF) << sh)


def battle_reset_chg(w, slot):
    """what the overlay routine 0x8038CA24 changes, from the entry words of `w`: the player's flags, armour, fire-flash and held-mine bytes cleared, the weapon
    8 and ammo 0xFF, the marker byte 9, the HUD centre -1, step byte 0xFF and timer 0.0, the lock flash 0.0 and its five handles -1"""
    g = GCAR + GCAR_STRIDE * slot
    hb = HUD + HUD_STRIDE * slot
    lk = LOCK + LOCK_STRIDE * slot
    ch = {}
    ch[g + 0x384] = put_byte(put_byte(w[g + 0x384], 0, 8), 1, 0xFF)
    ch[g + 0x38C] = 0
    ch[g + 0x3A0] = put_byte(put_byte(w[g + 0x3A0], 0, 0), 2, 0)
    ch[g + 0x3A4] = 0
    ch[MARK] = put_byte(w[MARK], slot, 9)
    ch[hb + 0x104] = 0xFFFFFFFF
    ch[hb + 0x138] = put_byte(w[hb + 0x138], 0, 0xFF)
    ch[hb + 0x144] = 0
    ch[lk + 0x108] = 0
    for off in (0, 4, 8, 12, 16):
        ch[lk + off] = 0xFFFFFFFF
    return sorted(ch.items())


def seed(slot, mode, clock, elim, flag, count=0, other=3):
    D_ = _D
    w = {CLOCK: clock if isinstance(clock, int) else fb(clock), MODE: mode & 0xFFFFFFFF, ELIM: (elim & 0xFF) << 24}
    w.update(car_words(slot, slot))
    w.update(car_words(other, 50 + other))
    # the player records: the word with clear / pl_excluded and two other bytes
    for s in (slot, other):
        w[GCAR + GCAR_STRIDE * s + 0x358] = (0x11 << 24) | (0x22 << 16) | (0x33 << 8) | 0x44 if s == slot else junk(s)
    if mode == 4:
        sc = SCORES + SCORE_STRIDE * slot
        w[sc] = 0x00010000 | (junk(1) & 0xFFFF)                  # active, no_bonus
        w[sc + 0x18] = count                                      # sequence count
        w[sc + 0x1C] = 5
        for i in range(0x20, 0x78, 4):
            w[sc + i] = junk(i)
        tr = TRICKS + TRICK_STRIDE * slot
        for i in range(0, TRICK_STRIDE, 4):
            if i == 0x5C:
                continue        # the one word of the 124-byte record the native StuntTrick (120 bytes) does not model: no code reads it, so no seed puts junk there
            w[tr + i] = junk(i + 7) if i else 0x00A0F00F
    if mode == 6:
        gc = GCAR + GCAR_STRIDE * slot
        for off in (0x384, 0x38C, 0x3A0, 0x3A4):
            w[gc + off] = junk(off)
        hb = HUD + HUD_STRIDE * slot
        for off in (0x104, 0x138, 0x144):
            w[hb + off] = junk(off + 1)
        lk = LOCK + LOCK_STRIDE * slot
        for off in (0, 4, 8, 12, 16, 0x108):
            w[lk + off] = junk(off + 2)
        w[MARK + (slot & ~3)] = 0x01020304
    kids = []
    if mode == 4 and clock_ok(clock):
        dst = TRICKS + TRICK_STRIDE * slot
        # stunt_abort clears the detector record through the ROM's memset (0x80002790): declared, the call is not a registry port of the reference
        # (twice when the combo has tricks: stunt_award, which stunt_abort runs first, ends by clearing the same record)
        for _ in range(1 + (count != 0)):
            kids.append(D_.kid(MEMSET, [dst, 0, TRICK_STRIDE], dst, [(dst + i, 0) for i in range(0, TRICK_STRIDE, 4)]))
    if mode == 6 and clock_ok(clock):
        kids.append(D_.kid(BATTLE_RESET, [slot], 0, battle_reset_chg(w, slot)))
    return {'args': [slot, flag], 'words': w, 'kids': kids}


def seeds(D):
    global _D
    _D = D
    out = []
    clocks = (0.0, 1.0, 4.9999995, 5.0, 5.0000005, 100.0, -1.0, 1.0e6)
    # the clock gate: below 5.0 nothing, from 5.0 the placement and the player record
    for c in clocks:
        out.append(seed(2, 0, c, 1, 1))
        out.append(seed(0, 3, c, 0, 1))
    for bits in (0x7FC00000, 0x7F800000, 0xFF800000, 0x80000000, 0xFFC00001):
        out.append(seed(1, 0, bits, 1, 1))
    # every slot, in the neutral modes
    for mode in (0, 1, 2, 3, 5, 7, 8, 0xFFFFFFFF):
        for slot in range(6):
            out.append(seed(slot, mode, 6.0, slot & 1, (slot >> 1) & 1, other=(slot + 1) % 6))
    # elimination rule and the flag
    for elim in (0, 1, 0x80, 0xFF):
        for flag in (0, 1, 0x10000, 0xFFFFFFFF):
            out.append(seed(4, 0, 9.0, elim, flag, other=0))
    # the stunt abort, the battle reset
    for slot in range(4):
        for count in (0, 1, 7):
            out.append(seed(slot, 4, 8.0, 0, 1, count=count, other=(slot + 1) % 4))
        for elim in (0, 1):
            out.append(seed(slot, 6, 8.0, elim, 1 - elim, other=(slot + 2) % 4))
    for c in (0.0, 4.9999995, 5.0):
        out.append(seed(1, 4, c, 0, 0, count=2, other=0))
        out.append(seed(1, 6, c, 1, 1, other=0))
    return out
