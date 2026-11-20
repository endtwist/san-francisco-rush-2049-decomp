"""Seeds for battle_apply_damage (0x8038D3A4): the 22 sessions never call it. Every branch: the target's car dead / alive, the same car,
the same team, armour on / off (flag bit 4 among other bits), health above / at / below the damage, health and damage across the halfword
wrap, a negative damage, the kill credit call (battle_kill_credit(source car, target car, 1)) with its arguments. Entry only; the reference
(the unconverted port) records the result (seed_cases.py)."""

TEMPLATE = {'addr': 0x8038D3A4, 'sym': b'game/battle/battle_apply_damage.c', 'ret': 'v', 'sp': 0x8081A000}
P = 0x80152818
PS = 0x3B8
CARS = 0x8014A250
CS = 0x808
TEAM = 0x8012E67C
KILL = 0x800C55E4


def seeds(D):
    out = []

    def one(si, ti, scar, tcar, dead, teams, flags, health, amount):
        w = {0x8011ED04: 0x01000000}      # image B resident (pp_ovl_flag_b): the reference's overlay dispatch

        def setb(addr, v):
            wa = addr & ~3
            sh = 24 - 8 * (addr & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | ((v & 0xFF) << sh)

        def seth(addr, v):
            wa = addr & ~3
            sh = 16 - 16 * ((addr >> 1) & 1)
            w[wa] = (w.get(wa, 0) & ~(0xFFFF << sh)) | ((v & 0xFFFF) << sh)

        sp, tp = P + si * PS, P + ti * PS
        setb(tp + 0x35B, tcar)
        setb(sp + 0x35B, scar)
        setb(CARS + (tcar & 0xFF if tcar < 6 else 0) * CS + 0x640, dead)
        for i, t in enumerate(teams):
            setb(TEAM + i, t)
        w[tp + 0x38C] = flags
        seth(tp + 0x386, health)
        seth(tp + 0x388, 0x1234)
        kids = []
        # the model of the original
        tc = tcar if tcar < 128 else tcar - 256
        sc = scar if scar < 128 else scar - 256
        if dead == 0 and sc != tc and teams[tc] != teams[sc]:
            amt = amount if amount < 2 ** 31 else amount - 2 ** 32
            if flags & 4:
                amt = int(__import__('struct').unpack('<f', __import__('struct').pack('<f', amt * __import__('struct').unpack('<f', b'\xcd\xcc\x4c\x3e')[0]))[0])
            hl = (health - amt)
            hl = ((hl + 0x8000) & 0xFFFF) - 0x8000
            if hl <= 0:
                kids.append(D.kid(KILL, [sc, tc, 1]))
        out.append({'args': [sp, tp, amount], 'words': w, 'kids': kids})

    teams_sets = [[0, 0, 1, 1], [0, 1, 0, 1], [0, 1, 2, 3], [1, 1, 1, 1]]
    # branch cases
    for dead in (0, 1, 5):
        for (scar, tcar) in ((0, 1), (1, 0), (2, 3), (1, 1), (0, 2), (3, 0)):
            for teams in teams_sets:
                for flags in (0, 4, 0x14, 0x3):
                    for health, amount in ((800, 100), (800, 800), (800, 801), (1, 1), (1, 0), (5, 50), (0, 1), (-5, 3), (32767, -1), (-32768, 1), (100, 40000), (800, -100)):
                        one(0, 1, scar, tcar, dead, teams, flags, health, amount & 0xFFFFFFFF)
    # records other than 0 and 1, the cars out of the car range of the first four (4 and 5)
    for si, ti in ((2, 3), (3, 2), (1, 0), (4, 5), (5, 4)):
        for (scar, tcar) in ((0, 1), (2, 3)):
            one(si, ti, scar, tcar, 0, [0, 0, 1, 1], 0, 800, 300)
            one(si, ti, scar, tcar, 0, [0, 0, 1, 1], 4, 5, 300)
    return out
