#!/usr/bin/env python3
"""RSP/RDP texture state + emulated 4 KB TMEM for the extraction tools
(docs/062). Replaces the "one texture per G_DL bind" model of docs/050:
a texture is whatever the RDP would sample for a triangle, i.e.

    (G_TEXTURE tile/level/on, the tile descriptor set by G_SETTILE +
     G_SETTILESIZE, the TMEM bytes put there by LOADBLOCK/LOADTILE, the TLUT
     put there by LOADTLUT, othermode TEXTLUT/TEXTLOD/cycle type, combiner)

Semantics (gbi.h F3DEX2 encodings; RDP behaviour as documented by the N64
programming manual sec. 13 and implemented by angrylion-rdp-plus):
  G_SETTIMG   FD: fmt (w0>>21)&7, siz (w0>>19)&3, width (w0&0xFFF)+1, addr w1.
  G_SETTILE   F5: fmt, siz, line (w0>>9)&0x1FF, tmem w0&0x1FF (64-bit words),
              tile (w1>>24)&7, palette (w1>>20)&15, cmt (w1>>18)&3,
              maskt (w1>>14)&15, shiftt (w1>>10)&15, cms (w1>>8)&3,
              masks (w1>>4)&15, shifts w1&15.
  G_SETTILESIZE F2: uls (w0>>12)&0xFFF, ult w0&0xFFF, tile (w1>>24)&7,
              lrs (w1>>12)&0xFFF, lrt w1&0xFFF (10.2 fixed point).
  G_LOADBLOCK F3: tile's tmem, (lrs-uls+1) texels of the SETTIMG size from
              timg.addr + (ult*width+uls)*texel bytes; per 64-bit word i the
              line counter is (i*dxt)>>11 and words on ODD lines are stored
              with their 32-bit halves swapped. 32-bit texels are split: the
              RG halves go to the low 2 KB, the BA halves to the high 2 KB.
  G_LOADTILE  F4: rectangle uls..lrs x ult..lrt of the timg into the tile at
              tmem + row*line, odd rows stored half-swapped.
  G_LOADTLUT  F0: count = ((w1>>14)&0x3FF)+1 16-bit entries from timg.addr
              into TMEM words tile.tmem + i (each entry quadricated).
  sampling    texel (s,t) of a 4/8/16-bit tile = TMEM byte
              tmem*8 + t*line*8 + s*bits/8, XOR 4 on odd t; CI/TLUT: entry
              e (CI4: palette*16 + index, CI8: index) = first half of TMEM
              word 256 + e; with TEXTLUT on, 4/8-bit texels of ANY format
              index the TLUT (RDP en_tlut). Coordinate s (10.5 from the RSP)
              is shifted (shifts 1..10 right, 11..15 left by 16-shift), uls
              subtracted, then clamped to the tile if (cms&2) or masks == 0,
              else masked to 2^masks texels (mirrored when cms&1).
  G_TEXTURE   D7: tile (w0>>8)&7, level (w0>>11)&7 (mip tiles tile+1..+level
              when TEXTLOD is on), on (w0>>1)&0x7F, scale s/t = w1>>16 / w1&0xFFFF
              (0xFFFF = 1.0).
  combiner    FC (gbi G_SETCOMBINE field layout); cycle type = othermode H
              bits 20-21; 1-cycle mode evaluates the cycle-1 equation (the
              GBI duplicates it), 2-cycle evaluates both.
The texture key (docs/062 sec. 3) is computed by texture_key(); a C
reference with the same bytes lives in tools/content/texkey.c.
"""
import hashlib, struct

FMT = {0: 'RGBA', 1: 'YUV', 2: 'CI', 3: 'IA', 4: 'I'}
SIZE_BITS = {0: 4, 1: 8, 2: 16, 3: 32}
TT_NAME = {0: None, 2: 'RGBA16', 3: 'IA16'}
KEY_MAGIC = b'R2049TEX1'


class RDPError(Exception):
    pass


def _c16(v):
    r, g, b = (v >> 11) & 31, (v >> 6) & 31, (v >> 1) & 31
    return ((r << 3) | (r >> 2), (g << 3) | (g >> 2), (b << 3) | (b >> 2), 255 if v & 1 else 0)


def _ia16(v):
    i, a = v >> 8, v & 0xFF
    return (i, i, i, a)


