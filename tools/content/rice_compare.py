#!/usr/bin/env python3
"""Compare decoded textures against Rice texture dumps (ground truth).

Rice (mupen64plus-video-rice, DumpTexturesToFiles=1) writes
  ci_bmp_with_pal_crc/<game>#<crc>#<fmt>#<size>#<palcrc>_ci.bmp  (indexed BMP + palette)
  png_all/<game>#<crc>#<fmt>#<size>_all.png                      (RGBA, non-CI)
A decoded texture VALIDATES ("exact") when its colour image equals a Rice
dump pixel for pixel: CI -> RGB of (indices through palette) identical to
the BMP's indices through the BMP palette (Rice may renumber duplicate
palette entries, so RGB, not raw indices, is compared); RGBA/IA/I -> RGBA
identical to the png_all dump (alpha included).
"indices" = same index image under a different palette (palette animation /
other session).

Content lookup alone cannot tell a WRONGLY decoded texture from one Rice never
dumped (both find no equal image). So every dump is ALSO indexed by the
texture CRC in its file name, and rice_crc() reproduces Rice's
CalculateRDRAMCRC (the plain C loop used when DumpTexturesToFiles=1) over the
texture's RDRAM rows. Without a content match the verdict is then:
  "mismatch" = Rice dumped a texture with this CRC/fmt/size (same RDRAM bytes)
               and its image differs from ours -> our decode is wrong;
  "indices"  = (CI) the CRC-keyed dump has our index image, other palette;
  "none"     = no dump with this CRC: Rice never saw these bytes.
The CRC model is itself checked by test_content.py: it must reproduce the CRC
in the file name of the content-matched dump for >= 97 % of "exact" verdicts
(the rest are textures whose pixels equal another texture's dump).
CI dumps (BMP) carry RGB only; alpha of CI textures is compared where Rice
also wrote ci_by_png/*_ciByRGBA.png for the same file stem; the check()
result's third field is 'equal' / 'differs' / None (not compared). A
'differs' does not by itself make a mismatch: palette ALPHA bits vary between
sessions without changing Rice's palette CRC (T4 holds two copies of TLUT
802A20A8's palette differing only in entry 0's alpha bit, 0x6319 / 0x6318;
Rice's RGBA dump came from the other one). Non-CI textures are always
compared as RGBA.
Dims must match exactly (Rice decodes through its own TMEM model), except
for the references/tracks-and-roads.md 'crop' verdict (_crop_check): Rice filed the same RDRAM
bytes under larger power-of-two dims and our image is its top-left region.
(merged from the tools/content_stunt copy, references/display-lists-and-textures.md.)
"""
import os, struct, zlib, hashlib


def read_bmp(path):
    b = open(path, 'rb').read()
    off = struct.unpack_from('<I', b, 10)[0]
    hsz, w, h, _, bpp = struct.unpack_from('<IiiHH', b, 14)
    ncol = struct.unpack_from('<I', b, 46)[0] or (1 << bpp)
    pal = [tuple(b[14 + hsz + 4 * i + k] for k in (2, 1, 0)) for i in range(ncol)]
    stride = ((w * bpp + 31) // 32) * 4
    rows = []
    for y in range(abs(h)):
        ry = (abs(h) - 1 - y) if h > 0 else y
        row = b[off + ry * stride: off + ry * stride + stride]
        if bpp == 4:
            rows.append(bytes(((row[x >> 1] >> 4) if (x & 1) == 0 else (row[x >> 1] & 15)) for x in range(w)))
        elif bpp == 8:
            rows.append(bytes(row[:w]))
        else:
            raise ValueError('bmp bpp %d' % bpp)
    return w, abs(h), b''.join(rows), pal


def read_png_rgba(path):
    b = open(path, 'rb').read()
    w, h, bd, ct = struct.unpack('>IIBB', b[16:26])
    pos, idat = 8, b''
    while pos < len(b):
        ln = struct.unpack('>I', b[pos:pos + 4])[0]
        t = b[pos + 4:pos + 8]
        if t == b'IDAT':
            idat += b[pos + 8:pos + 8 + ln]
        pos += 12 + ln
    raw = zlib.decompress(idat)
    bpp = {6: 4, 2: 3}[ct]
    stride = w * bpp
    out = bytearray()
    prev = bytearray(stride)
    for y in range(h):
        ft = raw[y * (stride + 1)]
        line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0
            up = prev[i]
            c = prev[i - bpp] if i >= bpp else 0
            if ft == 1: line[i] = (line[i] + a) & 255
            elif ft == 2: line[i] = (line[i] + up) & 255
            elif ft == 3: line[i] = (line[i] + ((a + up) >> 1)) & 255
            elif ft == 4:
                p = a + up - c
                pa, pb, pc = abs(p - a), abs(p - up), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else (up if pb <= pc else c))) & 255
        prev = line
        if bpp == 3:
            out += b''.join(bytes(line[i:i + 3]) + b'\xff' for i in range(0, stride, 3))
        else:
            out += line
    return w, h, bytes(out)


