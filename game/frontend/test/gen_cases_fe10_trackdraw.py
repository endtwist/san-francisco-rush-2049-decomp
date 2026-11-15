# gen_cases_fe10_trackdraw.py — cases of gamecore/frontend/fe10_trackdraw.c; exec'd by gen_cases_fe10.py with its
# globals (case, d, out).
#
# The SELECT TRACK UI draw callbacks 0x803AE63C (tdbox), 0x803AE940 (tdarrow), 0x803AECE4 (tdtext), called by the
# UI element walker with a0 = the element E. The elements are found in each dump by their callback pointer (E+0x28).
# Base states: the load10 emulator captures dumps/load10/emu/*_track.bin.gz (SELECT TRACK on screen, 31 runs: every
# venue, 9 / 5 / 4 / 2 visible rows) and the front-end lane's fixture track.bin.gz. Designed perturbations: the row
# records' eased floats (+8, +0x548) on both sides of every rodata limit, their alpha bytes (0 / 1 / 0xFF), the id
# word's nibbles (kind, row, part, table column), the hidden flag inputs (shown 0x803B7714, top row / row count,
# 0x803BA908), element sizes with negative halves, option bytes of every value row (0x80146108+), the row-kind table
# with every kind 0..20 (and out of range), mode 3, attract / venue 5 for the extra label, the 0x800BEA30 pulse.
# Every callee runs as ROM code (no stubs needed: none waits on a message queue). The text layer's cases open the
# display-list cursor 0x80149438 on a free page (0x807E0000; 0 in the captures, which are taken between frames).
import gzip as _gz, os as _os, struct as _st

_TDROOT = _os.environ.get('DUMPS') or _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '..', '..', '..', 'dumps')
_TDCACHE = {}


def _td_mem(path):
    if path not in _TDCACHE:
        p = path.replace('${DUMPS}', _TDROOT)
        try:
            b = _gz.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
        except OSError:
            b = b''
        # de-swap (the boot entry 0x80000400 starts 0x3C088003)
        if b[0x400:0x404] == bytes.fromhex('3C088003')[::-1]:
            a = bytearray(b)
            for i in range(0, len(a) - 3, 4):
                a[i:i + 4] = a[i:i + 4][::-1]
            b = bytes(a)
        _TDCACHE[path] = b
    return _TDCACHE[path]


def _td_elems(path, cb):
    """element addresses E (E+0x28 == cb) in the UI element area 0x80146000..0x80147000"""
    b = _td_mem(path)
    r = []
    if not b:
        return r
    pat = _st.pack('>I', cb)
    i = 0x146000
    while True:
        i = b.find(pat, i, 0x147000)
        if i < 0:
            break
        if i % 4 == 0:
            r.append(0x80000000 + i - 0x28)
        i += 4
    return r


def _td_u32(path, a):
    b = _td_mem(path)
    return _st.unpack('>I', b[a & 0x1FFFFFFF:(a & 0x1FFFFFFF) + 4])[0] if b else 0


GFXDL = (0x80149438, 4, 0x807E0000)   # the display-list cursor (0 in the captures, between frames): a free page


def tdc(fn, dump, e, pokes=None, note=''):
    if fn == 'tdtext':
        # the text layer appends to the frame's display list: the walker runs while it is open
        pokes = [GFXDL] + list(pokes or [])
    if fn == 'tdarrow' and pokes is not None:
        # the arrows are hidden while 0x803B7714 == 1 (the captures): shown 0 unless the case sets it
        pokes = [(0x803B7714, 4, 0)] + list(pokes)
    case(fn, 'fx:track', args=[e], pokes=pokes, note=note)
    out[-1] = out[-1].replace(d('fx:track'), dump, 1)


def F(x):
    return _st.unpack('>I', _st.pack('>f', x))[0]


TDUMPS = ['${DUMPS}/load10/emu/%s_track.bin.gz' % n for n in
          ['c%02d' % i for i in range(1, 13)] + ['v%02d' % i for i in range(19)] + ['x00']]
