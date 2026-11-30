#!/usr/bin/env python3
"""Content-pipeline validation suite (stdlib only; references/tracks-and-roads.md, references/display-lists-and-textures.md). Run via test.sh.

Self-contained checks always run (synthetic RSP/RDP streams through the TMEM
model, Rice fixture slices, exported files, GLB decode, UV/tile fit). Checks
that need the archived RDRAM dumps (dumps/) or Rice texture dumps print SKIP
when those are absent. --quick skips the re-extraction / Rice / census passes.
The per-object render-vs-emulator check is test_frames.py (needs numpy+PIL).
Exit 0 only if every executed check passes.
"""
import base64, glob, hashlib, json, math, os, struct, subprocess, sys, tempfile
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rdp, dlwalk, rice_compare, glb, texexport, f3dex2, export_all, paths

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
RES = paths.MESHES            # single resources folder: meshes/ + textures/<KEY>.png
FAIL = []
NPASS = [0]
VENUES = [v[0] for v in export_all.VENUES + export_all.STUNTS]
CARS = ['car_%02d' % i for i in range(13)]


def check(cond, msg):
    if cond:
        NPASS[0] += 1
        print('PASS', msg)
    else:
        FAIL.append(msg)
        print('FAIL', msg)


def skip(msg):
    print('SKIP:', msg)


class SliceRAM:
    """Sparse big-endian RDRAM made of (address, bytes) segments."""
    def __init__(self, segs):
        self.segs = sorted(segs)
        self.path = 'fixture'

    def rd(self, a, n):
        for s, b in self.segs:
            if s <= a and a + n <= s + len(b):
                return b[a - s:a - s + n]
        raise IndexError('fixture RAM has no bytes at %08x+%d' % (a, n))

    def u32(self, a): return struct.unpack('>I', self.rd(a, 4))[0]
    def u16(self, a): return struct.unpack('>H', self.rd(a, 2))[0]
    def s16(self, a): return struct.unpack('>h', self.rd(a, 2))[0]
    def f32(self, a): return struct.unpack('>f', self.rd(a, 4))[0]


class FillRAM(SliceRAM):
    """SliceRAM that reads bytes outside the segments as zero (fixture slices
    hold only the bytes a texture's tile rows occupy, not its whole load)."""
    def rd(self, a, n):
        out = bytearray(n)
        for s, b in self.segs:
            lo, hi = max(a, s), min(a + n, s + len(b))
            if lo < hi:
                out[lo - a:hi - a] = b[lo - s:hi - s]
        return bytes(out)


def cmd(*ws):
    return struct.pack('>%dI' % len(ws), *ws)


def settimg(fmt, siz, width, addr):
    return cmd(0xFD000000 | (fmt << 21) | (siz << 19) | (width - 1), addr & 0x7FFFFFFF)


def settile(tile, fmt, siz, line, tmem, pal=0, cmt=0, maskt=0, shiftt=0, cms=0, masks=0, shifts=0):
    return cmd(0xF5000000 | (fmt << 21) | (siz << 19) | (line << 9) | tmem,
               (tile << 24) | (pal << 20) | (cmt << 18) | (maskt << 14) | (shiftt << 10) | (cms << 8) | (masks << 4) | shifts)


def settilesize(tile, w, h, uls=0, ult=0):
    return cmd(0xF2000000 | ((uls * 4) << 12) | (ult * 4), (tile << 24) | (((uls + w - 1) * 4) << 12) | ((ult + h - 1) * 4))


def loadblock(tile, texels, dxt):
    return cmd(0xF3000000, (tile << 24) | ((texels - 1) << 12) | dxt)


def loadtlut(tile, count):
    return cmd(0xF0000000, (tile << 24) | ((count - 1) << 14))


def texture(tile, level, on=1, s=0xFFFF, t=0xFFFF):
    return cmd(0xD7000000 | (level << 11) | (tile << 8) | (on << 1), (s << 16) | t)


TEXTLUT_RGBA16 = cmd(0xE3001001, 0x00008000)
TWO_CYCLE = cmd(0xE3000A01, 0x00100000)
TEXEL_COMBINE = cmd(0xFC121824, 0xFF33FFFF)         # texel0 x shade
SHADE_COMBINE = cmd(0xFCFFFFFF, 0xFFFE7C38)          # shade, alpha 1 (2-cycle form)
POOL = 0x80100000
VERTS = b''.join(struct.pack('>6h4B', x, y, z, 0, u, v, 255, 255, 255, 255)
                 for (x, y, z, u, v) in ((0, 0, 0, 0, 0), (16, 0, 0, 32, 0), (16, 0, 16, 32, 32), (0, 0, 16, 0, 32)))
VTX4 = cmd(0x01000000 | (4 << 12) | (4 << 1), POOL & 0x7FFFFFFF)
TRI2 = struct.pack('>8B', 0x06, 0, 2, 4, 0, 0, 4, 6)
TRI1 = struct.pack('>8B', 0x05, 2, 4, 6, 0, 0, 0, 0)
END = cmd(0xDF000000, 0)


def run(ram, start, omh=1 << 20):
    w = dlwalk.Walker(ram)
    w.st.omh = omh
    out = []
    w.run(start, out.append)
    return out, w