def texel_rgba(fmt, bits, v):
    """Non-TLUT texel value -> RGBA8888 (RDP texel formats)."""
    if fmt == 0 and bits == 32:
        return v.to_bytes(4, 'big')
    if fmt == 0 and bits == 16:
        return bytes(_c16(v))
    if fmt == 3 and bits == 16:
        return bytes(_ia16(v))
    if fmt == 3 and bits == 8:
        i = (v >> 4) * 17
        return bytes((i, i, i, (v & 15) * 17))
    if fmt == 3 and bits == 4:
        i = ((v >> 1) * 255) // 7
        return bytes((i, i, i, 255 if v & 1 else 0))
    if fmt == 4 and bits == 4:
        return bytes((v * 17,) * 4)
    if fmt == 4 and bits == 8:
        return bytes((v,) * 4)
    raise RDPError('unsupported texel format %s/%d' % (FMT.get(fmt, fmt), bits))


# ---------------------------------------------------------------- combiner
# colour inputs: a/b 1=TEXEL0 2=TEXEL1 (15 = 0); c 1,2 and 8,9 (= texel alpha)
# (31 = 0); d 1,2 (7 = 0). alpha inputs: a/b/d 1,2 (7 = 0); c 1,2 (7 = 0).
def decode_combine(w0, w1):
    return {
        'c0': ((w0 >> 20) & 0xF, (w1 >> 28) & 0xF, (w0 >> 15) & 0x1F, (w1 >> 15) & 7),
        'a0': ((w0 >> 12) & 7, (w1 >> 12) & 7, (w0 >> 9) & 7, (w1 >> 9) & 7),
        'c1': ((w0 >> 5) & 0xF, (w1 >> 24) & 0xF, w0 & 0x1F, (w1 >> 6) & 7),
        'a1': ((w1 >> 21) & 7, (w1 >> 3) & 7, (w1 >> 18) & 7, w1 & 7),
    }


def _deps(eq, alpha):
    """-> (texel units read, reads COMBINED?) of one (a-b)*c+d equation.
    colour: a 1/2 tex, 0 combined, 8-15 zero; b same; c 1/2/8/9 tex, 0/7
    combined, 16-31 zero; d 1/2 tex, 0 combined, 7 zero. alpha: a/b/d 1/2
    tex, 0 combined, 7 zero; c 1/2 tex, 7 zero (0 = LOD fraction)."""
    a, b, c, d = eq
    tx = {1: 0, 2: 1}
    if alpha:
        ab_zero = lambda x: x == 7
        c_zero = c == 7
        ctex = tx.get(c)
        c_comb = False
    else:
        ab_zero = lambda x: x >= 8
        c_zero = c >= 16
        ctex = {1: 0, 2: 1, 8: 0, 9: 1}.get(c)
        c_comb = c in (0, 7)
    tex, comb = set(), False
    if not c_zero and not (a == b or (ab_zero(a) and ab_zero(b))):
        for x in (a, b):
            if x in tx:
                tex.add(tx[x])
            comb |= x == 0
        if ctex is not None:
            tex.add(ctex)
        comb |= c_comb
    if d in tx:
        tex.add(tx[d])
    comb |= d == 0
    return tex, comb


def combiner_texels(comb, cycle):
    """-> set of texel units (0/1) the combiner output depends on."""
    if comb is None:
        raise RDPError('combiner never set')
    cc = decode_combine(*comb)
    if cycle == 3:          # fill
        return set()
    if cycle == 2:          # copy: texel0 straight out
        return {0}
    out = set()
    for ckey, alpha in (('c', False), ('a', True)):
        t1, uses_prev = _deps(cc[ckey + '1'], alpha)
        out |= t1
        if cycle == 1 and uses_prev:
            t0, _ = _deps(cc[ckey + '0'], alpha)
            out |= t0
    return out