TFIX = '${DUMPS}/../gamecore/frontend/fixtures/track.bin.gz'
C02 = TDUMPS[1]
V06 = '${DUMPS}/load10/emu/v06_track.bin.gz'
V05 = '${DUMPS}/load10/emu/v05_track.bin.gz'
V18 = '${DUMPS}/load10/emu/v18_track.bin.gz'
SHOWN, TOP, NROWS, CURS, KINDT, SEL = 0x803B7714, 0x803BA878, 0x803BA898, 0x803BA85A, 0x803BA8B0, 0x803BA908
REC = lambda k: 0x803B6B14 + 64 * k
OPT = 0x80146108
ATTR, VENUE, MODE = 0x80156994, 0x8014978C, 0x8014A110
PULSE = 0x8017A630

# ---- as captured: every element of every callback in every dump ---------------------------------------------------
for dump in TDUMPS + [TFIX]:
    for e in _td_elems(dump, 0x803AE63C):
        tdc('tdbox', dump, e, note='as captured')
    for e in _td_elems(dump, 0x803AE940):
        tdc('tdarrow', dump, e, note='as captured')
    for e in _td_elems(dump, 0x803AECE4):
        tdc('tdtext', dump, e, note='as captured')

# ---- tdbox: the venue-model box -----------------------------------------------------------------------------------
BOXE = _td_elems(C02, 0x803AE63C)
B0 = BOXE[0] if BOXE else 0x80146210
K = [0.6981316804885864, 2.4434609413146973, 1.5707963705062866]
FV = [0.0, 0.6981316804885864, 0.7, 1.5, 1.5707963705062866, 1.6, 2.4434609413146973, 2.0, 3.0, -1.0]
for idhi in (0xE, 0xF, 0x12, 0x13, 0x5, 0x0):
    for lo in (0, 1, 2):
        for f in FV:
            for al in (0, 1, 0xFF):
                if (f in (0.7, 3.0, -1.0) or al == 1) and lo == 2:
                    continue
                tdc('tdbox', C02, B0, pokes=[(B0 + 0x2C, 4, (idhi << 16) | lo), (REC(idhi) + 0x548, 4, F(f)), (REC(idhi) + 0x57C, 1, al), (B0 + 0x1A, 1, 0x55)],
                    note='box row %X kind %d f548 %g alpha %X' % (idhi, lo, f, al))
# negative sizes (the halves' rounding), the option bytes negative / large (the divisions)
for idhi, ob in ((0xE, 0x8013F1D8), (0xF, 0x80142726), (0x12, 0x80152030), (0x13, 0x80150EFC)):
    for w, h in ((0x40, 0x20), (-0x41, -0x23), (-3, -1), (1, 3), (0, 0), (0x7FFF, -0x8000)):
        for b in (0, 1, 3, -1, -7, 0x7F, -0x80):
            tdc('tdbox', C02, B0, pokes=[(B0 + 0x2C, 4, (idhi << 16) | 1), (B0 + 0x14, 2, w), (B0 + 0x16, 2, h), (ob, 1, b),
                                         (REC(idhi) + 0x548, 4, F(3.0)), (REC(idhi) + 0x57C, 1, 0x80), (B0 + 0x1A, 1, 0)],
                note='box %X size %d x %d option %d' % (idhi, w, h, b))
# hidden: flag already set (0x80094F88 returns it), not yet
for hid in (0, 1, 0x80):
    for f in (1.0, 3.0):
        tdc('tdbox', C02, B0, pokes=[(B0 + 0x1A, 1, hid), (REC(0x12) + 0x548, 4, F(f)), (REC(0x12) + 0x57C, 1, 0), (B0 + 0x2C, 4, 0x120001)],
            note='box hidden byte %X f %g' % (hid, f))
# distinct position words of the screen camera / record vector (0x800A6244 result)
for v in (0x40000000, 0xC2000000, 0x43200000):
    tdc('tdbox', C02, B0, pokes=[(REC(0x12) + 0x570, 4, v), (REC(0x12) + 0x574, 4, 0x41200000), (B0 + 0x2C, 4, 0x120000), (REC(0x12) + 0x548, 4, F(3.0)), (REC(0x12) + 0x57C, 1, 0x40)],
        note='box record position %X' % v)

