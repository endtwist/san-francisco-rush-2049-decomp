"""Seeds for race_go_start (0x800D60AC): no session calls it. When the game state word (0x801174B4) has bit 3 (8) or any of the bits 18 to 22 (mask 0x7C0000)
set, car_sounds_start (0x800D5E64, declared, one call per car record 0x8014A250 + 2056 * i for i below the signed byte num_cars at 0x80152744) runs;
rumble.enabled (byte 0x8011EAE4) is set to 1 unless bit 3 is set; running (s16, 0x801525F0) is set to 1. The sound start answers at once (the sfx
enable flag is clear in the harness image), so it declares no change. Game state words 0, each of the bits 0 to 31 alone, the masks 0x7C0000 and
0x7C0008, 8 with others, 0x800000 (just above the mask), 0x20000 (just below), all ones; car counts 0 to 6, and the negative bytes 0x80 and 0xFF
(no loop; more than 6 cars is a fault of the native code); prior rumble bytes 0, 1, 0x80 and 0xFF, prior running 0, 1, 0x7FFF and 0xFFFF, junk in
the bytes around them. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800D60AC, 'sym': b'race_go_start', 'ret': 'v', 'sp': 0x8081A000}
GSTATE, RUMBLE, RUNNING, NUMCARS = 0x801174B4, 0x8011EAE4, 0x801525F0, 0x80152744
CARS, STRIDE = 0x8014A250, 2056
SOUNDS = 0x800D5E64


def seed(D, gstate, ncars, rumble=0, running=0, junk=0x5A):
    w = {GSTATE: gstate & 0xFFFFFFFF,
         RUMBLE: ((rumble & 0xFF) << 24) | (junk << 16) | (junk << 8) | junk,
         RUNNING: ((running & 0xFFFF) << 16) | (junk << 8) | junk,
         NUMCARS: ((ncars & 0xFF) << 24) | (junk << 16) | (junk << 8) | junk}
    kids = []
    signed = ncars - 256 if ncars & 0x80 else ncars
    if gstate & (8 | 0x7C0000):
        kids = [D.kid(SOUNDS, [CARS + STRIDE * i], 0) for i in range(max(signed, 0))]
    return {'args': [], 'words': w, 'kids': kids}


def seeds(D):
    out = []
    states = [0, 8, 0x7C0000, 0x7C0008, 0x800000, 0x20000, 0xFFFFFFFF, 0x80000008, 0x800008, 0x40000, 0x80000, 0x100000, 0x200000, 0x400000]
    states += [1 << b for b in range(32)]
    for g in states:
        for n in (0, 1, 2, 4, 6):
            out.append(seed(D, g, n))
    for n in range(7):
        for g in (8, 0x40000, 0x7C0000, 0x10):
            out.append(seed(D, g, n, rumble=0x80, running=0xFFFF, junk=0xA5))
    for n in (0x80, 0xFF):
        for g in (0, 8, 0x7C0000, 0x80000):
            out.append(seed(D, g, n))
    for rumble in (0, 1, 0x80, 0xFF):
        for running in (0, 1, 0x7FFF, 0xFFFF):
            out.append(seed(D, 0x100000, 3, rumble, running))
            out.append(seed(D, 0x10, 3, rumble, running, junk=0))
    return out