def rice_crc(ram, addr, w, h, size, pitch):
    """Rice CalculateRDRAMCRC (C path). size: 0=4b 1=8b 2=16b 3=32b. Rice reads
    host-endian u32 from mupen's word-swapped RDRAM, i.e. the big-endian N64
    word when aligned; unaligned reads mix bytes (handled via addr ^ 3)."""
    bpl = ((w << size) + 1) // 2
    c = 0
    p = addr
    for y in range(h - 1, -1, -1):
        esi = 0
        for x in range(bpl - 4, -1, -4):
            o = p + x
            if o & 3:
                esi = int.from_bytes(bytes(ram.rd((o + k) ^ 3, 1)[0] for k in range(4)), 'little')
            else:
                esi = ram.u32(o)
            esi ^= x
            c = (((c << 4) & 0xFFFFFFFF) + ((c >> 28) & 15) + esi) & 0xFFFFFFFF
        c = (c + (esi ^ y)) & 0xFFFFFFFF
        p += pitch
    return c


def tex_crc(ram, tex):
    """CRC Rice files this decoded texture under (textures.decode() dict)."""
    size = {4: 0, 8: 1, 16: 2, 32: 3}[tex['bits']]
    pitch = tex['line'] * (16 if size == 3 else 8)
    return rice_crc(ram, tex['src'] + tex['tmem'] * 8, tex['w'], tex['h'], size, pitch)


def same_index_image(ours, pal, theirs, rpal, tol=12, steps=2):
    """True when two CI index images are the same picture up to Rice's index
    merging. Rice writes the TMEM index but merges palette entries of equal
    colour in ITS palette, so Rice's index must be a FUNCTION f of ours (a
    misplaced row/texel breaks that) and f must be explainable as merging:
      (a) every a maps to itself or to an index whose colour in OUR palette
          is within `steps` 5-bit steps per channel (same alpha) -- holds
          whatever palette Rice had (a recoloured variant, e.g. T4's green
          vs blue foliage, or a runtime-dimmed one), or
      (b) Rice's colour for a, rpal[f(a)], is our pal[a] times one per-channel
          factor k (least squares) within `tol` levels -- the runtime-dimmed
          palette case (Finding 9), where dimming rounding may merge entries
          further apart.
    A pure relabeling (e.g. two swapped rows of a row-constant gradient) or
    a degenerate many-to-one mapping fails both."""
    if len(ours) != len(theirs):
        return False
    f = {}
    for a, b in zip(ours, theirs):
        if f.setdefault(a, b) != b:
            return False
    near = lambda c, d: c[3] == d[3] and max(abs((c[q] >> 3) - (d[q] >> 3)) for q in range(3)) <= steps
    if all(b == a or (b < len(pal) and near(pal[a], pal[b])) for a, b in f.items()):
        return True
    pairs = [(pal[a], rpal[b]) for a, b in f.items() if b < len(rpal)]
    if len(pairs) != len(f):
        return False
    for q in range(3):
        so = sum(o[q] * o[q] for o, r in pairs)
        k = sum(o[q] * r[q] for o, r in pairs) / so if so else 1.0
        if any(abs(r[q] - k * o[q]) > tol for o, r in pairs):
            return False
    return True