# ---- tdarrow: arrows / markers -------------------------------------------------------------------------------------
ARRE = _td_elems(C02, 0x803AE940)
A0 = ARRE[0] if ARRE else 0x80146490
for k3 in (0, 1, 3):
    for k2 in (0, 1, 2):
        for k1 in (0, 1, 2, 3, 4):
            for k0 in (0, 1):
                idw = k0 | (k1 << 4) | (k2 << 8) | (k3 << 12)
                tdc('tdarrow', C02, A0, pokes=[(A0 + 0x2C, 4, idw), (A0 + 0x1A, 1, 0x55), (PULSE, 4, F(0.5))], note='arrow id %04X' % idw)
# the hidden tests: shown, top row, row count, the flag the callee returns
for shown in (0, 1, 2):
    for k2, k1 in ((0, 2), (0, 3), (1, 2), (1, 3), (0, 0), (2, 1)):
        for top, n in ((0, 9), (1, 9), (4, 9), (5, 9), (0, 4), (3, 7), (-1, 3)):
            idw = (k1 << 4) | (k2 << 8)
            tdc('tdarrow', C02, A0, pokes=[(A0 + 0x2C, 4, idw), (SHOWN, 4, shown), (TOP, 2, top), (NROWS, 2, n), (A0 + 0x1A, 1, 0x55)],
                note='arrow hidden shown %d id %04X top %d rows %d' % (shown, idw, top, n))
# 0x80094F88's answer is the flag passed: an element already holding it returns at once only through the flag
for idw in (0x0, 0x20, 0x30, 0x120, 0x130):
    for hid in (0, 1):
        tdc('tdarrow', C02, A0, pokes=[(A0 + 0x2C, 4, idw), (A0 + 0x1A, 1, hid), (SHOWN, 4, 1), (TOP, 2, 0), (NROWS, 2, 9)], note='arrow id %04X old flag %d' % (idw, hid))
# selection byte 0x803BA908, the pulse (alpha), cursor / top, sizes
for sel in (0, 1, -1):
    for k1 in (0, 1, 2, 3):
        tdc('tdarrow', C02, A0, pokes=[(A0 + 0x2C, 4, (k1 << 4) | (2 << 12) | 1), (SEL, 1, sel), (A0 + 0x1A, 1, 0x55), (PULSE, 4, F(0.25))],
            note='arrow sel %d k1 %d' % (sel, k1))
for p in (0.0, 1.0, 0.999, -0.5, 0.0039, 0.5):
    tdc('tdarrow', C02, A0, pokes=[(A0 + 0x2C, 4, 0x3011), (PULSE, 4, F(p)), (A0 + 0x1A, 1, 0x55)], note='arrow pulse %g' % p)
for cur, top in ((0, 0), (3, 1), (8, 4), (1, 3), (5, 0)):
    for kind in (0, 2, 13, 20):
        for w, h in ((0x11, 8), (-0x11, -9), (0x10, 0x10)):
            tdc('tdarrow', C02, A0, pokes=[(A0 + 0x2C, 4, 0x0000), (CURS, 2, cur), (TOP, 2, top), (KINDT + 2 * cur, 2, kind), (A0 + 0x14, 2, w), (A0 + 0x16, 2, h),
                                           (A0 + 0x1A, 1, 0x55), (SEL, 1, 0)],
                note='arrow row marker cursor %d top %d kind %d size %d x %d' % (cur, top, kind, w, h))
            tdc('tdarrow', C02, A0, pokes=[(A0 + 0x2C, 4, 0x0010), (CURS, 2, cur), (TOP, 2, top), (A0 + 0x14, 2, w), (A0 + 0x16, 2, h), (A0 + 0x1A, 1, 0x55)],
                note='arrow k1 1 cursor %d top %d size %d x %d' % (cur, top, w, h))