def combiner_alpha(comb, cycle, prim_a, env_a):
    """Final alpha as a function of shade alpha s (0..1): returns (k, m) with
    alpha = k*s + m when the alpha path is texel-free, else None."""
    cc = decode_combine(*comb)

    def ev(eq, comb_in):
        a, b, c, d = eq
        def inp(x, is_c=False):
            if is_c:
                return {0: None, 3: (0, prim_a), 4: (1, 0), 5: (0, env_a), 6: None, 7: (0, 0)}.get(x)
            return {0: comb_in, 3: (0, prim_a), 4: (1, 0), 5: (0, env_a), 6: (0, 1), 7: (0, 0)}.get(x)
        A, B, C, D = inp(a), inp(b), inp(c, True), inp(d)
        if None in (A, B, C, D):
            return None
        if A[0] - B[0] != 0 and C[0] != 0:
            return None            # quadratic in s: not representable
        dk, dm = A[0] - B[0], A[1] - B[1]
        return (dk * C[1] + dm * C[0] + D[0], dm * C[1] + D[1])
    if cycle == 0:
        return ev(cc['a1'], None)
    if cycle == 1:
        first = ev(cc['a0'], None)
        if first is None:
            return None
        return ev(cc['a1'], first)
    return None


# ---------------------------------------------------------------- state
class Tile:
    __slots__ = ('fmt', 'siz', 'line', 'tmem', 'pal', 'cmt', 'maskt', 'shiftt', 'cms', 'masks',
                 'shifts', 'uls', 'ult', 'lrs', 'lrt', 'set')

    def __init__(self):
        self.fmt = self.siz = self.line = self.tmem = self.pal = 0
        self.cmt = self.maskt = self.shiftt = self.cms = self.masks = self.shifts = 0
        self.uls = self.ult = self.lrs = self.lrt = 0
        self.set = 0          # bit0 SETTILE seen, bit1 SETTILESIZE seen

    def copy(self):
        t = Tile()
        for k in Tile.__slots__:
            setattr(t, k, getattr(self, k))
        return t

    def desc(self):
        return tuple(getattr(self, k) for k in Tile.__slots__)


class Load:
    """Provenance of one TMEM load (for manifests / Rice CRC lookups)."""
    __slots__ = ('kind', 'src', 'tmem', 'words', 'dxt', 'siz', 'width', 'at', 'gen')

    def __init__(self, **kw):
        for k in Load.__slots__:
            setattr(self, k, kw.get(k))


