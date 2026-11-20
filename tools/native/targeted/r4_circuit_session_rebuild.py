"""Seeds for circuit_session_rebuild (0x800F34D8): the sessions' one call is a mode 0 circuit of one player with no saved scores. The seeds state the local
player's profile chain (the slot word of players[current].handle_48 -> object -> +44 handle -> the profile), the session record of the profile (flag, mode 0..3,
race limit, seed, 54 result bytes), the number of humans (1..4), the player's controller port (0..3, the saved scores and race counts of the port), the
current player (0..3), the full-game flag at 0x80156994, the opponents' skill table, the result scale, the track counts, the two random bounds of every mode and
the counts of the schedule. Table values are made up (values in a range the code can use). Entry only; the reference records the result (seed_cases.py)."""
import glob
import os
import random
import dcc_lib as D

TEMPLATE = {'addr': 0x800F34D8, 'sym': b'circuit_session_rebuild', 'ret': 'v', 'sp': 0x8081A000}
CUR = 0x801543D4
HUMANS = 0x8014A108
PLAYERS = 0x8014A118
FULL = 0x80156994
SCALE = 0x8011176C
MODES = 0x80111784
LO_A = 0x80111794
LO_B = 0x801117A4
SKILLS = 0x801117C4
COUNTS = 0x80154FD0
PORT_N = 0x80155140
PORT_S = 0x80155148
RACERS = 0x80154450
SLOT = 0x80146150
OBJECT = 0x801391F8
HANDLE = 0x801392F0
PROFILE = 0x8013A028
INFO = PROFILE + 1780


def template():
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '800F34D8.dcc'))):
        if '/perturbed/' in f or '/targeted/' in f:
            continue
        for c in D.read(f):
            return c
    raise SystemExit('no recorded call of circuit_session_rebuild')


def put_byte(words, addr, v):
    a = addr & ~3
    sh = 24 - 8 * (addr & 3)
    words[a] = (words.get(a, 0) & ~(0xFF << sh) & 0xFFFFFFFF) | ((v & 0xFF) << sh)


def put_half(words, addr, v):
    put_byte(words, addr, v >> 8)
    put_byte(words, addr + 1, v)


def seeds(_):
    t = template()
    base = {(w[0] | 0x80000000): w[1] for w in t['w']}
    rnd = random.Random(2049)
    out = []

    def one(humans, cur, port, mode, flag, lim, full, counts_mode, bits_kind):
        words = dict(base)
        words[HUMANS] = humans << 16
        put_byte(words, CUR, cur)
        # the player record: port at +1, the slot word at +72 (handle_48)
        rec = PLAYERS + 76 * cur
        put_byte(words, rec + 1, port)
        words[rec + 72] = SLOT + 4 * cur
        words[SLOT + 4 * cur] = OBJECT
        words[OBJECT + 44] = HANDLE
        words[HANDLE] = PROFILE
        # the session record at profile +1780: checksum, flag (+6), mode (+8), limit (+9), seed (+12), result bits (+20, 54 bytes)
        words[INFO] = rnd.getrandbits(32)
        words[INFO + 4] = rnd.getrandbits(32) & 0xFFFF00FF | (flag << 8)
        put_byte(words, INFO + 6, flag)
        put_byte(words, INFO + 8, mode)
        put_byte(words, INFO + 9, lim)
        words[INFO + 12] = rnd.getrandbits(32)
        for k in range(54):
            if bits_kind == 0:
                v = rnd.getrandbits(8)
            elif bits_kind == 1:
                v = 0xFF
            else:
                v = 0x00
            put_byte(words, INFO + 20 + k, v)
        full_word = words.get(FULL, 0) & 0x00FFFFFF
        words[FULL] = full_word | (full << 24)
        # tables: the result scale, the track counts, the bounds of the two random choices, the skill table
        for k, v in enumerate((10, 7, 5, 3, 2, 1)):
            words[SCALE + 4 * k] = v
        for k, v in enumerate((4, 5, 6, 6)):
            words[MODES + 4 * k] = v
        for k in range(4):
            words[LO_A + 4 * k] = (0, 4, 7, 9)[k]
            words[LO_B + 4 * k] = (0, 1, 2, 2)[k]
        for k in range(60):
            words[SKILLS + 4 * k] = rnd.randrange(0, 6)
        for k in range(2):
            words[COUNTS + 4 * k] = 0 if counts_mode == 0 else rnd.getrandbits(32) & 0x04040404
        for p in range(4):
            words[PORT_N + 4 * (p // 4)] = words.get(PORT_N, 0)
        put_byte(words, PORT_N + port, rnd.randrange(0, 7) if flag else 0)
        for k in range(6):
            put_half(words, PORT_S + port * 12 + 2 * k, rnd.randrange(0, 80))
        for k in range(114):
            words[RACERS + 4 * k] = rnd.getrandbits(32) if counts_mode else 0
        return {'args': [], 'words': words, 'kids': []}

    for humans in (1, 2, 3, 4):
        for mode in (0, 1, 2, 3):
            for flag in (0, 1):
                for full in (0, 1):
                    for lim in (0, 1, 3, 7, 12, 24):
                        if rnd.random() < 0.35:
                            continue
                        out.append(one(humans, rnd.randrange(4), rnd.randrange(4), mode, flag, lim, full,
                                       rnd.randrange(2), rnd.randrange(3)))
    # every mode 3 schedule with the long limit, the track counts reaching their bound
    for k in range(60):
        out.append(one(rnd.choice((1, 2)), rnd.randrange(4), rnd.randrange(4), 3, rnd.randrange(2), rnd.choice((12, 24, 23)), rnd.randrange(2), 1,
                       rnd.randrange(3)))
    return out