# k1 == 3: pad record bit (distinct pad indices / record bytes)
for pi, byte in ((0, 0), (3, 0xF7), (7, 8), (1, 0x10)):
    tdc('tdarrow', C02, A0, pokes=[(A0 + 0x2C, 4, 0x1030), (A0 + 0x34, 2, pi), (0x80140BF0 + 32 * pi + 0x15, 1, byte), (A0 + 0x1A, 1, 0x55), (NROWS, 2, 9), (TOP, 2, 0)],
        note='arrow k1 3 pad %d byte %X' % (pi, byte))
for e in _td_elems(V06, 0x803AE940):
    tdc('tdarrow', V06, e, pokes=[(e + 0x1A, 1, 0x55)], note='v06 arrow, flag stale')

# ---- tdtext: the text layer ----------------------------------------------------------------------------------------
TXE = _td_elems(C02, 0x803AECE4)
T0 = TXE[0] if TXE else 0x80146670
for shown in (0, 2, -1):
    tdc('tdtext', C02, T0, pokes=[(SHOWN, 4, shown)], note='text not shown %d' % shown)
# extra label: not attract and venue 5
for attr in (0, 1):
    for venue in (5, 4, 6):
        tdc('tdtext', V05, T0, pokes=[(ATTR, 1, attr), (VENUE, 1, venue)], note='text attract %d venue %d' % (attr, venue))
tdc('tdtext', V05, T0, pokes=[(ATTR, 1, 0x80), (VENUE, 1, 5)], note='text attract 0x80 venue 5')
# row records: f08 / f548 around their limits, alpha bytes
LIM = [0.6981316804885864, 2.4434609413146973, 1.5707963705062866]
for f in (0.0, 0.6981316804885864, 0.7, 1.5, 1.5707963705062866, 1.6, 2.4, 2.4434609413146973, 3.1415927, -0.5):
    for al in (0, 1, 0xFF):
        pk = []
        for k in (0, 2, 12, 13):
            pk += [(REC(k) + 8, 4, F(f)), (REC(k) + 0x3C, 1, al), (REC(k) + 0x548, 4, F(f)), (REC(k) + 0x57C, 1, al ^ 0xFE if al else 0)]
        tdc('tdtext', C02, T0, pokes=pk, note='text rows f %g alpha %X' % (f, al))
# every kind 0..20 (and 21, -1) on row 0, with its value sources at distinct values
BASEV = [(OPT + 0x1C + i, 1, 0) for i in range(13)]
for kind in list(range(21)) + [21, 22, -1, 0x7FFF]:
    rk = kind if 0 <= kind < 0x40 else 0
    pk = [(KINDT, 2, kind), (NROWS, 2, 1), (REC(rk) + 8, 4, F(3.0)), (REC(rk) + 0x3C, 1, 0xFF), (REC(rk) + 0x548, 4, F(3.0)), (REC(rk) + 0x57C, 1, 0xFF)]
    # the record's two screen vectors (+0x30, +0x570) from row 2's (on screen in c02): rows with an unset vector
    # would be culled by the text layer and hide their value
    pk += [(REC(rk) + o + 4 * j, 4, _td_u32(C02, REC(2) + o + 4 * j)) for o in (0x30, 0x570) for j in range(3)]
    for vals in ((0, 0, 0), (1, 1, 1), (2, 2, 3), (-1, 5, -3), (0, 1, 0), (1, 0, 2), (2, 0, 1)):
        a, b, c = vals
        q = pk + [(OPT + 0x20, 1, a), (OPT + 0x21, 1, b), (OPT + 0x22, 1, c), (OPT + 0x23, 1, a + 7), (OPT + 0x24, 1, b + 9), (OPT + 0x25, 1, a),
                  (OPT + 0x26, 1, c + 11), (OPT + 0x27, 1, c - 2), (OPT + 0x28, 1, b), (0x80152570, 1, a), (OPT + 0x1C, 1, a),
                  (0x80142760, 1, b), (0x801426EC, 1, b & 1), (0x80152734, 2, 100 * c + 7), (0x80142724, 2, -c * 13), (VENUE, 1, (b * 3) & 0xF)]
        if kind not in (-1, 0x7FFF) or vals == (0, 0, 0):
            tdc('tdtext', C02, T0, pokes=q, note='text kind %d values %s' % (kind, vals))