def _crc_of(fname):
    parts = fname.split('#')
    return int(parts[1], 16), int(parts[2]), int(parts[3].split('_')[0])


class RiceIndex:
    def __init__(self, root):
        self.root = root
        self.ci = {}     # (w,h,sha(indices)) -> [(file, palette)]
        self.cirgb = {}  # (w,h,sha(rgb)) -> file
        self.rgba = {}   # (w,h,sha(rgba)) -> [file]
        self.n_ci = self.n_rgba = 0
        self.bycrc = {}  # (crc, fmt, size) -> [(file, w, h, kind, payload)]
        self.cirgba = {}  # file stem (crc#fmt#size#palcrc) -> rgba png path
        d = os.path.join(root, 'ci_by_png')
        if os.path.isdir(d):
            for f in os.listdir(d):
                if f.endswith('_ciByRGBA.png'):
                    self.cirgba[f[:-len('_ciByRGBA.png')]] = os.path.join(d, f)
        d = os.path.join(root, 'ci_bmp_with_pal_crc')
        if os.path.isdir(d):
            for f in os.listdir(d):
                if not f.endswith('.bmp'):
                    continue
                try:
                    w, h, idx, pal = read_bmp(os.path.join(d, f))
                except Exception:
                    continue
                self.ci.setdefault((w, h, hashlib.sha1(idx).digest()), []).append((f, pal))
                rgb = b''.join(bytes(pal[i]) if i < len(pal) else b'\0\0\0' for i in idx)
                self.cirgb.setdefault((w, h, hashlib.sha1(rgb).digest()), f)
                self.bycrc.setdefault(_crc_of(f), []).append((f, w, h, 'ci', (idx, pal)))
                self.n_ci += 1
        d = os.path.join(root, 'png_all')
        if os.path.isdir(d):
            for f in os.listdir(d):
                if f.endswith('_all.png'):
                    try:
                        w, h, px = read_png_rgba(os.path.join(d, f))
                    except Exception:
                        continue
                    self.rgba.setdefault((w, h, hashlib.sha1(px).digest()), []).append(f)
                    self.bycrc.setdefault(_crc_of(f), []).append((f, w, h, 'rgba', px))
                    self.n_rgba += 1

    def _alpha(self, f, tex):
        """CI exact on RGB: compare RGBA against ci_by_png when Rice wrote it.
        -> True (alpha equal), False (alpha differs), None (no RGBA dump)."""
        p = self.cirgba.get(f[:-len('_ci.bmp')])
        if not p:
            return None
        w, h, px = read_png_rgba(p)
        return (w, h) == (tex['w'], tex['h']) and px == tex['rgba']

    def check(self, tex, ram=None):
        """-> (verdict, rice file or None, alpha) with alpha 'equal' |
        'differs' | None (not compared)
        verdict: 'exact' | 'indices' | 'mismatch' | 'none' (see module doc).
        Without ram the CRC lookup is skipped ('none' then also covers
        wrong decodes -- callers that validate must pass ram)."""
        w, h = tex['w'], tex['h']
        if tex['indices'] is not None:
            rgb = b''.join(tex['rgba'][i:i + 3] for i in range(0, len(tex['rgba']), 4))
            f = self.cirgb.get((w, h, hashlib.sha1(rgb).digest()))
            if f:
                a = self._alpha(f, tex)
                return 'exact', f, {True: 'equal', False: 'differs', None: None}[a]
            hits = self.ci.get((w, h, hashlib.sha1(tex['indices']).digest()))
            if hits:
                return 'indices', hits[0][0], None
        else:
            hits = self.rgba.get((w, h, hashlib.sha1(tex['rgba']).digest()))
            if hits:
                return 'exact', hits[0], 'equal'
        if ram is None:
            return 'none', None, None
        fmt = {'RGBA': 0, 'YUV': 1, 'CI': 2, 'IA': 3, 'I': 4}[tex['fmt']]
        size = {4: 0, 8: 1, 16: 2, 32: 3}[tex['bits']]
        if ((w << size) + 1) // 2 < 4:
            # references/display-lists-and-textures.md: rows narrower than 4 bytes give Rice's CRC loop no
            # iterations (every 4x4 CI4 mip hashes to 0x00000006): the CRC
            # says nothing about the content, so it cannot convict or clear.
            return 'none', None, None
        same = [e for e in self.bycrc.get((tex_crc(ram, tex), fmt, size), []) if (e[1], e[2]) == (w, h)]
        if not same:
            return self._crop(tex, ram, fmt, size)
        for f, rw, rh, kind, payload in same:
            if kind == 'ci' and same_index_image(tex['indices'], tex['palette'], payload[0], payload[1]):
                return 'indices', f, None
        return 'mismatch', same[0][0], None


