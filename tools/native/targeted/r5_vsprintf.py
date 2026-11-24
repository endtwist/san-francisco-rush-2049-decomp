"""Seeds for vsprintf (0x80002CD0: output, format, argument area): the format and the argument area of a call inside the u8 block lang_data (the area as the O32 caller lays
it out, at an 8-byte boundary or four bytes past one, a double on an 8-byte boundary), the output buffer of 1024 bytes of 0xA5 (words past it zero). Formats of 1..4 conversions: flags
(' ', '#', '-', '+', '0'), width (number, `*` positive and negative, up to 400), precision (number, `*` positive and negative, `.` alone, up to 400), length (h, l, L),
conversions d i D o u U b B x X O c e E f g G s p n and invalid ones, `%%`, text between them, strings (none, empty, short, long, a null pointer), %n cells (word and
halfword), integer arguments at their boundaries, doubles of every magnitude with 0, -0, Inf and NaN. Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u9_lib as L
import r5_u9_fmt_lib as F

TEMPLATE = {'addr': 0x80002CD0, 'sym': b'vsprintf', 'ret': 'i', 'sp': 0x8081A000}

FMT = L.BASE + 0x000
AREA = L.BASE + 0x200
STR = L.BASE + 0x300
CELL = L.BASE + 0x800
OUT = L.BASE + 0x1000
OUT_LEN = 1024


class Area:
    def __init__(self, phase):
        self.phase = phase
        self.b = []

    def align(self, al, rnd):
        while ((self.phase + len(self.b)) & (al - 1)) != 0:
            self.b.append(rnd.randrange(256))

    def word(self, v, rnd):
        self.align(4, rnd)
        v &= 0xFFFFFFFF
        self.b += [(v >> 24) & 255, (v >> 16) & 255, (v >> 8) & 255, v & 255]

    def dbl(self, d, rnd):
        u = F.d_bits(d)
        self.align(8, rnd)
        self.word(u >> 32, rnd)
        self.word(u & 0xFFFFFFFF, rnd)


def one_call(rnd, force=None):
    """a random format with its arguments; returns (fmt bytes, area, strings: [(addr, bytes)], cells)"""
    phase = 4 if rnd.randrange(4) == 0 else 0
    ar = Area(phase)
    fmt = []
    strs = []
    cells = []
    sp = [0]
    items = 1 + rnd.randrange(4)
    for it in range(items):
        if rnd.randrange(3) == 0:
            fmt += [ord(' ') if rnd.randrange(6) == 0 else ord('a') + rnd.randrange(3) for _ in range(rnd.randrange(5))]
        fmt.append(ord('%'))
        if rnd.randrange(8) == 0:
            fmt.append(ord('%'))
            continue
        for _ in range(rnd.randrange(3)):
            fmt.append(ord(rnd.choice(' #-+0')))
        if rnd.randrange(3) == 0:
            if rnd.randrange(5) == 0:
                fmt.append(ord('*'))
                ar.word(-rnd.randrange(40) if rnd.randrange(4) == 0 else rnd.randrange(40), rnd)
            else:
                fmt += [ord(c) for c in str(1 + rnd.randrange(400 if rnd.randrange(8) == 0 else 40))]
        if rnd.randrange(3) == 0:
            fmt.append(ord('.'))
            if rnd.randrange(5) == 0:
                fmt.append(ord('*'))
                ar.word(-rnd.randrange(5) if rnd.randrange(4) == 0 else rnd.randrange(60), rnd)
            elif rnd.randrange(2):
                fmt += [ord(c) for c in str(rnd.randrange(400 if rnd.randrange(6) == 0 else 45))]
        short = False
        if rnd.randrange(4) == 0:
            c = rnd.choice('hlL')
            fmt.append(ord(c))
            short = c == 'h'
        k = rnd.randrange(22)
        if k <= 2:
            fmt.append(ord(rnd.choice('diD')))
            ar.word(F.ru(rnd), rnd)
        elif k <= 4:
            fmt.append(ord(rnd.choice('ouUbBxXO')))
            ar.word(F.ru(rnd), rnd)
        elif k == 5:
            fmt.append(ord('c'))
            ar.word(rnd.getrandbits(32), rnd)
        elif k <= 12:
            fmt.append(ord(rnd.choice('eEfgG')))
            ar.dbl(F.rd(rnd), rnd)
        elif k <= 14:
            fmt.append(ord('s'))
            if rnd.randrange(6) == 0:
                ar.word(0, rnd)
            else:
                ln = rnd.randrange(30) if rnd.randrange(8) else rnd.randrange(300)
                addr = STR + sp[0]
                strs.append((addr, [ord('a') + rnd.randrange(26) for _ in range(ln)] + [0]))
                sp[0] += ln + 1
                ar.word(addr, rnd)
        elif k == 15:
            fmt.append(ord('p'))
            ar.word(F.ru(rnd), rnd)
        elif k == 16:
            if len(cells) < 8:
                fmt.append(ord('n'))
                addr = CELL + 8 * len(cells)
                cells.append(addr)
                ar.word(addr, rnd)
            else:
                fmt.append(ord('d'))
                ar.word(7, rnd)
        elif k == 17:
            fmt.append(ord(rnd.choice('zyqK')))
        else:
            fmt.append(ord(rnd.choice('diu')))
            ar.word(F.ru(rnd), rnd)
    if rnd.randrange(3) == 0:
        fmt += [ord('z')] * rnd.randrange(4)
    fmt.append(0)
    return fmt, ar, strs, cells


def build(rnd, fmt, ar, strs, cells):
    m = L.Bytes()
    m.put(FMT, fmt)
    m.put(AREA + ar.phase, ar.b)
    for a, s in strs:
        m.put(a, s)
    for c in cells:
        m.put(c, L.junk(rnd, 4))
    m.put(OUT, [0xA5] * OUT_LEN)
    w = m.words()
    w.update(F.rodata())
    return {'args': [OUT, FMT, AREA + ar.phase], 'words': w, 'kids': []}


def seeds(_):
    rnd = random.Random(0x2CD0)
    out = []
    # fixed formats: every conversion at its boundaries
    for conv in 'diDoOuUbBxXcpsn':
        for flags in ('', '#', '-', '+', ' ', '0', '#0', '-+', '+0', ' 0', '# ', '-0'):
            for wp in ('', '8', '*', '.3', '.0', '.*', '12.5', '*.*', '1', '30', '.40', '3.40'):
                for ln in ('', 'h', 'l', 'L'):
                    for val in (0, 1, 0xFFFFFFFF, 0x80000000, 123456, 0x7FFFFFFF, 0xFFFF, 0x10000, 255, 7):
                        if rnd.randrange(40) != 0:
                            continue
                        ph = 0 if rnd.randrange(3) else 4
                        ar = Area(ph)
                        f = '%' + flags + wp + ln + conv
                        if '*' in wp:
                            for _ in range(wp.count('*')):
                                ar.word(rnd.choice((0, 5, 20, -7, -1)), rnd)
                        strs, cells = [], []
                        if conv == 's':
                            ln_ = rnd.choice((0, 1, 5, 12, 60))
                            strs = [(STR, [ord('q') + (i % 5) for i in range(ln_)] + [0])]
                            ar.word(STR if rnd.randrange(8) else 0, rnd)
                        elif conv == 'n':
                            cells = [CELL]
                            ar.word(CELL, rnd)
                        else:
                            ar.word(val, rnd)
                        out.append(build(rnd, [ord(c) for c in f] + [0], ar, strs, cells))
    fl = []
    for conv in 'eEfgG':
        for flags in ('', '#', '-', '+', ' ', '0', '#+', '-0', '+0 '):
            for wp in ('', '10', '*', '.0', '.2', '.*', '12.5', '25.15', '.39', '.40', '.60', '3.100', '.400'):
                fl.append((conv, flags, wp))
    for conv, flags, wp in fl:
        for x in (0.0, -0.0, 1.0, -1.5, 0.5, 9.5, 99.995, 0.0001, 0.00009, 123456.789, 1e10, 1e22, 1.5e300, 2.5e-300, 1e15, 0.1, float('inf'), float('-inf'), float('nan')):
            if rnd.randrange(12) != 0:
                continue
            ph = 0 if rnd.randrange(3) else 4
            ar = Area(ph)
            for _ in range(wp.count('*')):
                ar.word(rnd.choice((0, 5, 20, -7, 3)), rnd)
            ar.dbl(x, rnd)
            out.append(build(rnd, [ord(c) for c in '%' + flags + wp + conv] + [0], ar, [], []))
    for _ in range(3000):
        out.append(build(rnd, *one_call(rnd)))
    # text only, empty format, a trailing lone '%'
    for f in ('', 'abc', 'text with spaces', '%', 'ab%', '%%', '%%%%', 'x%%y', '%5', '%-', '%.', '%l', '%lz'):
        ar = Area(0)
        out.append(build(rnd, [ord(c) for c in f] + [0], ar, [], []))
    return out