# kind 13 in mode 3 (per-player byte)
for p, v in ((0, 0), (0, 1), (1, 2), (3, 0x80)):
    tdc('tdtext', C02, T0, pokes=[(KINDT, 2, 13), (NROWS, 2, 1), (REC(13) + 8, 4, F(3.0)), (REC(13) + 0x3C, 1, 0), (REC(13) + 0x548, 4, F(3.0)), (REC(13) + 0x57C, 1, 0x40),
                                  (MODE, 4, 3), (0x80154628, 1, p), (0x801543DA + 5 * p, 1, v)], note='text kind 13 mode 3 player %d byte %X' % (p, v))
for b in (0, 1, 2, 3, -1):
    tdc('tdtext', C02, T0, pokes=[(KINDT, 2, 13), (NROWS, 2, 1), (REC(13) + 8, 4, F(3.0)), (REC(13) + 0x3C, 1, 0), (REC(13) + 0x548, 4, F(3.0)), (REC(13) + 0x57C, 1, 0x40),
                                  (MODE, 4, 2), (OPT + 0x1C, 1, b)], note='text kind 13 mode 2 byte %d' % b)
# row count 0 / negative / every captured count
for n in (0, -1, 1, 2, 4, 9):
    tdc('tdtext', C02, T0, pokes=[(NROWS, 2, n)], note='text rows %d' % n)
for dump in (V06, V18, TDUMPS[14], TDUMPS[27]):
    tdc('tdtext', dump, T0, pokes=[(ATTR, 1, 0)], note='text not attract')
# the arrows of every element in a few captures with the list not shown (they draw)
for dump in (C02, V06, V18, TDUMPS[14], TFIX):
    for e in _td_elems(dump, 0x803AE940):
        tdc('tdarrow', dump, e, pokes=[(PULSE, 4, F(0.75))], note='arrow, shown 0')

# ---- designed against the mutation survivors -----------------------------------------------------------------------
# tdbox: the rodata limit 0x803B99DC equal to the row's f548 (strict compare), the word before the clip fields set
for f in (3.0, 2.5, 0.25):
    for lim in (f, f - 0.5, f + 0.5):
        tdc('tdbox', C02, B0, pokes=[(B0 + 0x2C, 4, 0x120000), (REC(0x12) + 0x548, 4, F(f)), (REC(0x12) + 0x57C, 1, 0x40), (0x803B99DC, 4, F(lim)),
                                     (B0 - 0x1C, 4, 0x12345678), (B0 - 0x1E, 2, 0x2222), (B0 + 0x1A, 1, 0)], note='box limit %g f548 %g' % (lim, f))
# tdarrow: k1 == 2 with the selection byte 0 and the top row not 0 (shown), each column
for k1 in (1, 2, 3):
    for k3 in (0, 2):
        tdc('tdarrow', C02, A0, pokes=[(A0 + 0x2C, 4, (k1 << 4) | (k3 << 12)), (SEL, 1, 0), (TOP, 2, 2), (NROWS, 2, 9), (A0 + 0x1A, 1, 1)],
            note='arrow k1 %d k3 %d sel 0 top 2' % (k1, k3))
# tdtext: the colour limits 0x803B99E8 / 0x803B99F4 equal to the row floats (strict compare)
for f in (3.0, 0.5):
    for lim in (f, f + 0.25, f - 0.25):
        tdc('tdtext', C02, T0, pokes=[(KINDT, 2, 0), (NROWS, 2, 1), (REC(0) + 8, 4, F(f)), (REC(0) + 0x3C, 1, 0x80), (REC(0) + 0x548, 4, F(f)), (REC(0) + 0x57C, 1, 0x80),
                                      (0x803B99E8, 4, F(lim)), (0x803B99F4, 4, F(lim))], note='text colour limit %g f %g' % (lim, f))
