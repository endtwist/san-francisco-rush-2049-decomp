"""Seeds for track_coin_mark_collected (0x800F7C20): no session calls it. The template is a recorded call of player_coin_count (DC_CASES), whose words
hold a player with a profile chain (slot -> object -> resource handle -> the 0x810-byte profile). A seed sets the track mode (0..5 the track
records with their two coin fields, 14..17 the stunt records, their limits 5/6, 13/14, 17/18 and -1), the bit (0, 15, 16, 31, 32), the game state bit 3
(the early return), the player with a handle (its object, with and without a resource handle: the commit call profile_coins_commit(handle, mode)) and
without one (the default slot of the player's selector), and a profile whose coin halfwords start at zero or at a pattern. Entry only; the reference
records the result (seed_cases.py)."""
import glob
import os
import r2_b4_player_coin_count as T
import dcc_lib as D

TEMPLATE = {'addr': 0x800F7C20, 'sym': b'track_coin_mark_collected', 'ret': 'v', 'sp': 0x8081A000}
TRACK = 0x8014978C
GSTATE = 0x801174B4
PLAYERS = 0x8014A118
SLOTS = 0x80146150
COMMIT = 0x800CD798


def seeds(_):
    t = T.template()
    base = {(w[0] | 0x80000000): w[1] for w in t['w']}
    handle = base[PLAYERS + 72]
    obj = base[handle]
    res = base[obj + 44]
    fields = base[res]
    out = []

    def one(mode, bit, index=0, nores=False, nohandle=False, selector=1, gstate=0, pattern=False):
        words = dict(base)
        words[TRACK] = (mode & 0xFF) << 24
        words[GSTATE] = gstate
        p = PLAYERS + 76 * index
        words[p] = selector << 16
        if nohandle:
            words[p + 72] = 0
            words[SLOTS + 4 * selector] = obj
        else:
            words[p + 72] = handle
        if nores:
            words[obj + 44] = 0
        for m in range(12):
            words[fields + 140 + 96 * m + 0x5C] = ((0x0F0F ^ (m * 0x1111)) if pattern else 0) << 16
        for m in range(4):
            words[fields + 1292 + 64 * m + 0x3C] = ((0x00F0 ^ (m * 0x0101)) if pattern else 0) << 16
        kids = []
        commit = gstate & 8 == 0 and not nohandle and (0 <= mode < 6 and not nores or 14 <= mode < 18)
        if commit:
            kids.append(D.kid(COMMIT, [handle, mode], 0))
        return {'args': [index, bit], 'words': words, 'kids': kids}

    for mode in (0, 1, 3, 5, 6, 13, 14, 15, 17, 18, -1):
        for bit in (0, 5, 15, 16, 31, 32):
            out.append(one(mode, bit))
            out.append(one(mode, bit, pattern=True))
    for mode in (0, 4, 14, 17):
        out.append(one(mode, 3, gstate=8))
    for mode in (0, 4, 5):
        out.append(one(mode, 3, nores=True))
        out.append(one(mode, 3, nores=True, pattern=True))
    for index, sel in ((1, 0), (2, 2), (3, 3)):
        for mode in (0, 5, 14, 17):
            out.append(one(mode, 7, index=index, nohandle=True, selector=sel))
            out.append(one(mode, 31, index=index, nohandle=True, selector=sel, pattern=True))
    return out