# ------------------------------------------------------------------ RDP model
def t_rdp_units():
    # 1. LOADBLOCK odd-line swap: the same 8x4 CI8 image loaded plain with dxt
    #    (hardware swaps odd lines on load) and pre-interleaved with dxt=0
    #    (swap on sampling only) must decode identically, and as the image.
    img = bytes(range(32))                                        # 8 texels/row = 1 word/row
    pre = b''.join(img[r * 8:(r + 1) * 8] if r % 2 == 0 else img[r * 8 + 4:r * 8 + 8] + img[r * 8:r * 8 + 4]
                   for r in range(4))
    pal = b''.join(struct.pack('>H', (i << 11) | (i << 6) | (i << 1) | 1) for i in range(32)) + bytes(448)
    keys, rows = [], []
    for data, dxt in ((img, 0x800), (pre, 0)):
        prog = (settimg(0, 2, 1, 0x80300000) + settile(7, 0, 2, 0, 0) + loadblock(7, 16, dxt) +
                settile(0, 2, 1, 1, 0) + settilesize(0, 8, 4) +
                settimg(0, 2, 1, 0x80301000) + settile(7, 0, 0, 0, 256) + loadtlut(7, 256) + TEXTLUT_RGBA16 + END)
        st = rdp.RDPState(SliceRAM([(0x80200000, prog), (0x80300000, data), (0x80301000, pal)]))
        a = 0x80200000
        while True:
            w0, w1 = struct.unpack('>II', prog[a - 0x80200000:a - 0x80200000 + 8])
            if w0 >> 24 == 0xDF:
                break
            st.execute(w0, w1)
            a += 8
        d = st.decode_tile(0)
        keys.append(d['key'])
        rows.append(d['indices'])
    check(rows[0] == img and rows[1] == img and keys[0] == keys[1],
          'LOADBLOCK: dxt>0 (swap on load) and dxt=0 pre-interleaved (swap on sample) give the same image and key')
    # 2. effective dims / address modes
    def tile_after(*cmds_, tmemdata=bytes(range(256)) * 16):
        st = rdp.RDPState(SliceRAM([(0x80300000, tmemdata)]))
        for c in (settimg(0, 2, 1, 0x80300000) + settile(7, 0, 2, 0, 0) + loadblock(7, 2048, 0),) + cmds_:
            for i in range(0, len(c), 8):
                st.execute(*struct.unpack('>II', c[i:i + 8]))
        return st.decode_tile(0)
    d = tile_after(settile(0, 4, 1, 2, 0, masks=0, maskt=0), settilesize(0, 16, 8))
    check((d['w'], d['h'], d['mode_s'], d['mode_t']) == (16, 8, 2, 2),
          'mask 0 -> axis clamps at the tile size (RDP clamp-enable = cm&2 || mask==0)')
    d = tile_after(settile(0, 4, 1, 2, 0, masks=5, maskt=3, cms=1), settilesize(0, 16, 8))
    check((d['w'], d['h'], d['mode_s'], d['mode_t']) == (32, 8, 1, 0),
          'wrap period 2^mask > tile: image = 32x8 period (mirror s / wrap t)')
    d = tile_after(settile(0, 4, 1, 2, 0, masks=3, maskt=3), settilesize(0, 16, 8))
    check((d['w'], d['h']) == (8, 8) and d['indices'] is None and d['rgba'][0:4] == bytes((0,) * 4),
          'mask 3 < tile 16: image = 8x8 period (texels past 2^mask repeat)')
    # 3. G_TEXTURE off / non-texel combiner -> SHADE; texel combiner -> textured
    prog = (settimg(4, 1, 8, 0x80300000) + settile(7, 4, 1, 0, 0) + loadblock(7, 64, 0x800) +
            settile(0, 4, 1, 1, 0) + settilesize(0, 8, 8) + END)
    base = [(POOL, VERTS), (0x80200000, prog), (0x80300000, bytes(range(64)))]
    s1 = VTX4 + cmd(0xDE000000, 0x00200000) + texture(0, 0, on=0) + TEXEL_COMBINE + TRI1 + END
    s2 = VTX4 + cmd(0xDE000000, 0x00200000) + texture(0, 0) + SHADE_COMBINE + TRI1 + END
    s3 = VTX4 + cmd(0xDE000000, 0x00200000) + texture(0, 0) + TEXEL_COMBINE + TRI1 + END
    r = [run(SliceRAM(base + [(0x80101000, s)]), 0x80101000)[0][0].tex for s in (s1, s2, s3)]
    check(r[0] == dlwalk.SHADE and r[1] == dlwalk.SHADE and r[2] not in (None, dlwalk.SHADE),
          'G_TEXTURE off -> SHADE; combiner without texel inputs -> SHADE; texel combiner -> TMEM key')
    # 4. TEXTLUT on an I4 tile: the RDP indexes the TLUT with any 4/8-bit texel
    st = rdp.RDPState(SliceRAM([(0x80300000, bytes([0x12] * 64)), (0x80301000, pal)]))
    for c in (settimg(0, 2, 1, 0x80300000), settile(7, 0, 2, 0, 0), loadblock(7, 32, 0x800),
              settile(0, 4, 0, 1, 0), settilesize(0, 16, 4), settimg(0, 2, 1, 0x80301000),
              settile(7, 0, 0, 0, 256), loadtlut(7, 16), TEXTLUT_RGBA16):
        st.execute(*struct.unpack('>II', c))
    d = st.decode_tile(0)
    check(d['palette'] is not None and d['rgba'][:4] == bytes(rdp._c16(struct.unpack('>H', pal[2:4])[0])),
          'TEXTLUT on + I4 tile: texel value 1 -> TLUT entry 1 (en_tlut applies to every 4/8-bit format)')
    # 5. UV transform: G_TEXTURE scale 0.5, shift 1 (>>1), uls 2
    st = rdp.RDPState(None)
    st.execute(*struct.unpack('>II', texture(0, 0, s=0x8000, t=0xFFFF)))
    st.execute(*struct.unpack('>II', settile(0, 4, 1, 1, 0, shifts=1)))
    st.execute(*struct.unpack('>II', settilesize(0, 8, 8, uls=2)))
    check(dlwalk.apply_uv((0, 0, 0, 512, 64, None), st.uv_transform(0)) == [512 * 0.5 * 0.5 - 2 * 32, 64],
          'UV transform: s * G_TEXTURE scale * 2^-shift - uls*8 (10.5) ; t untouched at scale 0xFFFF')


