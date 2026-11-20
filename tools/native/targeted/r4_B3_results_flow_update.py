"""Seeds for results_flow_update (0x800F5F90): no session calls it (the sessions never reach the results screen's first frame). Every branch is
targeted: the game mode (0 to 6; modes 0, 2 and 3 start the name entry, mode 3 packs the circuit code), the sound option (song below 13 queues the
music volume, else not), the human count (0 to 4), which of the seven unlock tables of which player the recompute changes (none: the plain screen
mode, any: screen mode 1), the finished-place flag of the current player, the circuit race index against its limit, the profile's note word set or
clear, the high-score offset byte.
Entry only (seed_cases.py); the callee log follows the code's path. memcpy and memcmp are not listed (the native code does them directly,
dc-inline); snd_cmd_alloc is a direct callee (dc-direct) and is not listed either."""
import struct
import r2_b4_lib as L

TEMPLATE = {'addr': 0x800F5F90, 'sym': b'', 'ret': 'v'}

OPT_MUSIC, OPT_SONG = 0x80146114, 0x80146116          # bytes: music_volume at +0xC, song at +0xE of the word at 0x80146110 + ...
GAME_MODE, NUM_HUMANS, HHIGH, TRACK = 0x8014A110, 0x8014A108, 0x80152570, 0x8014978C
CUR, RACE_INDEX, RACE_LIMIT = 0x801543D4, 0x80154628, 0x80154640
CARS, PLAYERS = 0x80152818, 0x8014A118
UNL = [(0x80150DD8, 19), (0x80150E30, 13), (0x80150E88, 4), (0x80150EB8, 8), (0x80150ED8, 9), (0x80150F00, 5), (0x80150F40, 6)]
CONST = 0x80124600


def put8(w, a, v):
    base = a & ~3
    sh = 24 - 8 * (a & 3)
    w[base] = (w.get(base, 0) & ~(0xFF << sh) & 0xFFFFFFFF) | ((v & 0xFF) << sh)


def put16(w, a, v):
    put8(w, a, v >> 8)
    put8(w, a + 1, v)


def put32(w, a, v):
    w[a] = v & 0xFFFFFFFF


def get8(w, a):
    return (w.get(a & ~3, 0) >> (24 - 8 * (a & 3))) & 0xFF


def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def one(D, mode, song, vol, humans, change, cur, locked, race, limit, note, hhigh, track, seed):
    w = {}
    put32(w, GAME_MODE, mode)
    put8(w, OPT_MUSIC, vol)
    put8(w, OPT_SONG, song)
    put16(w, NUM_HUMANS, humans)
    put8(w, HHIGH, hhigh)
    put8(w, TRACK, track)
    put8(w, CUR, cur)
    put8(w, RACE_INDEX, race)
    put8(w, RACE_LIMIT, limit)
    put32(w, CONST, struct.unpack('>I', struct.pack('>f', 0.5))[0])
    # the unlock tables: a pattern, and the snapshot is taken from it
    for t, (base, size) in enumerate(UNL):
        for b in range(size * 4):
            put8(w, base + b, (seed * 7 + t * 31 + b * 5) & 0x7F)
    # the finished places and finish times of the six cars
    for c in range(6):
        put8(w, CARS + 952 * c + 238, (c + seed) % 6)
        put8(w, CARS + 952 * c + 239, locked if c == cur else 1)
        put32(w, CARS + 952 * c + 240, struct.unpack('>I', struct.pack('>f', 61.25 + c))[0])
    # the profile handle chain of the current player: players[cur].handle -> default_car[cur] -> slot record -> note word at +8
    handle = 0x80146150 + 4 * (cur & 3)
    slot = 0x801391F8 + 48 * (cur & 3)
    put32(w, PLAYERS + 76 * (cur & 3) + 72, handle)
    put32(w, handle, slot)
    put32(w, slot + 8, 0x80144C60 if note else 0)
    kids = [D.kid(0x80007270, [0x80142728, 0, 1], 0), D.kid(0x800075E0, [0x80142728, 0, 0], 0), D.kid(0x800075E0, [0x801427A8, 0x80142DD8, 0], 0)]
    # the slot returned by the direct snd_cmd_alloc is whatever the reference's pool gives; the send's argument is checked by the reference, not declared
    kids = [kids[0]]
    kids_after_alloc = [D.kid(0x800075E0, [0x80142728, 0, 0], 0)]
    return w, kids, kids_after_alloc