def _p2(n):
    p = 1
    while p < n:
        p <<= 1
    return p


def _crop_check(self, tex, ram, fmt, size):
    """references/tracks-and-roads.md: Rice files some textures under power-of-two dims larger than
    the tile size the game sets (e.g. our CI8 64x24 -> Rice 64x32: Rice sizes
    the texture from the tile mask). Rice's CRC is then computed over w' x h'
    rows of the SAME RDRAM image, so recompute it for each larger power-of-two
    candidate (up to 256; the mask can exceed the next power of two, e.g. our
    CI4 32x12 -> Rice 32x64); a dump with that CRC/fmt/size/dims is the same bytes, and our
    w x h image must equal its top-left w x h region (CI: on RGB of the
    palette, or the same index image up to Rice's palette merging), else
    'mismatch'. -> ('crop', file, None) | ('mismatch', file, None) | none."""
    w, h = tex['w'], tex['h']
    pitch = tex['line'] * (16 if size == 3 else 8)
    ws = [w] + [x for x in (8, 16, 32, 64, 128, 256) if x >= w and x != w]
    hs = [h] + [x for x in (8, 16, 32, 64, 128, 256) if x >= h and x != h]
    for cw, ch in sorted({(a, b) for a in ws for b in hs} - {(w, h)}, key=lambda d: d[0] * d[1]):
        crc = rice_crc(ram, tex['src'] + tex['tmem'] * 8, cw, ch, size, pitch)
        for f, rw, rh, kind, payload in self.bycrc.get((crc, fmt, size), []):
            if (rw, rh) != (cw, ch):
                continue
            if kind == 'ci':
                idx, pal = payload
                cidx = b''.join(idx[y * rw:y * rw + w] for y in range(h))
                rgb = [pal[i] if i < len(pal) else (0, 0, 0) for i in cidx]
                ours = [tuple(tex['rgba'][4 * i:4 * i + 3]) for i in range(w * h)]
                if tex['indices'] is not None and (rgb == ours or same_index_image(tex['indices'], tex['palette'], cidx, pal)):
                    return 'crop', f, None
            else:
                crop = b''.join(payload[4 * y * rw:4 * (y * rw + w)] for y in range(h))
                if crop == tex['rgba']:
                    return 'crop', f, None
            return 'mismatch', f, None
    return 'none', None, None


RiceIndex._crop = _crop_check


class MultiRice:
    """Several Rice dump directories (e.g. the user's archive + this agent's
    private same-session dumps). A mismatch in ANY directory wins (it is
    evidence of a wrong decode), then exact > indices > none."""
    RANK = {'mismatch': 4, 'exact': 3, 'crop': 2, 'indices': 1, 'none': 0}

    def __init__(self, roots):
        self.parts = [RiceIndex(r) for r in roots if os.path.isdir(r)]
        self.n_ci = sum(p.n_ci for p in self.parts)
        self.n_rgba = sum(p.n_rgba for p in self.parts)

    def check(self, tex, ram=None):
        best = ('none', None, None)
        for p in self.parts:
            r = p.check(tex, ram)
            if self.RANK[r[0]] > self.RANK[best[0]]:
                best = r
        return best