def t_wheel_synthetic():
    """The wheel pattern: ONE LOADBLOCK holds a 32x32 CI4 (tile
    0, palette 0) and a 32x8 CI4 (tile 2, palette 1); the stream draws with
    G_TEXTURE tile 0 then tile 2. New walker: two keys, the second with
    palette-1 colours. Legacy f3dex2.walk (one texture per program): both
    triangles get the same texture -- the bug this suite must catch."""
    hub = bytes([0x01] * 512)                 # 32x32 CI4, every texel index 0/1 -> 0x01 pattern
    tread = bytes([0x23] * 128)               # 32x8 CI4 indices 2/3
    texels = hub + tread
    pal = b''.join(struct.pack('>H', 0x0001 | (i << 11)) for i in range(16)) + \
        b''.join(struct.pack('>H', 0x0001 | (i << 1)) for i in range(16))
    prog = (settimg(0, 2, 1, 0x80300000) + settile(7, 0, 2, 0, 0) + loadblock(7, len(texels) // 2, 0x200) +
            settile(0, 2, 0, 2, 0, pal=0, masks=5, maskt=5) + settilesize(0, 32, 32) +
            settile(2, 2, 0, 2, 64, pal=1, masks=5, maskt=3) + settilesize(2, 32, 8) +
            settimg(0, 2, 1, 0x80301000) + settile(7, 0, 0, 0, 256) + loadtlut(7, 32) + TEXTLUT_RGBA16 + END)
    stream = (VTX4 + TEXEL_COMBINE + cmd(0xDE000000, 0x00200000) + texture(0, 0) + TRI1 +
              texture(2, 0) + TRI1 + END)
    ram = SliceRAM([(POOL, VERTS), (0x80101000, stream), (0x80200000, prog), (0x80300000, texels),
                    (0x80301000, pal)])
    out, w = run(ram, 0x80101000)
    k0, k2 = out[0].tex, out[1].tex
    d2 = w.textures.get(k2, {})
    check(k0 != k2 and (d2.get('w'), d2.get('h'), d2.get('pal')) == (32, 8, 1) and
          d2['rgba'][:4] == bytes(rdp._c16(struct.unpack('>H', pal[32 + 4:32 + 6])[0])),
          'two textures in one TMEM load: tile 0 -> 32x32 pal 0, tile 2 -> 32x8 pal 1 (index 2 -> palette-1 entry 2)')
    old = f3dex2.walk(ram, 0x80101000, allow=f3dex2.TRACK_ALLOW)
    check(old.tris[0][1] == old.tris[1][1],
          'negative control: the legacy walker gives both triangles the same texture (the wheel bug)')


def t_texture_fixtures():
    """Rice-dump fixture slices (T1): the program + texel/TLUT bytes, run through
    the TMEM model, decode pixel-identical to the Rice dump."""
    fx = os.path.join(HERE, 'fixtures', 't1_texture_slices.json')
    if not os.path.exists(fx):   # RDRAM / Rice-dump bytes: not in the repository, like the dumps
        return skip('texture fixture slices (fixtures/t1_texture_slices.json, rice_*) not present')
    picks = json.load(open(fx))
    for p in picks:
        ram = FillRAM([(a, base64.b64decode(b)) for a, b in p['segments']])
        st = rdp.RDPState(ram)
        a = int(p['key'], 16)
        while ram.u32(a) >> 24 != 0xDF:
            st.execute(ram.u32(a), ram.u32(a + 4))
            a += 8
        d = st.decode_tile(0)
        img = dict(d)
        if 'tile_view' in d:
            img.update(d['tile_view'])
        f = os.path.join(HERE, 'fixtures', p['fixture'])
        if f.endswith('.bmp'):
            w, h, idx, palr = rice_compare.read_bmp(f)
            rice_rgb = b''.join(bytes(palr[i]) for i in idx)
            mine = b''.join(img['rgba'][i:i + 3] for i in range(0, len(img['rgba']), 4))
        else:
            w, h, rice_rgb = rice_compare.read_png_rgba(f)
            mine = img['rgba']
        check((w, h) == (img['w'], img['h']) and mine == rice_rgb,
              'texture program %s %s decodes (TMEM model) pixel-identical to Rice dump %s' % (p['key'], p['class'], p['rice_file']))


def t_dlwalk_semantics():
    cmds = VTX4 + TRI2 + TRI1 + END
    out, w = run(SliceRAM([(POOL, VERTS), (0x80101000, cmds)]), 0x80101000)
    got = [tuple(tuple(v[:3]) for v in t.v) for t in out]
    check(got == [((0, 0, 0), (16, 0, 0), (16, 0, 16)), ((0, 0, 0), (16, 0, 16), (0, 0, 16)),
                  ((16, 0, 0), (16, 0, 16), (0, 0, 16))], 'dlwalk: F3DEX2 VTX/TRI2/TRI1 semantics')

    def tri_w1(a, b, c):
        return ((a * 2) << 16) | ((b * 2) << 8) | (c * 2)
    quads = cmd(0x07000000 | tri_w1(0, 1, 2), tri_w1(0, 2, 3), 0x07000000 | tri_w1(1, 2, 3), tri_w1(1, 3, 0))
    out, w = run(SliceRAM([(POOL, VERTS), (0x80101000, VTX4 + quads + END)]), 0x80101000)
    V = ((0, 0, 0), (16, 0, 0), (16, 0, 16), (0, 0, 16))
    check([tuple(tuple(v[:3]) for v in t.v) for t in out] == [(V[0], V[1], V[2]), (V[0], V[2], V[3]),
                                                              (V[1], V[2], V[3]), (V[1], V[3], V[0])],
          'dlwalk: G_QUAD 0x07 (gbi.h gSP1Quadrangle flag 0/1) -> 4 tris')
    for bad, what in ((cmd(0x02000000, 0), 'unknown opcode 0x02'), (cmd(0xDA380000, 0x00100000), 'G_MTX in a stream')):
        try:
            run(SliceRAM([(POOL, VERTS), (0x80101000, VTX4 + bad + TRI1 + END)]), 0x80101000)
            check(False, '%s raises UnknownCommand' % what)
        except dlwalk.UnknownCommand:
            check(True, '%s raises UnknownCommand' % what)
    import track_mesh
    br = VTX4 + cmd(0xDE010000, (0x80101000 + 32) & 0x7FFFFFFF) + TRI1 + TRI1 + TRI2 + END
    ram = SliceRAM([(POOL, VERTS), (0x80101000, br)])
    w = track_mesh.StreamWalker(ram, rdp.RDPState(ram))
    w.st.omh = 1 << 20
    out = []
    w.run(0x80101000, out.append)
    check(len(out) == 2 and len(w.skipped) == 2, 'G_DL_NOPUSH branch skips the block (2 drawn, 2 reported skipped)')


def t_texkey_c():
    """tools/content/texkey.c (the renderer's reference) reproduces rdp.texture_key."""
    cc = None
    for c in ('cc', 'clang', 'gcc'):
        if subprocess.run(['which', c], capture_output=True).returncode == 0:
            cc = c
            break
    if not cc:
        skip('no C compiler (texkey.c cross-check)')
        return
    with tempfile.TemporaryDirectory() as td:
        exe = os.path.join(td, 'texkey')
        r = subprocess.run([cc, '-O2', '-Wall', '-Werror', '-DTEXKEY_MAIN', '-o', exe, os.path.join(HERE, 'texkey.c')],
                           capture_output=True, text=True)
        check(r.returncode == 0, 'texkey.c compiles with -Wall -Werror %s' % r.stderr[:200])
        if r.returncode:
            return
        texs = []
        dump = os.path.join(export_all.D, 'car_03_race.bin')
        if os.path.exists(dump):
            from rdram import RDRAM
            import car_extract
            tx = car_extract.extract(RDRAM(dump), 4)[1]
            texs = list(tx.items())
        else:
            skip('car_03 dump missing: texkey.c checked on synthetic textures only')
        # synthetic: every format/size, with and without TLUT
        for fmt, siz, n in ((0, 2, 16), (0, 3, 16), (2, 0, 64), (2, 1, 64), (3, 1, 64), (4, 0, 64), (3, 2, 16)):
            d = {'fmt_id': fmt, 'siz': siz, 'w': n // 4, 'h': 4, 'mode_s': 0, 'mode_t': 2,
                 'bits': rdp.SIZE_BITS[siz], 'vals': [(i * 37) & ((1 << rdp.SIZE_BITS[siz]) - 1) for i in range(n)],
                 'tlut_type': 'RGBA16' if fmt == 2 else None, 'pal16': list(range(16 if siz == 0 else 256))}
            texs.append((rdp.texture_key(d), d))
        blob = b''
        for k, d in texs:
            tt = {None: 0, 'RGBA16': 2, 'IA16': 3}[d['tlut_type']]
            pal = d.get('pal16', []) if tt else []
            blob += struct.pack('<BBHHBBBH', d['fmt_id'], d['siz'], d['w'], d['h'], d['mode_s'], d['mode_t'], tt, len(pal))
            blob += struct.pack('<%dI' % len(d['vals']), *d['vals']) + struct.pack('<%dH' % len(pal), *pal)
        got = subprocess.run([exe], input=blob, capture_output=True).stdout.decode().split()
        check(got == [k for k, _ in texs], 'texkey.c == rdp.texture_key on %d textures (real car + synthetic formats)'
              % len(texs))


# ------------------------------------------------------------------ exported files
def asset_paths(n):
    """-> (mesh, manifest, texture dir (resources textures/), asset dir, GLB scale, GLB mirror)."""
    if n.startswith('car_'):
        return (paths.mesh_path(n), paths.manifest_path(n), paths.TEXTURES, os.path.join(ROOT, 'assets', 'cars', n),
                0.3048 / 16, (-1, 1, 1))
    return (paths.mesh_path(n), paths.manifest_path(n), paths.TEXTURES, os.path.join(ROOT, 'assets', 'tracks', n),
            0.3048, (1, 1, -1))


def t_exports():
    names = VENUES + CARS
    present = [n for n in names if os.path.exists(asset_paths(n)[0])]
    check(len(present) == len(names), 'exports present: %d/%d (6 tracks, 8 battles, 4 stunts, obstacle, 13 cars)'
          % (len(present), len(names)))
    for n in present:
        mp, manp, rdir, adir, sc, mi = asset_paths(n)
        mesh = json.load(open(mp))
        man = json.load(open(manp))
        keys = set(t['tex'] for t in mesh['triangles'])
        sheen_keys = set()
        if n.startswith('car_') and os.path.exists(os.path.join(RES, n + '_sheen.json')):
            sheen_keys = {t['tex'] for t in json.load(open(os.path.join(RES, n + '_sheen.json')))['triangles']}
        check((keys | sheen_keys) - {dlwalk.SHADE} == set(man) and dlwalk.SHADE not in man,
              '%s: every textured triangle\'s key resolves; manifest == mesh keys (+ SHEEN %d) (%d) + SHADE'
              % (n, len(sheen_keys), len(man)))
        bad = []
        for k, e in man.items():
            b = paths.entry_rgba(e) or b''
            if len(b) != e['w'] * e['h'] * 4 or hashlib.sha1(b).hexdigest() != e['sha1'] or e['key'] != k or \
                    e.get('png') != 'textures/%s.png' % k or 'file' in e:
                bad.append(k)
            png = os.path.join(adir, 'textures', '%s_tex_%s.png' % (n, k))
            if not os.path.exists(png) or paths.read_png(png)[2] != b:
                bad.append(k + ':png')
        check(not bad, '%s: %d resources textures/<KEY>.png sized + sha1 as manifest, asset PNG pixel-equal %s'
              % (n, len(man), bad[:3]))
        t_materials_of(n, mesh)
        mips = json.load(open(os.path.join(adir, n + '_mips.json')))
        miss = [m for e in man.values() for m in e.get('mips', []) if m and m not in mips and m not in man]
        check(not miss, '%s: every mip key of the manifest has a decoded mip tile (%d mips)' % (n, len(mips)))
        rep = json.load(open(os.path.join(adir, 'report.json')))
        if n.startswith('car_'):
            check(not rep['texture_failures'] and rep['stale_tmem_tris'] == 0,
                  '%s: report: 0 texture failures, 0 stale-TMEM tris' % n)
        else:
            check(not rep['texture_errors'] and rep['stale_tmem_tris'] == 0 and rep['unresolved_tris'] == 0
                  and not rep['state_dependence']['differing'],
                  '%s: report: 0 texture errors / stale / unresolved; %d frame calls state-independent'
                  % (n, rep['state_dependence']['calls_checked']))
        rv = Counter(e.get('rice', 'none').split(':')[0] for e in man.values())
        check(rv['mismatch'] == 0, '%s: no exported texture contradicts a Rice dump (%s)' % (n, dict(rv)))
    ref = set()
    for p in glob.glob(os.path.join(RES, '*_textures.json')):
        ref |= {e['png'] for e in json.load(open(p)).values() if 'png' in e}
    missing = [r for r in ref if not os.path.exists(os.path.join(paths.RES_ROOT, r))]
    check(not missing and not os.path.isdir(os.path.join(ROOT, 'Rush2049-Mac', 'Sources', 'Resources')),
          'single resources folder: all %d referenced textures/<KEY>.png exist (%d missing); no Sources/Resources'
          % (len(ref), len(missing)))


def t_archive():
    """Captures the tests depend on are archived under dumps/."""
    arch = paths.ARCH
    want = {'rice/stunt': 7, 'rice/content': 1, 'rice/user': 1, 'shots/content': 100, 'shots/stunt': 60}
    for sub_, n in want.items():
        d = os.path.join(arch, sub_)
        k = len(os.listdir(d)) if os.path.isdir(d) else 0
        check(k >= n, 'archive dumps/content/%s present (%d entries >= %d)' % (sub_, k, n))
    check(all(p.startswith(arch) for p in (paths.RICE_USER, paths.RICE_CONTENT, paths.RICE_STUNT, paths.SHOTS,
                                            paths.SSHOTS)),
          'tests read Rice dumps + emulator screenshots from dumps/content (not /tmp)')


def t_material_units():
    """material.decode on gbi.h render modes (independent constants)."""
    import material
    def rs(omh=0x00100000, oml=0, comb=(0xFC127E03, 0xFF0FF3FF), geom=0x00200405, blend=(0, 0, 0, 0)):
        return (omh, oml, comb, geom, (255,) * 4, (255,) * 4, (0,) * 4, blend, (0xFFFF, 0xFFFF))
    # G_RM_FOG_SHADE_A, G_RM_AA_ZB_OPA_SURF2 (2-cycle): C8000000 | 0x00112078
    m = material.decode(rs(oml=0xC8112078, geom=0x00210405))
    check(m['blend']['mode'] == 'opaque' and m['alpha_cutoff'] == 0.5 and m['depth'] == {
        'test': True, 'write': True, 'mode': 'opaque', 'source': 'pixel'} and m['fog'],
          'material: FOG_SHADE_A + AA_ZB_OPA_SURF2 = opaque, coverage cut-out 0.5, z test+write, fog')
    # G_RM_AA_ZB_XLU_SURF | G_RM_AA_ZB_XLU_SURF2 in 1-cycle: 0x004049D8 | 0x00104000? (c2 = IN,IN_A,MEM,1MA)
    m = material.decode(rs(omh=0, oml=0x004049D8 | 0x00100000))
    check(m['blend'] == {'mode': 'alpha', 'alpha': 'IN_ALPHA', 'src': 'src_alpha', 'dst': 'one_minus_src_alpha'}
          and m['translucent'] and not m['depth']['write'] and m['depth']['mode'] == 'translucent',
          'material: AA_ZB_XLU_SURF = alpha blend, z test without write, zmode translucent')
    m = material.decode(rs(oml=0xC8104A50))
    check(m['blend']['mode'] == 'alpha' and m['translucent'], 'material: C8104A50 (coins/smoke/flames) = alpha blend')
    m = material.decode(rs(oml=0xC8104A50 & ~0x00030000 | 0x00020000))
    check(m['blend']['mode'] == 'add' and m['blend']['dst'] == 'one', 'material: B = ONE -> additive')
    m = material.decode(rs(oml=0xC8104A51, blend=(0, 0, 0, 0xBE)))
    check(m['alpha_compare'] == 'threshold' and m['alpha_cutoff'] == round(0xBE / 255.0, 4),
          'material: alpha compare threshold = blend colour alpha (CONE1 0xBE -> 0.7451)')
    m = material.decode(rs(oml=0x00504E50, comb=(0xFC309661, 0x552EFF7F), geom=0x00260405))
    check(m['depth']['mode'] == 'decal' and m['texgen'] == 'sphere' and m['lighting'] and
          m['combiner']['c1'] == '(PRIMITIVE - ENVIRONMENT) * TEXEL0 + ENVIRONMENT',
          'material: SHEEN = decal, texgen sphere, lit, (PRIM-ENV)*T0+ENV (references/display-lists-and-textures.md census formula)')
    m = material.decode(rs(oml=0x00112230))
    check(m['blend']['mode'] == 'opaque', 'material: IN*IN_A + MEM*MEM_A without FORCE_BL = opaque (AA edge)')


def t_extras():
    """Props / sky / animated-texture aliases per venue."""
    import material
    for n in VENUES:
        adir = asset_paths(n)[3]
        rp = os.path.join(adir, 'report.json')
        if not os.path.exists(rp):
            continue
        ex = json.load(open(rp)).get('extras')
        check(ex is not None, '%s: report has the extras section (props/sky/aliases)' % n)
        if ex is None:
            continue
        pr = ex['props']
        pmp = paths.mesh_path(n + '_props')
        if pr['resolved_records']:
            mesh = json.load(open(pmp))
            man = json.load(open(paths.manifest_path(n + '_props')))
            keys = {t['tex'] for t in mesh['triangles']} - {dlwalk.SHADE}
            check(keys == set(man) and all(os.path.exists(paths.tex_png(k)) for k in man),
                  '%s: props mesh %d tris / %d records, texture keys == props manifest, PNGs present'
                  % (n, len(mesh['triangles']), sum(pr['resolved_records'].values())))
            t_materials_of(n + '_props', mesh)
            gp = os.path.join(adir, 'props', n + '_props.glb')
            probs = glb_vs_mesh(gp, mesh, man, paths.TEXTURES, 0.3048, (1, 1, -1)) if os.path.exists(gp) else ['missing']
            check(not probs, '%s: props GLB == props mesh tri-by-tri (pos/uv/colour/material/sampler/PNG) %s'
                  % (n, probs[:2]))
            # coins drawn alpha-blended (the frame DL's XLU render mode, not the venue default)
            # observed render states: the glow quads blend (C8104A50, IN*IN_A + MEM*(1-A)); the coin
            # body stream sets its own texture-edge mode (C8113278: ALPHA_CVG_SEL, cut-out 0.5)
            i = 0
            glow, body = [], []
            for ins in mesh['instances']:
                ts = mesh['triangles'][i:i + ins['triangles']]
                i += ins['triangles']
                ms = [mesh['materials'][t['m']] for t in ts]
                if ins['name'] == 'COIN_GLOWG1':
                    glow += [m['translucent'] and m['blend']['mode'] == 'alpha' and m['observed'] for m in ms]
                elif 'COIN' in ins['name']:
                    body += [m['observed'] and (m['translucent'] or m['alpha_cutoff'] is not None) for m in ms]
            if glow or body:
                check(glow and body and all(glow) and all(body),
                      '%s: coins not opaque: %d COIN_GLOWG1 tris alpha-blended, %d coin body tris cut-out/blended '
                      '(observed frame-call states)' % (n, len(glow), len(body)))
            check(pr['stale_tmem_tris'] == 0, '%s: props: 0 stale-TMEM tris' % n)
        else:
            check(not os.path.exists(pmp), '%s: no props file when no record resolves' % n)
        drawn_sky = {on: s for on, s in (ex['sky'] or {}).items() if s.get('drawn', True)}
        for on, s in (ex['sky'] or {}).items():
            if not s.get('drawn', True):
                check(not s.get('exported', True), '%s: %s in the catalog but not drawn in the frame: not exported'
                      % (n, on))
        if not drawn_sky:
            check(not os.path.exists(paths.mesh_path(n + '_sky')), '%s: no drawn sky -> no sky mesh file' % n)
        if drawn_sky:
            for on, s in drawn_sky.items():
                check(s.get('drawn_first') and s['linear_dev_from_identity_over_16'] < 1e-4 and
                      abs(s['world_y_offset']) < 1e-2 and s['camera_consensus'] >= 3,
                      '%s: %s drawn first with MV = (local/16 + camera xz) . C (dev %.1e, y %.1e)'
                      % (n, on, s.get('linear_dev_from_identity_over_16', -1), s.get('world_y_offset', -1)))
            sky = json.load(open(paths.mesh_path(n + '_sky')))
            mats = [sky['materials'][t['m']] for t in sky['triangles']]
            # depth comes from the stream: most skies set 0F0A4000 (no z); Stunt 1's SKYSKY sets
            # C8112230 itself (z test + write) -- the export must carry whichever the ROM sets
            zs = sorted({(m['depth']['test'], m['depth']['write']) for m in mats})
            check(sky['triangles'] and all(m['observed'] for m in mats) and set(sky['objects']) == set(drawn_sky),
                  '%s: sky mesh %d tris of %s, observed frame-call materials (depth test/write %s)'
                  % (n, len(sky['triangles']), sorted(drawn_sky), zs))
        al = json.load(open(os.path.join(adir, n + '_aliases.json')))
        canon = {g['canonical'] for g in al['groups'].values()}
        ok = all(v in canon for v in al['aliases'].values())
        ok = ok and all(len(g['keys']) == len(g['offsets'] if g['kind'] == 'uv_scroll' else g['frames'])
                        for g in al['groups'].values())
        pngs = all(os.path.exists(os.path.join(adir, 'anim', '%s_anim_%s.png' % (n, k)))
                   for g in al['groups'].values() for k in g['keys'] if k)
        check(ok and pngs, '%s: aliases: %d groups, %d frame keys -> canonical; every state key has an anim PNG'
              % (n, len(al['groups']), len(al['aliases'])))
        sc = [g for g in al['groups'].values() if g['kind'] == 'uv_scroll']
        check(all(g['distinct_keys'] == 1 for g in sc),
              '%s: %d UV-scroll groups keep ONE key over all offsets (scroll moves the tile origin)' % (n, len(sc)))
        allman = set(json.load(open(paths.manifest_path(n))))
        if os.path.exists(paths.manifest_path(n + '_props')):
            allman |= set(json.load(open(paths.manifest_path(n + '_props'))))
        check(all(g['export_key'] in allman for g in al['groups'].values()),
              '%s: every animated group\'s export-state key is in the exported manifests' % n)


def t_aliases_vs_other_session():
    """The flipbook states enumerated from one dump predict the key another
    session actually had (references/display-lists-and-textures.md: Track 2 AL_BARRIER1 program
    0x8028C578 pointed at a different frame in two sessions)."""
    from rdram import RDRAM
    import texanim_alias, track_mesh
    pairs = [('track2', os.path.join(export_all.D, 'track2rice_race.bin'), 'TRACK2'),
             ('track1', os.path.join(export_all.D, 'car_03_race.bin'), 'TRACK1')]
    for n, other, tid in pairs:
        ap = os.path.join(asset_paths(n)[3], n + '_aliases.json')
        if not (os.path.exists(other) and os.path.exists(ap)):
            skip('%s: second-session dump or aliases missing' % n)
            continue
        al = json.load(open(ap))
        ram = RDRAM(other)
        ctx = track_mesh.context(ram, tid)
        streams = [(nm, c, ctx['st0'], True) for c, nm in ctx['streams'].items()]
        a2, g2, t2, r2 = texanim_alias.build(ram, streams, max_states=8)
        byname = {}
        for g in al['groups'].values():
            byname.setdefault((g['kind'], g['name']), set()).update(k for k in g['keys'] if k)
        fl = [(g['name'], g['export_key']) for g in g2.values() if g['kind'] == 'flipbook']
        bad = [x for x in fl if x[1] not in byname.get(('flipbook', x[0]), ())]
        moved = sum(1 for g in g2.values() if g['kind'] == 'flipbook' and
                    any(h['name'] == g['name'] and h['export_key'] != g['export_key'] for h in al['groups'].values()))
        check(fl and not bad, '%s: %d flipbook groups of %s: the other session\'s keys are enumerated states %s '
              '(%d at a different frame than the export)' % (n, len(fl), os.path.basename(other), bad[:2], moved))


def t_global_aliases():
    """Resources/textures/aliases.json (references/display-lists-and-textures.md; renderer contract references/display-lists-and-textures.md: {"KEY": "CANONICAL"}, resolution <KEY>.png -> alias -> TMEM) is the
    merge of every venue's aliases, conflict-free, and every aliased frame key also
    has its own PNG so the default render shows the exact animation frame."""
    import glob, venue_extras
    gp = os.path.join(paths.TEXTURES, 'aliases.json')
    if not os.path.exists(gp):
        check(False, 'Resources/textures/aliases.json present')
        return
    g = json.load(open(gp))
    tmpd = tempfile.mkdtemp()
    merged, conf = venue_extras.write_global_aliases(textures=tmpd)
    canon = set()
    for f in glob.glob(os.path.join(paths.MESHES, '*_aliases.json')):
        canon |= {gr['canonical'] for gr in json.load(open(f))['groups'].values()}
    check(g == merged and not conf and all(v in canon for v in g.values()),
          'textures/aliases.json == merge of %d venue alias files: %d frame keys -> canonical, 0 conflicts'
          % (len(glob.glob(os.path.join(paths.MESHES, '*_aliases.json'))), len(g)))
    check(all(os.path.exists(paths.tex_png(k)) and os.path.exists(paths.tex_png(v)) for k, v in g.items()),
          'every aliased frame key and its canonical key have textures/<KEY>.png (PNG wins over alias by default)')


def t_sheen():
    """SHEEN: drawn with the state of its own frame call."""
    for n in CARS:
        sp = os.path.join(RES, n + '_sheen.json')
        if not os.path.exists(sp):
            check(False, '%s: car_NN_sheen.json missing' % n)
            continue
        s = json.load(open(sp))
        man = json.load(open(paths.manifest_path(n)))
        mats = [s['materials'][t['m']] for t in s['triangles']]
        keys = {t['tex'] for t in s['triangles']}
        ok = s['triangles'] and all(m['texgen'] and m['lighting'] and m['depth']['mode'] == 'decal' and
                                    m['translucent'] for m in mats)
        ok = ok and all(len(t['n']) == 3 and all(-128 <= c <= 127 for v in t['n'] for c in v) for t in s['triangles'])
        e = man[sorted(keys)[0]] if keys and keys <= set(man) else None
        check(ok and e is not None and s['lookat_x_dir'] and s['lookat_y_dir'],
              '%s: SHEEN %d tris, texgen+lit decal alpha material, normals, LookAt X/Y, env texture %s %dx%d in manifest'
              % (n, len(s['triangles']), e and e['fmt'], e and e['w'] or 0, e and e['h'] or 0))


def t_materials_of(n, mesh):
    """references/display-lists-and-textures.md: every triangle has a material record; schema sane."""
    mats = mesh.get('materials')
    ok = isinstance(mats, list) and mats and all(isinstance(t.get('m'), int) and 0 <= t['m'] < len(mats)
                                                 for t in mesh['triangles'])
    ok = ok and all(m['blend']['mode'] in ('opaque', 'alpha', 'add', 'alpha_zero') and 'depth' in m and
                    m['tex'] in (None, '', dlwalk.SHADE) or isinstance(m['tex'], str) for m in mats)
    used_tex = all(mats[t['m']]['tex'] == t['tex'] for t in mesh['triangles']) if ok else False
    check(ok and used_tex, '%s: %d triangles carry m -> %d material records (tex matches)' %
          (n, len(mesh['triangles']), len(mats or [])))


def t_wheels():
    """Every car: the wheel draws 80 hubcap tris (tile 0, 32x32 CI4 pal 0) and
    96 tread tris (tile 2, 32x8 CI4 pal 1) from one load, both Rice-exact."""
    for n in CARS:
        mp, manp, rdir, adir, sc, mi = asset_paths(n)
        if not os.path.exists(mp):
            continue
        rep = json.load(open(os.path.join(adir, 'report.json')))
        man = json.load(open(manp))
        tu = rep.get('tile_use', {})
        wk = [w['textures'] for w in rep['wheels']]
        tread = [k for k in wk[0] if man[k]['tile'] == 2] if wk else []
        hub = [k for k in wk[0] if man[k]['tile'] == 0] if wk else []
        ok = (tu.get('wheel/tile2') == 96 and tu.get('wheel/tile0') == 80 and len(tread) == 1 and len(hub) == 1 and
              all(w == wk[0] for w in wk))
        e2, e0 = (man[tread[0]], man[hub[0]]) if ok else ({}, {})
        ok = ok and (e2['w'], e2['h'], e2['fmt'], e2['bits'], e2['pal']) == (32, 8, 'CI', 4, 1) and \
            (e0['w'], e0['h'], e0['pal']) == (32, 32, 0) and e2['src'] == e0['src'] and e2['tmem'] != e0['tmem']
        check(ok, '%s: wheel = 80 tris tile 0 (32x32 CI4 pal 0) + 96 tris tile 2 (32x8 CI4 pal 1, same load %s)'
              % (n, e2.get('src')))
        check(ok and e2['rice'].startswith('exact') and e0['rice'].startswith('exact'),
              '%s: hubcap and tread tiles both pixel-identical to Rice dumps (%s)' % (n, e2.get('rice', '')[:40]))


def _texels_reached(lo, hi, P):
    a, b = math.floor(lo + 0.5), math.ceil(hi - 0.5) - 1
    if b - a + 1 >= P:
        return range(P)
    return {x % P for x in range(a, max(a, b) + 1)}


def t_uv_fit():
    """Per triangle and axis, against the tile it samples:
    clamp axis -> any UV is defined (the RDP clamps to the tile edge; reported
    when the whole triangle lies outside the tile = one edge texel); wrap/mirror
    axis -> UVs repeat with the image period 2^mask. A triangle that reaches
    period texels its tile's own load did not write (defined as 0 in the image)
    is a hardware artefact of the game data: allowed only for textures whose
    non-own texels are at most one TMEM row (64), each listed in the report."""
    tot = Counter()
    listed = {}
    for n in VENUES + CARS:
        mp, manp, rdir, adir, sc, mi = asset_paths(n)
        if not os.path.exists(mp):
            continue
        mesh = json.load(open(mp))
        man = json.load(open(manp))
        bad = []
        for t in mesh['triangles']:
            e = man.get(t['tex'])
            if e is None:
                tot['shade'] += 1
                continue
            tot['textured'] += 1
            for ax, (mode, N, P) in enumerate(((e['cms'], e['tile_w'], e['w']), (e['cmt'], e['tile_h'], e['h']))):
                vals = [q[ax] / 32.0 for q in t['uv']]
                lo, hi = min(vals), max(vals)
                if mode == 2:
                    if hi < -0.5 or lo > N + 0.5:
                        tot['clamped_outside_tile'] += 1
                    elif lo < -0.5 or hi > N + 0.5:
                        tot['clamped_partly'] += 1
                    continue
                if lo < -0.5 or hi > P + 0.5:
                    tot['wraps'] += 1
                nonown = e.get('foreign_texels', 0) + e.get('unknown_texels', 0)
                if P > N and nonown and any(x >= N for x in _texels_reached(lo, hi, P)):
                    tot['reaches_non_own_texels'] += 1
                    listed['%s:%s' % (n, t['tex'])] = nonown
                    if nonown > 64:
                        bad.append(t['tex'])
        check(not bad, '%s: no triangle reaches more than one TMEM row of non-own period texels %s' % (n, bad[:3]))
    print('NOTE UV fit totals:', dict(tot))
    print('NOTE textures whose triangles reach non-own period texels (texels):', listed)
    check(tot['textured'] > 0, 'UV fit evaluated on %d textured triangles' % tot['textured'])


def glb_vs_mesh(glb_path, mesh, man, rgba_dir, scale, mirror):
    """Decode a GLB (stdlib) and compare it triangle by triangle with the JSON
    mesh it was written from: positions, UVs (10.5 / 32 / dims), colours,
    material -> key, sampler wrap vs manifest cms/cmt, embedded PNG pixels."""
    j, b = glb.read_glb(glb_path)

    def acc(i):
        a = j['accessors'][i]
        v = j['bufferViews'][a['bufferView']]
        n = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]
        f = {5126: 'f', 5123: 'H', 5125: 'I'}[a['componentType']]
        vals = struct.unpack_from('<%d%s' % (a['count'] * n, f), b, v['byteOffset'])
        return [vals[k:k + n] for k in range(0, len(vals), n)]
    WRAP = {0: 10497, 1: 33648, 2: 33071, 3: 33071}
    buckets = {}
    has_m = 'materials' in mesh
    for t in mesh['triangles']:
        k = t['tex'] if t['tex'] in man else None
        buckets.setdefault((k, t['m']) if has_m else k, []).append(t)
    probs, seen = [], set()
    for p in j['meshes'][0]['primitives']:
        mat = j['materials'][p['material']]
        key = None if mat['name'] == 'untextured' else mat['name']
        if has_m:
            ex = mat.get('extras', {}).get('rush2049', {})
            mi = ex.get('m')
            want_mode, want_cut = glb.material_alpha(mesh['materials'][mi]) if mi is not None else (None, None)
            if mi is None or mat.get('alphaMode') != want_mode or mat.get('alphaCutoff') != want_cut or \
                    {k: v for k, v in ex.items() if k != 'm'} != mesh['materials'][mi]:
                probs.append('%s: material %s blend/alpha/extras differ from the mesh material' % (key, mi))
            seen.add((key, mi))
            exp = buckets.get((key, mi), [])
        else:
            seen.add(key)
            exp = buckets.get(key, [])
        P, C, UV, I = (acc(p['attributes']['POSITION']), acc(p['attributes']['COLOR_0']),
                       acc(p['attributes']['TEXCOORD_0']), [x[0] for x in acc(p['indices'])])
        if len(I) != 3 * len(exp):
            probs.append('%s: %d GLB tris vs %d mesh tris' % (key, len(I) // 3, len(exp)))
            continue
        tw, th = (man[key]['w'], man[key]['h']) if key else (1, 1)
        for ti, t in enumerate(exp):
            for slot, k in enumerate((0, 2, 1)):
                vi = I[3 * ti + slot]
                want = [t['p'][k][a] * scale * mirror[a] for a in range(3)]
                if any(abs(P[vi][a] - want[a]) > 1e-4 + 1e-6 * abs(want[a]) for a in range(3)):
                    probs.append('%s tri %d: position' % (key, ti))
                    break
                wuv = (t['uv'][k][0] / 32.0 / tw, t['uv'][k][1] / 32.0 / th)
                if any(abs(UV[vi][a] - wuv[a]) > 1e-6 * max(1.0, abs(wuv[a])) for a in range(2)):
                    probs.append('%s tri %d: uv' % (key, ti))
                    break
                if any(round(C[vi][a] * 255) != t['c'][k][a] for a in range(4)):
                    probs.append('%s tri %d: colour' % (key, ti))
                    break
            if len(probs) > 5:
                return probs
        if key:
            pbr = mat['pbrMetallicRoughness']
            tx = j['textures'][pbr['baseColorTexture']['index']]
            smp = j['samplers'][tx['sampler']]
            if (smp['wrapS'], smp['wrapT']) != (WRAP[man[key]['cms']], WRAP[man[key]['cmt']]):
                probs.append('%s: sampler wrap vs cms/cmt' % key)
            bv = j['bufferViews'][j['images'][tx['source']]['bufferView']]
            png = b[bv['byteOffset']:bv['byteOffset'] + bv['byteLength']]
            with tempfile.NamedTemporaryFile(suffix='.png') as tf:
                tf.write(png)
                tf.flush()
                w, h, px = rice_compare.read_png_rgba(tf.name)
            if (w, h) != (tw, th) or px != paths.entry_rgba(man[key], rgba_dir):
                probs.append('%s: embedded PNG differs from the app texture' % key)
    if set(buckets) - seen:
        probs.append('mesh buckets missing from GLB')
    return probs


def t_glb_geometry():
    last = None
    for n in VENUES + CARS:
        mp, manp, rdir, adir, sc, mi = asset_paths(n)
        if not os.path.exists(mp):
            continue
        mesh, man = json.load(open(mp)), json.load(open(manp))
        probs = glb_vs_mesh(os.path.join(adir, n + '.glb'), mesh, man, rdir, sc, mi)
        check(not probs, '%s: GLB decodes to the JSON mesh (pos/uv/colour/material/sampler/PNG) %s' % (n, probs[:2]))
        last = (n, mesh, man, rdir, sc, mi)
    if last:
        n, mesh, man, rdir, sc, mi = last
        texinfo = {k: dict(w=e['w'], h=e['h'], cms=e['cms'], cmt=e['cmt'],
                           rgba=paths.entry_rgba(e, rdir)) for k, e in man.items()}
        with tempfile.TemporaryDirectory() as td:
            p = os.path.join(td, 'bad.glb')
            glb.write_glb(p, mesh['triangles'], texinfo, sc, n, mirror=(1, 1, 1), materials=mesh.get('materials'))
            check(bool(glb_vs_mesh(p, mesh, man, rdir, sc, mi)), '%s: comparator rejects a wrong-mirror GLB' % n)
            sw = {k: dict(v, cms=v['cmt'], cmt=v['cms']) for k, v in texinfo.items()}
            glb.write_glb(p, mesh['triangles'], sw, sc, n, mirror=mi, materials=mesh.get('materials'))
            check(any('sampler' in x for x in glb_vs_mesh(p, mesh, man, rdir, sc, mi)) or
                  all(v['cms'] == v['cmt'] for v in texinfo.values()),
                  '%s: comparator rejects a GLB with swapped U/V wrap modes' % n)


# ------------------------------------------------------------------ dump-backed
def _reextract(job):
    """worker: re-extract one asset, compare with the export, re-run Rice."""
    kind, name, dump, ident = job
    from rdram import RDRAM
    import car_extract, track_mesh
    out = {'name': name}
    mp, manp, rdir, adir, sc, mi = asset_paths(name)
    if not (os.path.exists(dump) and os.path.exists(mp)):
        out['skip'] = True
        return out
    ram = RDRAM(dump)
    if kind == 'car':
        tris, texs, parts, rep, mats = car_extract.extract(ram, ident + 1)[:5]
        alltris = tris
    else:
        import observe
        obs = observe.cached_observations(name, ident, dump)[0]     # same inherited states as the export
        m, rep, sk, texs = track_mesh.build(ram, 'x', ident, observations=obs)
        tris, mats = m['triangles'], m['materials']
        alltris = m['triangles']
    D = json.load(open(mp))
    disk = D['triangles']
    man = json.load(open(manp))
    K = ('p', 'c', 'uv', 'tex')
    out['same_tris'] = [{k: t[k] for k in K} for t in tris] == [{k: t[k] for k in K} for t in disk]
    # references/display-lists-and-textures.md: the material record of every triangle is reproduced too
    if mats is not None and 'materials' in D:
        out['same_tris'] = out['same_tris'] and [mats[t['m']] for t in tris] == \
            [D['materials'][t['m']] for t in disk]
    out['same_textures'] = all(k in texs and hashlib.sha1(texs[k]['rgba']).hexdigest() == e['sha1']
                               for k, e in man.items())
    out['keys_recomputed'] = all(rdp.texture_key(texs[k]) == k for k in man if k in texs)
    R = rice_compare.MultiRice(export_all.rice_dirs(name))
    cnt, stale, swapped = Counter(), [], [0, 0]
    for k, e in man.items():
        d = texs[k]
        v, f, alpha, note = texexport.rice_check(R, d, ram)
        cnt[v] += 1
        if e.get('rice', '').split(':')[0] != v:
            stale.append(k)
        if v == 'exact' and not note and d['h'] >= 2 and rice_compare.tex_crc(ram, d) == int(f.split('#')[1], 16) \
                and d['rgba'][:4 * d['w']] != d['rgba'][4 * d['w']:8 * d['w']]:
            w = d['w']
            px = d['indices'] is None
            src, bpp = (d['rgba'], 4) if px else (d['indices'], 1)
            mut = src[w * bpp:2 * w * bpp] + src[:w * bpp] + src[2 * w * bpp:]
            md = {kk: vv for kk, vv in d.items() if kk != 'tile_view'}
            if px:
                md['rgba'] = mut
            else:
                md['indices'] = mut
                md['rgba'] = b''.join(bytes(d['palette'][i]) for i in mut)
            mv = R.check(md, ram)
            if not (mv[0] == 'exact' and mv[1] != f):
                swapped[0] += 1
                swapped[1] += mv[0] == 'mismatch'
    out.update(rice=dict(cnt), stale=len(stale), swapped=swapped)
    out.update(mip_report(alltris, texs, man, os.path.join(adir, name + '_mips.json'), R, ram))
    return out


def mip_report(alltris, texs, man, mips_path, R, ram):
    """Mip chains of a re-extraction: equal to the exported manifests, and the
    mipcheck gate (dims, content vs box filter + control, Rice)."""
    import mipcheck
    chains = {}
    for t in alltris:
        if t.get('mips') and t['tex'] in texs:
            chains.setdefault(t['tex'], set()).add(tuple(k or '' for k in t['mips']))
    mipman = json.load(open(mips_path)) if os.path.exists(mips_path) else {}
    same = all(man[k].get('mips', []) == list(sorted(chains.get(k, ()))[0]) if chains.get(k) else
               not man[k].get('mips') for k in man)
    verdicts = []
    for k in sorted({m for cs in chains.values() for c in cs for m in c if m}):
        if k in texs:
            v = texexport.rice_check(R, texs[k], ram)[0]
            verdicts.append(v)
            if k in mipman and mipman[k].get('rice', '').split(':')[0] != v:
                verdicts.append('stale')
    s = mipcheck.stats(chains, texs, verdicts)
    return {'mip_same': same, 'mip_summary': mipcheck.summary(s), 'mip_fail': mipcheck.mip_gate(s)}


def t_reextract():
    jobs = [('venue',) + v for v in export_all.VENUES] + [('stunt',) + v for v in export_all.STUNTS] + \
           [('car',) + c for c in export_all.CARS]
    jobs = [j for j in jobs if os.path.exists(j[2])]
    if not jobs:
        skip('no archived dumps under dumps/ (re-extraction, Rice re-check)')
        return
    sw = [0, 0]
    mips = {}
    with ProcessPoolExecutor(max(2, min(8, os.cpu_count() or 2))) as ex:
        for r in ex.map(_reextract, jobs):
            n = r['name']
            if r.get('skip'):
                skip('%s: dump or export missing' % n)
                continue
            mips[n] = r['mip_summary']
            check(r['same_tris'] and r['same_textures'] and r['keys_recomputed'],
                  '%s: re-extraction from the archived dump == export (tris, texture pixels, keys)' % n)
            check(r['rice'].get('mismatch', 0) == 0 and r['stale'] == 0,
                  '%s: Rice re-check %s, manifest verdicts current' % (n, r['rice']))
            check(r['mip_same'], '%s: re-extracted mip chains == manifest mips' % n)
            check(not r['mip_fail'], '%s: mip chains: %s %s' % (n, r['mip_summary'], r['mip_fail']))
            sw[0] += r['swapped'][0]
            sw[1] += r['swapped'][1]
    # last run's mip statistics
    json.dump(mips, open(os.path.join(HERE, 'fixtures', 'mip_summary_last.json'), 'w'), indent=1, sort_keys=True)
    check(sw[0] > 0 and sw[0] == sw[1], 'Rice comparator discriminates: row-swapped copies of %d CRC-backed exact '
          'textures are all caught as mismatch (%d)' % tuple(sw))


def t_mip_mutant():
    """Mutation check: a pipeline that ignores the G_TEXTURE level (forced 0)
    must fail the mip gate on real dumps (and the unmutated one passes)."""
    import mipcheck
    jobs = [j for j in [('car',) + export_all.CARS[3], ('venue',) + export_all.VENUES[8]] if os.path.exists(j[2])]
    if not jobs:
        skip('dumps missing (mip mutant)')
        return
    orig = rdp.RDPState.execute

    def mutant(self, w0, w1, at=None):
        r = orig(self, w0, w1, at)
        if (w0 >> 24) == 0xD7:
            self.tex_level = 0
        return r
    for j in jobs:
        good = _reextract(j)
        rdp.RDPState.execute = mutant
        try:
            bad = _reextract(j)
        finally:
            rdp.RDPState.execute = orig
        check(not good['mip_fail'] and bool(bad['mip_fail']) and not bad['mip_same'],
              '%s: G_TEXTURE level forced to 0 is caught (mutant: %s; same-as-manifest %s)'
              % (j[1], bad['mip_fail'][:1], bad['mip_same']))


def t_census():
    """Multi-tile census of every venue/prop/car (tile_census.py) == the
    committed fixture; non-zero tile use only in the wheel stream."""
    import tile_census
    fx = os.path.join(HERE, 'fixtures', 'tile_census.json')
    ref = json.load(open(fx)) if os.path.exists(fx) else {}
    nz_objects = set()
    for n, d in tile_census.dumps():
        if not os.path.exists(d):
            continue
        r = tile_census.census(d)
        for o, v in r['frame'].items():
            if isinstance(v, dict) and v['tile_nz']:
                nz_objects.add(o)
        check(r['catalog_totals']['tile_nz'] == 0 and r['catalog_totals']['errors'] == 0,
              '%s: all %d catalog streams walk; none samples a non-zero tile on its own'
              % (n, r['catalog_totals']['streams']))
        if n in ref:
            check(json.dumps(r, sort_keys=True) == json.dumps(ref[n], sort_keys=True),
                  '%s: census equals the committed fixture' % n)
    check(nz_objects <= {'WHEELWHEEL1_LOD/LOD0'} and nz_objects,
          'frame replays: non-zero tiles are sampled only by %s' % sorted(nz_objects))


if __name__ == '__main__':
    t_rdp_units()
    t_wheel_synthetic()
    t_texture_fixtures()
    t_dlwalk_semantics()
    t_texkey_c()
    t_exports()
    t_wheels()
    t_uv_fit()
    t_glb_geometry()
    t_archive()
    t_material_units()
    t_extras()
    t_global_aliases()
    t_sheen()
    if '--quick' not in sys.argv:
        t_aliases_vs_other_session()
        t_reextract()
        t_mip_mutant()
        t_census()
    print('\n%d passed, %d failed' % (NPASS[0], len(FAIL)))
    sys.exit(1 if FAIL else 0)