def seeds(D):
    L.use_sp(0x800F5F90)
    out = []
    n = 0
    for mode in range(7):
        for song in (5, 12, 13, 20):
            for humans in (0, 1, 2, 4):
                for change in (None, (0, 0), (1, 1), (3, 0), (6, 3), (2, 2), (4, 1), (5, 0)):
                    # the cross product is large; take a deterministic, covering subset
                    n += 1
                    if (n * 2654435761) % 11 > 1:
                        continue
                    cur = n % 4
                    locked = (n >> 1) % 2
                    race = (n % 5) if mode == 3 else 0
                    limit = 3 if (n // 3) % 2 else 6
                    note = (n >> 2) % 2 == 0
                    out.append(dict(mode=mode, song=song, vol=(n * 3) % 11, humans=humans, change=change, cur=cur, locked=locked, race=race,
                                    limit=limit, note=note, hhigh=n % 2, track=n % 7, seed=n))
    return [build(D, **p) for p in out]


def build(D, mode, song, vol, humans, change, cur, locked, race, limit, note, hhigh, track, seed):
    w, _, _ = one(D, mode, song, vol, humans, change, cur, locked, race, limit, note, hhigh, track, seed)
    kids = [D.kid(0x80007270, [0x80142728, 0, 1], 0)]
    # snd_cmd_alloc is direct (not listed); the two sends follow it
    SLOT = 0x80142DD8
    kids += [D.kid(0x800075E0, [0x80142728, 0, 0], 0), D.kid(0x800075E0, [0x801427A8, SLOT, 0], 0)]
    if song < 13:
        kids.append(D.kid(0x800C9194, [5, 1], 0))
        blend = f32(f32(vol) / f32(10.0))
        kids.append(L.kid_args(D, 0x800C9210, [('f', blend), ('f', 0.5), ('i', 1), ('i', 0)]))
    kids.append(D.kid(0x800F5EF8, [], 0))
    if mode == 3 and locked:
        kids.append(D.kid(0x800F45F8, [0x8081A000 - 16, struct.unpack('>I', struct.pack('>f', 61.25 + cur))[0]], 0,
                          [(RACE_INDEX, ((race - 1) & 0xFF) << 24)]))
        if note == 0 and False:
            pass
        if (not note) and race < limit - 1:
            kids.append(D.kid(0x800F42C8, [0x80143EF0], 0))
    # unl_recompute rewrites the tables: `change` = (table, player) whose first byte it alters
    chg = []
    if change is not None:
        t, p = change
        base, size = UNL[t]
        a = base + size * p
        v = get8(w, a)
        nw = dict(w)
        put8(nw, a, v ^ 0x55)
        chg.append((a & ~3, nw[a & ~3]))
    kids.append(D.kid(0x800F2A28, [], 0, chg))
    if mode in (0, 2, 3):
        kids.append(D.kid(0x800F2888, [], 0))
    kids.append(D.kid(0x800B6138, [], 0))
    changed = change is not None and change[1] < humans
    if changed:
        kids.append(D.kid(0x800F1210, [1], 0))
    else:
        ready = mode == 3 and locked and (not note) and race < limit - 1
        if ready:
            kids.append(D.kid(0x800F1210, [2], 0))
        elif mode in (0, 3, 2):
            kids.append(D.kid(0x800F1210, [3], 0))
        else:
            kids.append(D.kid(0x800F1114, [], 0))
    return {'args': [], 'words': w, 'kids': kids}
