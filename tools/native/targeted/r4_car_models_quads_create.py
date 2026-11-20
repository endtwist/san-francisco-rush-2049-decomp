"""Seeds for car_models_quads_create (0x800B1B48): the sessions' calls have every car in game, one or two humans and no slot of kind 6. The seeds state the cars
in game (every pattern of the six), the number of humans (0..4), the slot kinds (6 or not), the game mode (6: team colours), the player count, the game-state
bit 256, the team and colour tables, the two texture indexes and the race clock, with the callee log the function makes for them: car_model_build and
car_scene_slots_init of every car in game, then one prim_alloc for the main record of each and one per other player for the peer records (the returned records
are 88 bytes apart from the pool base; the colour of a peer is a word of the function's own frame, a stack address). Entry only; the reference records the result
(seed_cases.py)."""
import glob
import os
import random
import dcc_lib as D

TEMPLATE = {'addr': 0x800B1B48, 'sym': b'car_models_quads_create', 'ret': 'v', 'sp': 0x8081A000}
CARS = 0x8014A250
IN_GAME = 1992
HUMANS = 0x8014A108
GAME_MODE = 0x8014A110
NPLAYERS = 0x80151AD0
GSTATE = 0x801174B4
SLOTS = 0x80153E88
TEAMS = 0x8012E67C
COLOURS = 0x8011B558
TEXTURES = 0x80161374
CLOCK = 0x801543CC
SHADOW = 0x8011AD8C
POOL = 0x8015B268
STACK_COLOUR = 0x80800F00


def template():
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '800B1B48.dcc'))):
        if '/perturbed/' in f or '/targeted/' in f:
            continue
        for c in D.read(f):
            return c
    raise SystemExit('no recorded call of car_models_quads_create')


def seeds(_):
    t = template()
    base = {(w[0] | 0x80000000): w[1] for w in t['w']}
    k0 = [k for k in t['kids'] if len(k['args']) == 3][0]['addr']
    k1 = [k for k in t['kids'] if len(k['args']) == 1][0]['addr']
    k2 = [k for k in t['kids'] if len(k['args']) == 6][0]['addr']
    rnd = random.Random(2049)
    out = []

    def one(mask, humans, kinds, mode, nplayers, bit256, teams, clock, tex):
        words = dict(base)
        kids = []
        for i in range(6):
            words[CARS + 2056 * i + IN_GAME] = (1 if mask >> i & 1 else 0) << 16
        words[HUMANS] = humans << 16
        words[GAME_MODE] = mode
        words[NPLAYERS] = nplayers << 16
        words[GSTATE] = (words.get(GSTATE, 0) & ~256) | (256 if bit256 else 0)
        kind = [kinds[i % len(kinds)] if i < 4 else 0 for i in range(8)]     # a human slot is one of the first four
        for i in range(8):
            a = SLOTS + 8 * i + 4
            words[a] = (words.get(a, 0) & 0xFFFFFF00) | (kind[i] & 0xFF)
        words[TEAMS] = teams
        for k in range(4):
            words[COLOURS + 4 * k] = rnd.getrandbits(32)
        words[TEXTURES] = tex
        words[CLOCK] = clock
        words[SHADOW] = rnd.getrandbits(32)
        pool = 0
        for i in range(6):
            if mask >> i & 1:
                kids.append(D.kid(k0, [i, 15, 1], 0))
                kids.append(D.kid(k1, [i], 0))
        for i in range(6):
            if not mask >> i & 1:
                continue
            kids.append(D.kid(k2, [4, 0x8011AD90, tex >> 16, SHADOW, ((1 if bit256 else 15) | 33280), 1], POOL + 88 * pool))
            pool += 1
            if humans < 2 or kind[i] != 6:
                continue
            for j in range(nplayers):
                if i == j:
                    continue
                f = (1 << j) | (12800 if mode == 6 else 4608)
                kids.append(D.kid(k2, [4, 0x8011AD90, tex & 0xFFFF, STACK_COLOUR, f, 1], POOL + 88 * pool))
                pool += 1
        return {'args': [], 'words': words, 'kids': kids}

    for mask in (0b111111, 0b000001, 0b000011, 0b001010, 0b110000, 0b101101, 0b000000, 0b000111, 0b011110):
        for humans in (0, 1, 2, 3, 4):
            for mode in (0, 6, 3):
                for kinds in ((6,), (0,), (6, 0, 6, 0)):
                    for nplayers in (1, 2, 4):
                        if rnd.random() < 0.55:
                            continue
                        out.append(one(mask, humans, kinds, mode, nplayers, rnd.randrange(2), rnd.getrandbits(32) & 0x03030303,
                                       rnd.getrandbits(32) & 0x7FFFFFFF, (rnd.randrange(50) << 16) | rnd.randrange(50)))
    return out
