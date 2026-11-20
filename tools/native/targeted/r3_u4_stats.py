"""Shared scene of the round 3 U4 seeds for the race-end statistics functions (stunt_stats_add, profile_battle_stats_accumulate,
profile_obstacle_stats_accumulate, race_distance_stats_commit): the player table (0x8014A118, 76 bytes each: car index byte +0, port byte +1,
counter halfword +64, profile handle +72), the human count (0x8014A108), the track index (0x8014978C), the profile handle entries at 0x80146150 (word:
the slot record) with the chain slot -> data link -> block of r3_u4_prof (the block is the note image), and the byte patterns of the statistics records.
The seeds state only the entry; the reference port records the result (seed_cases.py)."""
import struct
import r3_u4_prof as P

PLAYERS, NUM, TRACK, DEFAULT_CAR, HHIGH = 0x8014A118, 0x8014A108, 0x8014978C, 0x80146150, 0x80152570
GAME_CAR, STATS_COMMIT = 0x80152818, 0x800CD8EC
SLOTS, DATA_REFS, BODIES = 0x801391F8, 0x801392F0, 0x8013A028
put = P.put


def body(i):
    return BODIES + 2064 * i


def bput(w, off, v, n):
    """the same big-endian value at offset `off` of the four bodies"""
    for i in range(4):
        put(w, body(i) + off, v, n)


def bfill(w, off, n, salt, mul):
    for i in range(4):
        fill(w, body(i) + off, n, salt + i, mul)


def f32(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def scene(n, mode, salt, handles=(1, 1, 1, 1), loaded=(1, 1, 1, 1)):
    """-> words. n human players; player i has its profile handle already set (handles[i]) to default_car[i] or unset (0, the function points it at
    default_car[port]); loaded[i]: the profile of default_car[i] has a data link (else the function returns at that player)"""
    w = {}
    put(w, NUM, n, 2)
    put(w, TRACK, mode & 0xFF, 1)
    for i in range(4):
        rec = PLAYERS + 76 * i
        put(w, rec, i, 1)                                             # car index byte +0: the car of the player is game_car[i]
        put(w, rec + 1, i, 1)                                         # the port (default_car entry of an unset handle)
        put(w, rec + 64, 3 + 5 * i + salt, 2)                         # the counter halfword
        put(w, rec + 72, DEFAULT_CAR + 4 * i if handles[i] else 0, 4)
    # profile chains as the game builds them (profile_slots_init): default_car[i] -> slot record 0x801391F8 + 48 i -> data handle 0x801392F0 + 4 i
    # -> body 0x8013A028 + 2064 i (the note image)
    for i in range(4):
        slot = SLOTS + 48 * i
        put(w, DEFAULT_CAR + 4 * i, slot, 4)
        put(w, slot + 8, P.POOL_H + 4 * 3, 4)
        put(w, slot + 44, DATA_REFS + 4 * i if loaded[i] else 0, 4)
        put(w, DATA_REFS + 4 * i, body(i), 4)
        for off in range(0x1C, P.LEN):
            put(w, body(i) + off, (off * 7 + salt * 13 + i * 5 + (off >> 3) * 3) & 0xFF, 1)
    return w


def kids(D, used):
    return [D.kid(STATS_COMMIT, [h, m]) for h, m in used]


def fill(w, addr, n, salt, mul=37):
    """n bytes of a salted pattern at addr (big-endian bytes as the note stores them / words of the globals)"""
    for i in range(n):
        put(w, addr + i, (i * mul + salt * 29 + 7) & 0xFF, 1)


def cars(w, salt):
    """the six car records: race time (+0xF0), odometer (+0x108), the eligible byte (+0xEF)"""
    for i in range(6):
        c = GAME_CAR + 952 * i
        w[c + 0xF0] = f32(60.0 + 7.5 * i + salt)
        w[c + 0x108] = f32(5280.0 * (i + 1) + 1000.0 * salt)
        put(w, c + 0xEF, 1, 1)
