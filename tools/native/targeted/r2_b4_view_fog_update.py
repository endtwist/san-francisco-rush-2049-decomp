"""Seeds for view_fog_update (0x800AB18C): all 157 recorded calls have the selector byte (0x8013F1D8) at 0, which skips the whole body, and the
retail data holds only null pointers in the per-track region table (0x8011E76C), so the tables and the region search are targeted cases.
The tables are synthetic values (not the ROM's): the s16 run at 0x8011E7F0 (fog distance by num_humans * 4 + sel, the near clip 16 words on),
the f32 run at 0x8011E7A8; the regions are lists of 12-byte records ended by a zero radius at 0x80700000. Entry only (seed_cases.py)."""
import r2_b4_lib as L

TEMPLATE = {'addr': 0x800AB18C, 'sym': b'', 'ret': 'v'}
SEL, NUMH, TRACK, FOGV = 0x8013F1D8, 0x8014A108, 0x8014978C, 0x80151AA0
CLIP, FTAB, RTAB = 0x8011E7F0, 0x8011E7A8, 0x8011E76C
VIEWS = 0x8017A510
POS = 0x80150B94                    # views[0].pos_24
LIST = 0x80700000

# synthetic tables: w[i] for the 36 s16 words, f[i] for the 18 floats
W = [2000 - 37 * i + (i % 5) * 11 for i in range(36)]
F = [1800.0 - 25.0 * i for i in range(18)]


def pack16(words, addr, vals):
    """s16 values at addr, addr + 2, ... into the big-endian words of `words`"""
    for i, v in enumerate(vals):
        a = addr + 2 * i
        w = a & ~3
        cur = words.get(w, 0)
        sh = 16 if (a & 2) == 0 else 0
        cur = (cur & ~(0xFFFF << sh)) | ((v & 0xFFFF) << sh)
        words[w] = cur


def base(sel, nh, track, index=0, fog=0.0, near=0, far=0, posx=100.0, posz=200.0, regions=None, fogv=0.0):
    words = {SEL: (sel & 0xFF) << 24, NUMH: (nh & 0xFFFF) << 16, TRACK: (track & 0xFF) << 24, FOGV: L.fb(fogv)}
    pack16(words, CLIP, W)
    for i, f in enumerate(F):
        words[FTAB + 4 * i] = L.fb(f)
    v = VIEWS + 72 * index
    words[v + 0x3C] = L.fb(fog)
    words[v + 0x40] = ((near & 0xFFFF) << 16) | (far & 0xFFFF)
    posaddr = POS
    words[posaddr] = L.fb(posx)
    words[posaddr + 4] = L.fb(5.0)
    words[posaddr + 8] = L.fb(posz)
    if regions is not None:
        words[RTAB + 4 * track] = LIST
        vals = []
        for (x, z, rad, nc, fc, fg) in regions:
            vals += [x, z, rad, nc, fc, fg]
        vals += [0, 0, 0, 0, 0, 0]
        pack16(words, LIST, vals)
    return {'args': [index, posaddr], 'words': words, 'kids': []}


def seeds(D):
    L.use_sp(0x800AB18C)
    out = []
    # the tables: every num_humans 0..3 with every sel 1..3 (and sel 0: nothing), num_humans 4 for sel 0..1; the other views
    for nh in range(0, 4):
        for sel in range(0, 4):
            out.append(base(sel, nh, 0, index=sel % 4))
    for sel in (0, 1):
        out.append(base(sel, 4, 1, index=3))
    out.append(base(-1, 1, 0))                                # a negative selector is out of the table: not a case (dropped below)
    # the region search, nh = 1, sel = 2: fog distance F = W[6]; the near clip table word W[16 + 6]
    row = 1 * 4 + 2
    Fd, Nr = W[row], W[16 + row]
    # one region at x = 100 + dx, z = 200 (the position), different radii around F
    for radius in (Fd + 200, Fd, Fd - 1, 300):
        for dx in (0, 1, 50, radius - 2, radius - 1, radius, radius + 1):
            out.append(base(2, 1, 0, posx=100.0 + dx, regions=[(100, 200, radius, 120, 400, 300)]))
    # radius above F: the closest distance against F - region fog
    for dxd in (Fd - 300 - 2, Fd - 300 - 1, Fd - 300, Fd - 300 + 1, Fd - 299):
        out.append(base(2, 1, 0, posx=100.0 + dxd, regions=[(100, 200, Fd + 500, 120, 400, 300)]))
    # near clip against far clip - 4 (the clamp): near above far
    for nc, fc in ((990, 500), (400, 500), (496, 500), (497, 500), (498, 505)):
        for dx in (0, 150, 400):
            out.append(base(2, 1, 0, posx=100.0 + dx, regions=[(100, 200, 800, nc, fc, 300)]))
    # several regions: the nearest wins, a tie keeps the first, an outer one is not chosen
    out.append(base(2, 1, 0, posx=130.0, regions=[(100, 200, 800, 120, 400, 300), (130, 200, 800, 130, 410, 310)]))
    out.append(base(2, 1, 0, posx=130.0, regions=[(130, 200, 800, 130, 410, 310), (100, 200, 800, 120, 400, 300)]))
    out.append(base(2, 1, 0, posx=130.0, regions=[(100, 200, 800, 120, 400, 300), (160, 200, 800, 130, 410, 310)]))
    out.append(base(2, 1, 0, posx=130.0, regions=[(100, 200, 20, 120, 400, 300), (400, 200, 800, 130, 410, 310), (130, 230, 800, 140, 420, 320)]))
    # z and fractional positions (the distance is truncated), negative coordinates
    for pz in (200.0, 230.5, 169.5):
        for px in (100.0, 99.5, 130.75):
            out.append(base(2, 1, 0, posx=px, posz=pz, regions=[(100, 200, 90, 120, 400, 300)]))
    out.append(base(2, 1, 0, posx=-50.0, posz=-60.0, regions=[(-100, -100, 100, 120, 400, 300)]))
    # region lists on other tracks, another sel / num_humans, another view
    for track in (0, 7, 14):
        out.append(base(1, 2, track, index=2, posx=100.0, regions=[(100, 200, 700, 120, 400, 300)]))
    out.append(base(3, 3, 5, index=1, posx=140.0, regions=[(100, 200, 700, 120, 400, 300)]))
    return out
