"""Seeds for update_viewport (0x80001F2C): no session calls it. Arguments: the offsets x and y (s32). Entry words: the video mode in force (0x8002B014: 0 before the
video is set up, one of the two custom buffers 0x8002EC00 / 0x8002EC50, or some other mode record), the mode the game selected (0x8002EBFC: 0, or a record in the
heap block), the pending-change counter (high halfword of 0x8002B010), the TV type (0x8002EBF8, 0 .. 2) with its limit table (16 bytes each from 0x8002AFC8)
and offset table (8 bytes each from 0x8002AFF8), the viewport edges, overflows, scale, y scale and the two float factors (0x8002D4C0 / 0x8002D4C4).
Groups of seeds:
  idle        no mode in force: the call returns at once.
  limits      each of the eight strict comparisons (left > min, left < max, right > min, right < max, top ..., bottom ...) made the binding one in turn, the
              moved edge one below, on and one above its limit, the other seven limits loose: an axis takes the new offset (table offset + x) exactly when
              all four hold; the other axis is moved independently.
  build       the VI mode builder: no selected mode (returns after the limits), the buffer toggle (none / first / second / a foreign record becomes the first),
              fields with equal and different origins (halved vertical scale, doubled width), the ctrl bit 64 (second field's vertical start offset by 2), a
              source scale that differs from the new one (the horizontal start shifts), several scale and y scale values (negative, zero, large), float factors
              above and below 1, edges with overflow, the vertical scale mask 0xFFF0 and the preserved upper half of yScale, vStart masks of 1023 on edges above
              1023 and negative edges, the pending counter set to 2 from 0, 1, 2 and 3.
The seeds declare the interrupt mask calls (osSetIntMask(1), then osSetIntMask(saved); the saved mask takes several values). The cache write-back is declared (the converted file does not call it: `dc-inline`, the
replay leaves it out of the log); the 80 byte copy of the selected mode is not (also `dc-inline`: the reference runs it for real). Combinations that divide by zero
(a new right edge equal to the left one, a zero source x scale) or leave the integer range are outside the domain and not seeded. Entry only; the reference records
the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x80001F2C, 'sym': b'runtime/shims/gen/update_viewport.c', 'ret': 'v', 'sp': 0x8081A000}
SETMASK, WRITEBACK = 0x800071D0, 0x80007CA0
CUR, SRC, PEND, TVX = 0x8002B014, 0x8002EBFC, 0x8002B010, 0x8002EBF8
BUF0, BUF1 = 0x8002EC00, 0x8002EC50
LIM, OFF = 0x8002AFC8, 0x8002AFF8
EDGES = 0x8002ECA0      # left, top, right, bottom, xOverflow, yOverflow, scale, scaleYAlt, scaleX, scaleY: ten halfwords
FLA, FLB = 0x8002D4C0, 0x8002D4C4
SRCREC = 0x80300400


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def seth(words, addr, v):
    wa = addr & ~3
    sh = 16 - 8 * (addr & 2)
    words[wa] = (words.get(wa, 0) & ~(0xFFFF << sh) & 0xFFFFFFFF) | ((v & 0xFFFF) << sh)


class Sc:
    """one scenario with defaults; .seed() makes the entry"""

    def __init__(self, **kw):
        self.x, self.y = 3, -2
        self.cur = BUF0
        self.src = SRCREC
        self.pend = 0
        self.tv = 1
        self.lim = [(-100, 100, 200, 400, -100, 100, 150, 300)] * 3
        self.off = [(11, 21), (12, 22), (13, 23)]
        self.edge = dict(l=0, t=0, r=320, b=240, xo=0, yo=0, sc=320, sy=240, sx=5, sy2=7)
        self.fa, self.fb = 1.6, 2.0
        self.mode = dict(type=1, ctrl=0x3002, width=320, burst=0x3E52239, vsync=525, hsync=0x0C15, leap=0x0C150C15, hstart=0x006C02EC, xscale=0x200, vcur=0,
                         o0=0, y0=0x01000200, vs0=0x002501FF, vb0=0x000E0204, vi0=0x2, o1=0, y1=0x01000200, vs1=0x002501FF, vb1=0x000E0204, vi1=0x2)
        self.mask = 0x3F01
        self.__dict__.update(kw)
        if 'mode_over' in kw:
            self.mode.update(kw['mode_over'])
        if 'edge_over' in kw:
            self.edge.update(kw['edge_over'])

    def seed(self, D):
        w = {}
        w[CUR] = self.cur
        w[SRC] = self.src
        w[PEND] = (self.pend << 16) | 0x1234
        seth(w, TVX, self.tv)
        for i, l in enumerate(self.lim):
            for k, v in enumerate(l):
                seth(w, LIM + 16 * i + 2 * k, v)
        for i, (a, b) in enumerate(self.off):
            w[OFF + 8 * i] = 0xAAAA5555
            w[OFF + 8 * i + 4] = ((a & 0xFFFF) << 16) | 0x7777
            seth(w, OFF + 8 * i + 6, b)
        e = self.edge
        for k, key in enumerate(('l', 't', 'r', 'b', 'xo', 'yo', 'sc', 'sy', 'sx', 'sy2')):
            seth(w, EDGES + 2 * k, e[key])
        w[FLA], w[FLB] = fb(self.fa), fb(self.fb)
        m = self.mode
        rec = [m['type'], m['ctrl'], m['width'], m['burst'], m['vsync'], m['hsync'], m['leap'], m['hstart'], m['xscale'], m['vcur'],
               m['o0'], m['y0'], m['vs0'], m['vb0'], m['vi0'], m['o1'], m['y1'], m['vs1'], m['vb1'], m['vi1']]
        if self.src:
            for i, v in enumerate(rec):
                w[self.src + 4 * i] = v & 0xFFFFFFFF
        for b in (BUF0, BUF1):
            for i in range(20):
                w[b + 4 * i] = (0xD0D00000 + (b & 0xFF) * 0x100 + i) & 0xFFFFFFFF
        if self.cur not in (0, BUF0, BUF1):
            for i in range(20):
                w[self.cur + 4 * i] = 0xE0E00000 + i
        kids = []
        if self.cur and self.src:
            built = BUF1 if self.cur == BUF0 else BUF0      # the buffer not in force is rebuilt; the 80 byte copy of the selected mode runs for real (dc-inline)
            kids = [D.kid(SETMASK, [1], self.mask), D.kid(WRITEBACK, [built, 80]), D.kid(SETMASK, [self.mask], 1)]
        return {'args': [self.x, self.y], 'words': w, 'kids': kids}


def seeds(D):
    out = []

    def add(**kw):
        out.append(Sc(**kw).seed(D))

    # idle
    add(cur=0)
    add(cur=0, src=0, x=100000, y=-100000)
    # limits: tv type 1, lim entries differ per type so a wrong index shows
    loose = [-30000, 30000, -30000, 30000, -30000, 30000, -30000, 30000]
    for tv in (0, 1, 2):
        lims = [list(loose) for _ in range(3)]
        lims[tv] = [-100, 100, 200, 400, -100, 100, 150, 300]
        for x, y in ((3, -2), (0, 0), (-99, 99), (99, -99), (-100, 100), (100, -100), (-101, 101), (101, -101), (-500, 500), (7, 7)):
            add(tv=tv, lim=lims, x=x, y=y, off=[(11 + tv, 21 + tv), (12 + tv, 22 + tv), (13 + tv, 23 + tv)])
    edge = dict(l=10, t=20, r=330, b=250, xo=4, yo=6, sc=320, sy=240, sx=5, sy2=7)
    for c in range(8):
        # the binding limit c: left_min, left_max, right_min, right_max, top_min, top_max, bottom_min, bottom_max; the moved edge value taken at x = 0
        axis_x = c < 4
        val = {0: 10, 1: 10, 2: 334, 3: 334, 4: 20, 5: 20, 6: 256, 7: 256}[c]
        for d in (-1, 0, 1):
            for mv in (0, 5, -5):
                lim = list(loose)
                lim[c] = val + mv + d
                lims = [list(lim) for _ in range(3)]
                if axis_x:
                    add(lim=[tuple(l) for l in lims], x=mv, y=0, edge=edge, off=[(31, 41), (32, 42), (33, 43)])
                else:
                    add(lim=[tuple(l) for l in lims], x=0, y=mv, edge=edge, off=[(31, 41), (32, 42), (33, 43)])
    # build: the buffers and the selected mode
    for cur in (BUF0, BUF1, 0x80300800):
        for src in (SRCREC, 0):
            for pend in (0, 1, 2, 3):
                add(cur=cur, src=src, pend=pend, mask=[0x3F01, 0, 1, 0xFF01][pend])
    # fields: equal and different origins, the ctrl bit 64
    for o0, o1 in ((0, 0), (0, 0x280), (0x280, 0), (5, 5), (0x200, 0x201)):
        for ctrl in (0x3002, 0x3002 | 64, 64, 0x103, 0xFFFFFFFF):
            add(mode_over=dict(o0=o0, o1=o1, ctrl=ctrl), x=1, y=1)
    # scales and edges
    for sc in (320, 640, 0, 1, -1, 32767, -32768, 1000):
        for sy in (240, 480, 0, 1, -7, 32767, -32768):
            add(edge_over=dict(sc=sc, sy=sy), x=2, y=-1)
    for xs in (0x200, 0x400, 0x1, 0x100, 0x10000, 0x300):
        add(mode_over=dict(xscale=xs), edge_over=dict(sx=-4, sy2=9), x=-3, y=4)
        add(mode_over=dict(xscale=xs, hstart=0xFFFFFFFF, o0=0x100, o1=0x200), x=-3, y=4)
    for fa, fb_ in ((1.6, 2.0), (0.5, 0.25), (1.0, 1.0), (4.0, 0.1), (0.01, 8.0), (2.5, 3.0), (1.0 / 3, 1.0 / 7), (0.0, 0.0), (-1.0, -1.0), (100.0, 100.0)):
        add(fa=fa, fb=fb_, x=1, y=2)
        add(fa=fa, fb=fb_, x=1, y=2, mode_over=dict(o0=0, o1=0x300, y0=0xFFFF0007, y1=0x12345678))
    for l, t, r, b, xo, yo in ((0, 0, 320, 240, 0, 0), (-20, -10, 300, 230, 3, 4), (1030, 1030, 1400, 1300, 2, 3), (20, 30, 21, 31, 0, 0), (-5, -5, 635, 475, 5, 5),
                               (100, 50, 500, 400, -3, -4), (0x7000, 0x7000, 0x7100, 0x7200, 0, 0)):
        for x, y in ((0, 0), (2, 3), (-6, 5)):
            add(edge_over=dict(l=l, t=t, r=r, b=b, xo=xo, yo=yo), x=x, y=y, lim=[(-30000, 30000, -30000, 30000, -30000, 30000, -30000, 30000)] * 3)
    for sx, sy2 in ((0, 0), (5, 7), (-5, -7), (100, 100), (-300, -200)):
        add(edge_over=dict(sx=sx, sy2=sy2), x=1, y=1, lim=[(-30000, 30000, -30000, 30000, -30000, 30000, -30000, 30000)] * 3)
    for x, y in ((0, 0), (40000, 40000), (-40000, -40000), (32767, -32768), (65536, 65536), (1, 0), (0, 1), (-1, 0), (0, -1)):
        add(x=x, y=y, lim=[(-30000, 30000, -30000, 30000, -30000, 30000, -30000, 30000)] * 3, off=[(32000, -32000), (-32768, 32767), (0, 0)])
    return out