class RDPState:
    """Texture-relevant RSP/RDP state. copy() is cheap enough to snapshot per draw."""

    def __init__(self, ram):
        self.ram = ram
        self.tmem = bytearray(4096)
        self.tmem_set = bytearray(512)        # 1 = TMEM word written by a load we executed
        self.tiles = [Tile() for _ in range(8)]
        self.timg = None                      # (fmt, siz, width, addr)
        self.tex_on = 0
        self.tex_tile = 0
        self.tex_level = 0
        self.tex_scale = (0xFFFF, 0xFFFF)
        self.omh = 0
        self.oml = 0
        self.combine = None
        self.prim = (255, 255, 255, 255)
        self.env = (255, 255, 255, 255)
        self.geom = 0
        self.fog = (0, 0, 0, 0)               # F8 G_SETFOGCOLOR
        self.blend = (0, 0, 0, 0)             # F9 G_SETBLENDCOLOR (alpha-compare threshold)
        self.gen = 0                          # increments on every TMEM write
        self.loads = []                       # Load records, newest last
        self.word_load = [None] * 512         # TMEM word -> Load that wrote it
        self.cmds = 0

    def copy(self):
        s = RDPState.__new__(RDPState)
        s.__dict__.update(self.__dict__)
        s.tmem = bytearray(self.tmem)
        s.tmem_set = bytearray(self.tmem_set)
        s.tiles = [t.copy() for t in self.tiles]
        s.loads = list(self.loads)
        s.word_load = list(self.word_load)
        return s

    # -- othermode fields
    @property
    def cycle(self):
        return (self.omh >> 20) & 3

    @property
    def textlut(self):
        return (self.omh >> 14) & 3

    @property
    def textlod(self):
        return (self.omh >> 16) & 1

    @property
    def texgen(self):
        return bool(self.geom & 0x00040000)      # G_TEXTURE_GEN (F3DEX2)

    def _othermode(self, w0, w1, high):
        ss, ln = (w0 >> 8) & 0xFF, (w0 & 0xFF) + 1
        sft = 32 - ss - ln
        mask = ((1 << ln) - 1) << sft
        if high:
            self.omh = (self.omh & ~mask) | (w1 & mask)
        else:
            self.oml = (self.oml & ~mask) | (w1 & mask)

    def execute(self, w0, w1, at=None):
        """Apply one non-geometry command. Returns True if it was texture/RDP state."""
        op = w0 >> 24
        self.cmds += 1
        if op == 0xFD:
            self.timg = ((w0 >> 21) & 7, (w0 >> 19) & 3, (w0 & 0xFFF) + 1, w1 | 0x80000000)
        elif op == 0xF5:
            t = self.tiles[(w1 >> 24) & 7]
            t.fmt, t.siz, t.line, t.tmem = (w0 >> 21) & 7, (w0 >> 19) & 3, (w0 >> 9) & 0x1FF, w0 & 0x1FF
            t.pal, t.cmt, t.maskt, t.shiftt = (w1 >> 20) & 0xF, (w1 >> 18) & 3, (w1 >> 14) & 0xF, (w1 >> 10) & 0xF
            t.cms, t.masks, t.shifts = (w1 >> 8) & 3, (w1 >> 4) & 0xF, w1 & 0xF
            t.set |= 1
        elif op == 0xF2:
            t = self.tiles[(w1 >> 24) & 7]
            t.uls, t.ult, t.lrs, t.lrt = (w0 >> 12) & 0xFFF, w0 & 0xFFF, (w1 >> 12) & 0xFFF, w1 & 0xFFF
            t.set |= 2
        elif op == 0xF3:
            self._loadblock(w0, w1, at)
        elif op == 0xF4:
            self._loadtile(w0, w1, at)
        elif op == 0xF0:
            self._loadtlut(w0, w1, at)
        elif op == 0xD7:
            self.tex_on = (w0 >> 1) & 0x7F
            self.tex_tile = (w0 >> 8) & 7
            self.tex_level = (w0 >> 11) & 7
            self.tex_scale = (w1 >> 16, w1 & 0xFFFF)
        elif op == 0xE3:
            self._othermode(w0, w1, True)
        elif op == 0xE2:
            self._othermode(w0, w1, False)
        elif op == 0xEF:        # G_RDPSETOTHERMODE (full)
            self.omh = w0 & 0xFFFFFF
            self.oml = w1
        elif op == 0xFC:
            self.combine = (w0, w1)
        elif op == 0xFA:
            self.prim = tuple(w1.to_bytes(4, 'big'))
        elif op == 0xFB:
            self.env = tuple(w1.to_bytes(4, 'big'))
        elif op == 0xD9:
            self.geom = (self.geom & (w0 & 0xFFFFFF)) | w1
        elif op == 0xF8:
            self.fog = tuple(w1.to_bytes(4, 'big'))
        elif op == 0xF9:
            self.blend = tuple(w1.to_bytes(4, 'big'))
        else:
            return False
        return True

    def render_state(self):
        """Hashable draw state for the material table (tools/content/material.py):
        othermode H/L, combiner, geometry mode, prim/env/fog/blend colours, G_TEXTURE scale."""
        return (self.omh, self.oml, self.combine, self.geom, self.prim, self.env, self.fog, self.blend,
                self.tex_scale)

    # -- loads
    def _mark(self, word, load):
        word &= 0x1FF
        self.tmem_set[word] = 1
        self.word_load[word] = load

    def _loadblock(self, w0, w1, at):
        if self.timg is None:
            raise RDPError('LOADBLOCK without SETTIMG at %s' % at)
        fmt, siz, width, addr = self.timg
        t = self.tiles[(w1 >> 24) & 7]
        uls, ult = (w0 >> 12) & 0xFFF, w0 & 0xFFF
        lrs, dxt = (w1 >> 12) & 0xFFF, w1 & 0xFFF
        texels = lrs - uls + 1
        bpt = SIZE_BITS[siz]
        src = addr + ((ult * width + uls) * bpt) // 8
        self.gen += 1
        if siz == 3:
            nbytes = texels * 4
            words = (nbytes + 7) // 8
            ld = Load(kind='block', src=src, tmem=t.tmem, words=(words + 1) // 2, dxt=dxt, siz=siz,
                      width=width, at=at, gen=self.gen)
            data = self.ram.rd(src, words * 8)
            for i in range(words):
                odd = ((i * dxt) >> 11) & 1
                tex2 = data[i * 8:i * 8 + 8]            # two RGBA32 texels
                rg = tex2[0:2] + tex2[4:6]
                ba = tex2[2:4] + tex2[6:8]
                # each source dword fills half a TMEM word in each bank
                word = t.tmem + (i >> 1)
                half = (i & 1) * 4
                if odd:
                    half ^= 4
                for bank, val in ((0, rg), (0x800, ba)):
                    o = bank + ((word & 0xFF) * 8) + half
                    self.tmem[o:o + 4] = val
                self._mark(word, ld)
                self._mark(word + 256, ld)
        else:
            nbytes = (texels * bpt + 7) // 8
            words = (nbytes + 7) // 8
            ld = Load(kind='block', src=src, tmem=t.tmem, words=words, dxt=dxt, siz=siz, width=width,
                      at=at, gen=self.gen)
            data = self.ram.rd(src, words * 8)
            for i in range(words):
                d = data[i * 8:i * 8 + 8]
                if ((i * dxt) >> 11) & 1:
                    d = d[4:8] + d[0:4]
                o = ((t.tmem + i) & 0x1FF) * 8
                self.tmem[o:o + 8] = d
                self._mark(t.tmem + i, ld)
        self.loads.append(ld)

    def _loadtile(self, w0, w1, at):
        if self.timg is None:
            raise RDPError('LOADTILE without SETTIMG at %s' % at)
        fmt, siz, width, addr = self.timg
        t = self.tiles[(w1 >> 24) & 7]
        uls, ult = ((w0 >> 12) & 0xFFF) >> 2, (w0 & 0xFFF) >> 2
        lrs, lrt = ((w1 >> 12) & 0xFFF) >> 2, (w1 & 0xFFF) >> 2
        bpt = SIZE_BITS[siz]
        self.gen += 1
        ld = Load(kind='tile', src=addr + ((ult * width + uls) * bpt) // 8, tmem=t.tmem,
                  words=t.line * (lrt - ult + 1), dxt=None, siz=siz, width=width, at=at, gen=self.gen)
        if siz == 3:
            raise RDPError('LOADTILE of 32-bit texels not modelled (at %s)' % at)
        rowbytes = ((lrs - uls + 1) * bpt + 7) // 8
        for r in range(lrt - ult + 1):
            row = bytearray(self.ram.rd(addr + (((ult + r) * width + uls) * bpt) // 8, rowbytes))
            row += bytes((-len(row)) % 8)
            for q in range(0, len(row), 8):
                d = row[q:q + 8]
                if r & 1:
                    d = d[4:8] + d[0:4]
                word = t.tmem + r * t.line + q // 8
                o = (word & 0x1FF) * 8
                self.tmem[o:o + 8] = d
                self._mark(word, ld)
        self.loads.append(ld)

    def _loadtlut(self, w0, w1, at):
        if self.timg is None:
            raise RDPError('LOADTLUT without SETTIMG at %s' % at)
        addr = self.timg[3]
        t = self.tiles[(w1 >> 24) & 7]
        uls = ((w0 >> 12) & 0xFFF) >> 2
        cnt = ((w1 >> 14) & 0x3FF) - uls + 1
        self.gen += 1
        ld = Load(kind='tlut', src=addr + uls * 2, tmem=t.tmem, words=cnt, dxt=None, siz=2,
                  width=self.timg[2], at=at, gen=self.gen)
        data = self.ram.rd(addr + uls * 2, cnt * 2)
        for i in range(cnt):
            e = data[2 * i:2 * i + 2]
            word = t.tmem + i
            o = (word & 0x1FF) * 8
            self.tmem[o:o + 8] = e * 4
            self._mark(word, ld)
        self.loads.append(ld)

    # -- decode
    def tile_dims(self, t):
        """F2 rectangle size in texels (10.2 coordinates; partial texels truncate)."""
        return (t.lrs >> 2) - (t.uls >> 2) + 1, (t.lrt >> 2) - (t.ult >> 2) + 1

    def decode_tile(self, ti, dims=None, need_loaded=True):
        """Decode render tile `ti` from TMEM as the RDP samples it.

        Returns a dict (docs/062 sec. 2): w,h (effective image: tile size on a
        clamped axis, 2^mask on a wrapped/mirrored one), mode_s/mode_t
        (0 wrap, 1 mirror, 2 clamp), rgba, indices (TLUT textures),
        palette (RGBA tuples), key, tile fields, provenance (src/tmem/line/dxt
        relative to the load that filled the tile's first word).
        dims=(W,H) decodes that rectangle instead (Rice comparisons at tile size)."""
        t = self.tiles[ti]
        if not (t.set & 1):
            raise RDPError('tile %d sampled but never set (G_SETTILE)' % ti)
        if not (t.set & 2):
            raise RDPError('tile %d sampled without G_SETTILESIZE' % ti)
        bits = SIZE_BITS[t.siz]
        tw, th = self.tile_dims(t)
        clamp_s = bool(t.cms & 2) or t.masks == 0
        clamp_t = bool(t.cmt & 2) or t.maskt == 0
        mir_s = bool(t.cms & 1) and t.masks > 0
        mir_t = bool(t.cmt & 1) and t.maskt > 0
        W = tw if clamp_s else (1 << t.masks)
        H = th if clamp_t else (1 << t.maskt)
        mode_s = 2 if clamp_s else (1 if mir_s else 0)
        mode_t = 2 if clamp_t else (1 if mir_t else 0)
        if dims is not None:
            W, H = dims
        # docs/062 sec. 2: a wrap period 2^mask larger than the tile is what the
        # RDP samples (stunt1 8x32 tile, masks 6: s runs on into the next TMEM
        # row; track5 64x24 CI8, maskt 5: rows 24-31 are the mip chain of the
        # same LOADBLOCK). The image covers the full period, read from TMEM;
        # texels outside the tile rectangle that the tile's own load(s) did not
        # write are DEFINED AS VALUE 0 (foreign_texels: another texture's data
        # was there; unknown_texels: never written in this walk) so the image
        # and key never depend on what an earlier draw left in TMEM.
        tt = self.textlut
        use_tlut = tt != 0 and bits in (4, 8)
        if t.fmt == 2 and not use_tlut:
            raise RDPError('tile %d is CI but TEXTLUT is off' % ti)
        if tt == 1:
            raise RDPError('TEXTLUT type 1 (invalid) in force')
        words_used = set()
        rect_words = set()
        word_of = []
        vals = []
        line_b = t.line * 8

        def coord(s, mask, mir):
            if mask:
                if mir and (s >> mask) & 1:
                    s = ~s
                s &= (1 << mask) - 1
            return s
        for y in range(H):
            ty = coord(y, t.maskt, mir_t)
            for x in range(W):
                sx = coord(x, t.masks, mir_s)
                if bits == 32:
                    o = (t.tmem * 8 + ty * line_b + sx * 2) & 0x7FF
                    if ty & 1:
                        o ^= 4
                    words_used.add(o >> 3)
                    words_used.add((o >> 3) + 256)
                    if x < tw and y < th:
                        rect_words.add(o >> 3)
                        rect_words.add((o >> 3) + 256)
                    word_of.append(o >> 3)
                    v = (self.tmem[o] << 24) | (self.tmem[o + 1] << 16) | (self.tmem[0x800 + o] << 8) | self.tmem[0x801 + o]
                else:
                    o = t.tmem * 8 + ty * line_b + (sx * bits) // 8
                    if ty & 1:
                        o ^= 4
                    o &= 0x7FF if use_tlut else 0xFFF
                    words_used.add(o >> 3)
                    if x < tw and y < th:
                        rect_words.add(o >> 3)
                    word_of.append(o >> 3)
                    b = self.tmem[o]
                    if bits == 4:
                        v = (b >> 4) if (sx & 1) == 0 else (b & 15)
                    elif bits == 8:
                        v = b
                    else:
                        v = (b << 8) | self.tmem[o + 1]
                vals.append(v)
        out = {'w': W, 'h': H, 'mode_s': mode_s, 'mode_t': mode_t, 'tile_w': tw, 'tile_h': th,
               'fmt': FMT.get(t.fmt, str(t.fmt)), 'fmt_id': t.fmt, 'bits': bits, 'siz': t.siz,
               'tile': ti, 'pal': t.pal, 'line': t.line, 'cms': t.cms, 'cmt': t.cmt,
               'masks': t.masks, 'maskt': t.maskt, 'shifts': t.shifts, 'shiftt': t.shiftt,
               'uls': t.uls, 'ult': t.ult, 'indices': None, 'palette': None, 'tlut': None,
               'tlut_type': TT_NAME[tt] if use_tlut else None}
        unloaded = [w for w in rect_words if not self.tmem_set[w & 0x1FF]]
        out['stale_words'] = len(unloaded)
        if unloaded and need_loaded:
            raise RDPError('tile %d samples %d TMEM words no executed load wrote (stale TMEM)'
                           % (ti, len(unloaded)))
        own = {id(self.word_load[w & 0x1FF]) for w in rect_words if self.word_load[w & 0x1FF] is not None}
        fz = unk = 0
        for i, wd in enumerate(word_of):
            ld = self.word_load[wd & 0x1FF]
            if ld is None:
                unk += 1
            elif id(ld) not in own:
                fz += 1
            else:
                continue
            vals[i] = 0             # not this texture's data: defined as texel value 0
        out['foreign_texels'] = fz
        out['unknown_texels'] = unk
        # provenance: the load that wrote the tile's first word
        ld = self.word_load[t.tmem & 0x1FF]
        if ld is not None:
            out['src'] = ld.src
            out['tmem'] = t.tmem - ld.tmem          # words into that load (rice CRC: src + tmem*8)
            out['dxt'] = ld.dxt if ld.dxt is not None else -1
            out['load_kind'] = ld.kind
            out['load_at'] = ld.at
            out['loads'] = sorted({'%08X' % self.word_load[w & 0x1FF].src for w in words_used
                                   if self.word_load[w & 0x1FF] is not None})
        else:
            out.update(src=0, tmem=t.tmem, dxt=-1, load_kind=None, load_at=None, loads=[])
        rgba = bytearray()
        if use_tlut:
            n = 16 if bits == 4 else 256
            first = 16 * t.pal if bits == 4 else 0
            pal16 = []
            for e in range(first, first + n):
                w = 256 + e
                if not self.tmem_set[w] and need_loaded and any(
                        (16 * t.pal if bits == 4 else 0) + v == e for v in set(vals)):
                    raise RDPError('tile %d: TLUT entry %d used but never loaded' % (ti, e))
                pal16.append((self.tmem[w * 8] << 8) | self.tmem[w * 8 + 1])
            conv = _ia16 if tt == 3 else _c16
            pal = [conv(v) for v in pal16]
            for v in vals:
                rgba += bytes(pal[v])
            tl = self.word_load[256 + first]
            out.update(indices=bytes(vals), palette=pal, pal16=pal16,
                       tlut={'addr': (tl.src + 2 * (256 + first - tl.tmem)) if tl else 0, 'first': first,
                             'count': n, 'type': TT_NAME[tt]})
        else:
            for v in vals:
                rgba += texel_rgba(t.fmt, bits, v)
        out['rgba'] = bytes(rgba)
        out['vals'] = vals
        out['key'] = texture_key(out)
        if dims is None and (W, H) != (tw, th):
            # the F2 rectangle as such (Rice and other plugins key textures by tile size)
            tv = self.decode_tile(ti, dims=(tw, th), need_loaded=False)
            out['tile_view'] = {k: tv[k] for k in ('w', 'h', 'rgba', 'indices', 'palette', 'vals')}
        return out

    def uv_transform(self, ti):
        """(su, sv, ou, ov): tile-relative 10.5 coordinate = raw*su*2^shift - ou
        for the vertex UV of a triangle sampling tile ti (G_TEXTURE scale,
        tile shift, uls/ult origin)."""
        t = self.tiles[ti]
        ss, st = self.tex_scale

        def sc(v):
            return 1.0 if v == 0xFFFF else v / 65536.0

        def sh(n):
            return 1.0 if n == 0 else (2.0 ** -n if n <= 10 else 2.0 ** (16 - n))
        return (sc(ss) * sh(t.shifts), sc(st) * sh(t.shiftt), t.uls * 8, t.ult * 8)


def key_bytes(d):
    """Canonical byte string hashed by texture_key (docs/062 sec. 3)."""
    b = bytearray(KEY_MAGIC)
    tt = {None: 0, 'RGBA16': 2, 'IA16': 3}[d.get('tlut_type')]
    b += struct.pack('>BBHHBBB', d['fmt_id'], d['siz'], d['w'], d['h'], d['mode_s'], d['mode_t'], tt)
    vals = d['vals']
    if d['bits'] <= 8:
        b += bytes(vals)
    elif d['bits'] == 16:
        b += struct.pack('>%dH' % len(vals), *vals)
    else:
        b += struct.pack('>%dI' % len(vals), *vals)
    if tt:
        pal = d['pal16']
        b += struct.pack('>H', len(pal)) + struct.pack('>%dH' % len(pal), *pal)
    return bytes(b)


def texture_key(d):
    """16 upper-case hex digits = first 8 bytes of SHA-256(key_bytes)."""
    return hashlib.sha256(key_bytes(d)).hexdigest()[:16].upper()
