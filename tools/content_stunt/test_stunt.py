#!/opt/homebrew/bin/python3.13
"""Stunt arena / obstacle course content validation. Run via test.sh.

Self-contained checks always run (synthetic GBI streams, exported files,
GLB decode, render-vs-emulator pixel diff from the stored validation frame +
camera matrix). Checks that need the RDRAM dumps (dumps/m64-stunt) or the
Rice texture dumps (dumps/content/rice) print SKIP when those are absent. Exit 0 only if every
executed check passes.
"""
import glob, hashlib, json, os, struct, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'lib'))
sys.path.insert(0, HERE)
import numpy as np
from PIL import Image
import importlib.util
import f3dex2, glb, gamecam, render, glb_readback
# references/display-lists-and-textures.md: the exports come from the SHARED tools/content pipeline (dlwalk +
# rdp TMEM model); lib/ still provides render/gamecam/glb_readback and the
# legacy f3dex2 walker used by t_gbi.
CONTENT = os.path.abspath(os.path.join(HERE, '..', 'content'))
sys.path.append(CONTENT)


def _shared(name):
    spec = importlib.util.spec_from_file_location(name + '_062', os.path.join(CONTENT, name + '.py'))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


glb = _shared('glb')                      # references/display-lists-and-textures.md: the shared writer (materials)
sys.modules['glb'] = glb
track_mesh = _shared('track_mesh')
rice_compare = _shared('rice_compare')
sys.modules['rice_compare'] = rice_compare
_tc = _shared('test_content')
texexport = _shared('texexport')
dlwalk = track_mesh.dlwalk
LABEL = {'stunt1': 'Stunt 1', 'stunt2': 'Stunt 2', 'stunt3': 'Stunt 3', 'stunt4': 'Stunt 4', 'obstacle1': 'Obstacle 1'}

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
RES = os.path.join(ROOT, 'tools', 'content', 'meshes')   # single resources folder
_paths = _shared('paths')
DUMPS = os.environ.get('STUNT_DUMPS', os.path.join(ROOT, 'dumps', 'm64-stunt'))
RICE_USER = _paths.RICE_USER
RICE_MINE = _paths.RICE_STUNT
ASSETS = {'stunt1': 'STUNT1', 'stunt2': 'STUNT2', 'stunt3': 'STUNT3', 'stunt4': 'STUNT4',
          'obstacle1': 'OBSTACLE1'}
FAIL, NPASS = [], [0]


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
    def __init__(self, segs):
        self.segs = sorted(segs)
        self.path = 'fixture'

    def rd(self, a, n):
        for s, b in self.segs:
            if s <= a and a + n <= s + len(b):
                return b[a - s:a - s + n]
        raise IndexError('fixture RAM has no bytes at %08x+%d' % (a, n))

    def u32(self, a): return struct.unpack('>I', self.rd(a, 4))[0]
    def f32(self, a): return struct.unpack('>f', self.rd(a, 4))[0]


POOL = 0x80100000
VERTS = b''.join(struct.pack('>6h4B', x, y, z, 0, u, v, 200, 100, 50, 128)
                 for (x, y, z, u, v) in ((0, 0, 0, 0, 0), (16, 0, 0, 32, 0), (16, 0, 16, 32, 32), (0, 0, 16, 0, 32)))
VTX4 = struct.pack('>II', 0x01000000 | (4 << 12) | (4 << 1), POOL & 0x7FFFFFFF)


def tri_w1(a, b, c):
    """gbi.h __gsSP1Triangle_w1(v0, v1, v2) (F3DEX_GBI_2)."""
    return ((a * 2) << 16) | ((b * 2) << 8) | (c * 2)


def gsSP1Quadrangle(v0, v1, v2, v3, flag):
    """gbi.h gSP1Quadrangle (F3DEX_GBI_2): w0 = G_QUAD<<24 | __gsSP1Quadrangle_w1f,
    w1 = __gsSP1Quadrangle_w2f."""
    w1f = {0: (v0, v1, v2), 1: (v1, v2, v3), 2: (v2, v3, v0), 3: (v3, v0, v1)}[flag]
    w2f = {0: (v0, v2, v3), 1: (v1, v3, v0), 2: (v2, v0, v1), 3: (v3, v1, v2)}[flag]
    return struct.pack('>II', 0x07000000 | tri_w1(*w1f), tri_w1(*w2f))


def t_gbi():
    V = ((0, 0, 0), (16, 0, 0), (16, 0, 16), (0, 0, 16))
    old_differs = 0
    for flag in range(4):
        c = VTX4 + struct.pack('>II', 0xDE000000, 0x00200000) + gsSP1Quadrangle(0, 1, 2, 3, flag) + \
            struct.pack('>II', 0xDF000000, 0)
        st = f3dex2.walk(SliceRAM([(POOL, VERTS), (0x80101000, c)]), 0x80101000, allow=f3dex2.TRACK_ALLOW)
        got = [tuple(tuple(v[:3]) for v in t) for t, _ in st.tris]
        rot = [(0, 1, 2, 3), (1, 2, 3, 0), (2, 3, 0, 1), (3, 0, 1, 2)][flag]
        want = [(V[rot[0]], V[rot[1]], V[rot[2]]), (V[rot[0]], V[rot[2]], V[rot[3]])]
        check(got == want, 'G_QUAD 0x07 flag %d (gbi.h encoding): tris %s + %s (second from w1 bytes 5-7)'
              % (flag, list(rot[:3]), [rot[0], rot[2], rot[3]]))
        # the reviewer's wrong decode (b1,b2,b3)+(b1,b3,b4) on the same bytes
        b = gsSP1Quadrangle(0, 1, 2, 3, flag)
        old = [(V[b[1] // 2], V[b[2] // 2], V[b[3] // 2]), (V[b[1] // 2], V[b[3] // 2], V[min(b[4] // 2, 3)])]
        old_differs += old != want
    check(old_differs >= 2, 'the old (b1,b3,b4) G_QUAD decode would fail %d of the 4 gbi.h encodings' % old_differs)
    bad = VTX4 + struct.pack('>II', 0x02000000, 0) + struct.pack('>II', 0xDF000000, 0)
    try:
        f3dex2.walk(SliceRAM([(POOL, VERTS), (0x80101000, bad)]), 0x80101000, allow=f3dex2.TRACK_ALLOW)
        check(False, 'unknown opcode 0x02 raises UnknownCommand')
    except f3dex2.UnknownCommand:
        check(True, 'unknown opcode 0x02 raises UnknownCommand')


def t_shade():
    """references/display-lists-and-textures.md: a triangle is untextured (SHADE) when G_TEXTURE is off or the
    combiner reads no texel -- decided from the RDP state (dlwalk), not from
    a stream prefix pattern."""
    SHADE_COMBINE = (0xFCFFFFFF, 0xFFFE7C38)
    MOD_COMBINE = (0xFC121824, 0xFF33FFFF)            # texel0 x shade (1-cycle)
    tex = bytes(range(64))                           # I8 8x8
    prog = struct.pack('>16I', 0xFD000000 | (4 << 21) | (1 << 19) | 7, 0x00200100,
                       0xF5000000 | (4 << 21) | (1 << 19), 0x07000000,
                       0xF3000000, 0x07000000 | (63 << 12) | 0x800,          # 64 8-bit texels, dxt: 1 word per line
                       0xF5000000 | (4 << 21) | (1 << 19) | (1 << 9), 0x00000000,
                       0xF2000000, 0x0001C01C,
                       0xFC000000 | (MOD_COMBINE[0] & 0xFFFFFF), MOD_COMBINE[1],
                       0xDF000000, 0, 0, 0) [:56]

    def stream(fc, d7):
        return (VTX4 + struct.pack('>II', 0xD7000000 | d7, 0xFFFFFFFF) + struct.pack('>II', *fc) +
                struct.pack('>8B', 0x06, 0, 2, 4, 0, 0, 4, 6) + struct.pack('>II', 0xD7000002, 0xFFFFFFFF) +
                struct.pack('>II', 0xDE000000, 0x00200000) + struct.pack('>8B', 0x05, 2, 4, 6, 0, 0, 0, 0) +
                struct.pack('>II', 0xDF000000, 0))

    def walk(fc, d7):
        ram = SliceRAM([(POOL, VERTS), (0x80101000, stream(fc, d7)), (0x80200000, prog), (0x80200100, tex)])
        w = dlwalk.Walker(ram)
        w.st.omh = 1 << 20          # 2-cycle, as the frame DL leaves it for venue streams
        out = []
        w.run(0x80101000, out.append)
        return out, w
    out, w = walk(SHADE_COMBINE, 0)
    check([t.tex == dlwalk.SHADE for t in out] == [True, True, False] and out[2].tex in w.textures,
          'texture off + shade combiner -> 2 SHADE tris, then 1 tri with its TMEM texture key')
    check(out[0].alpha == (0, 1.0), 'SHADE combiner FCFFFFFF FFFE7C38: constant alpha 1.0 (export writes 255)')
    out, w = walk(MOD_COMBINE, 2)
    check([t.tex for t in out][:2] == [None, None] and out[2].tex in w.textures,
          'G_TEXTURE on + texel combiner before any load: 2 tris need TMEM the stream never loaded (dropped, '
          'counted as stale), the tri after the program gets its key')


def t_mtx():
    """N64 Mtx s15.16 decode (int parts then fractions) + G_MTX stack semantics."""
    def enc(m):
        f = [int(round(v * 65536)) & 0xFFFFFFFF for v in np.asarray(m).ravel()]
        return struct.pack('>16H', *[x >> 16 for x in f]) + struct.pack('>16H', *[x & 0xFFFF for x in f])
    A = np.array([[1.5, 0, 0, 0], [0, -2.25, 0, 0], [0, 0, 0.125, 1], [10, -3.5, 7, 1]])
    B = np.array([[0, 1, 0, 0], [-1, 0, 0, 0], [0, 0, 1, 0], [4, 5, 6, 1]])
    I = np.eye(4)
    ram = SliceRAM([(0x80110000, enc(A)), (0x80110040, enc(B)), (0x80110080, enc(I)), (0x801100C0, enc(B)),
                    (0x80120000, struct.pack('>12I', 0xDA380007, 0x80110000, 0xDA380003, 0x80110080,
                                             0xDA380000, 0x801100C0, 0xDE000000, 0x80300000,
                                             0xD8380002, 0x40, 0xDF000000, 0))])
    check(np.allclose(gamecam.read_mtx(ram, 0x80110000), A), 'Mtx s15.16 decode round-trips (negative + fractional)')
    d = gamecam.walk_frame(ram, 0x80120000, {0x80300000})
    check(len(d) == 1 and np.allclose(d[0][1], B @ I @ A), 'frame walk: draw matrix = Mobj . MV . P (row vectors)')


def t_exports():
    for n in ASSETS:
        mp = os.path.join(RES, n + '_mesh.json')
        manp = os.path.join(RES, n + '_textures.json')
        if not os.path.exists(mp):
            check(False, '%s: export missing' % n)
            continue
        mesh = json.load(open(mp))
        man = json.load(open(manp))
        tris = mesh['triangles']
        shape_ok = all(len(t['p']) == 3 and all(len(p) == 3 for p in t['p']) and len(t['c']) == 3 and
                       all(len(c) == 4 for c in t['c']) and len(t['uv']) == 3 and isinstance(t['tex'], str)
                       for t in tris)
        check(shape_ok and 'meta' in mesh and 'instances' in mesh,
              '%s: mesh JSON has the app schema (meta/instances/triangles p,c,uv,tex:String) for %d tris' % (n, len(tris)))
        keys = set(t['tex'] for t in tris)
        check(keys - {track_mesh.SHADE_KEY} == set(man) and track_mesh.SHADE_KEY not in man,
              '%s: mesh texture keys == manifest keys (%d) (+ SHADE, never in the manifest)' % (n, len(man)))
        bad = []
        for k, e in man.items():
            b = _paths.entry_rgba(e) or b''
            if len(b) != e['w'] * e['h'] * 4 or hashlib.sha1(b).hexdigest() != e['sha1'] or \
                    e.get('png') != 'textures/%s.png' % k:
                bad.append(k)
            png = os.path.join(ROOT, 'assets', 'tracks', n, 'textures', '%s_tex_%s.png' % (n, k))
            if not os.path.exists(png) or rice_compare.read_png_rgba(png)[2] != b:
                bad.append(k + ':png')
        check(not bad, '%s: %d resources textures/<KEY>.png sized + sha1 as manifest, asset PNGs pixel-equal %s' % (n, len(man), bad[:3]))
        rep = json.load(open(os.path.join(ROOT, 'assets', 'tracks', n, 'report.json')))
        check(not rep['texture_errors'] and rep['unresolved_tris'] == 0 and rep['stale_tmem_tris'] == 0,
              '%s: report: 0 texture errors, 0 unresolved, 0 stale-TMEM tris (shade kept: %d)'
              % (n, rep['shade_tris']))
        shade = [t for t in tris if t['tex'] == track_mesh.SHADE_KEY]
        check(all(c[3] == 255 for t in shade for c in t['c']) and len(shade) == rep['shade_tris'],
              '%s: %d SHADE tris, opaque (combiner alpha = 1.0)' % (n, len(shade)))


def glb_vs_mesh(glb_path, mesh, man, rgba_dir, scale=0.3048, mirror=(1, 1, -1)):
    """Decode the GLB and compare triangle by triangle with the JSON mesh
    (the shared comparator of tools/content/test_content.py: positions, UVs,
    colours, material -> key + blend/alpha mode + extras, sampler, PNG)."""
    return _tc.glb_vs_mesh(glb_path, mesh, man, rgba_dir, scale, mirror)


def t_glb():
    last = None
    for n in ASSETS:
        mesh = json.load(open(os.path.join(RES, n + '_mesh.json')))
        man = json.load(open(os.path.join(RES, n + '_textures.json')))
        tdir = None
        probs = glb_vs_mesh(os.path.join(ROOT, 'assets', 'tracks', n, n + '.glb'), mesh, man, tdir)
        check(not probs, '%s: GLB decodes to the JSON mesh (pos/uv/colour/material/sampler/PNG) %s' % (n, probs[:2]))
        last = (n, mesh, man, tdir)
    n, mesh, man, tdir = last
    texinfo = {k: dict(w=e['w'], h=e['h'], cms=e['cms'], cmt=e['cmt'],
                       rgba=_paths.entry_rgba(e)) for k, e in man.items()}
    with tempfile.TemporaryDirectory() as td:
        bad1 = os.path.join(td, 'mirror.glb')
        glb.write_glb(bad1, mesh['triangles'], texinfo, 0.3048, n, mirror=(1, 1, 1), materials=mesh.get('materials'))
        check(bool(glb_vs_mesh(bad1, mesh, man, tdir)), '%s: comparator rejects a GLB written with the wrong mirror' % n)
        bad2 = os.path.join(td, 'wrap.glb')
        sw = {k: dict(v, cms=v['cmt'], cmt=v['cms']) for k, v in texinfo.items()}
        glb.write_glb(bad2, mesh['triangles'], sw, 0.3048, n, materials=mesh.get('materials'))
        swapped = [k for k, e in man.items() if e['cms'] != e['cmt']]
        if swapped:
            check(any('sampler' in x for x in glb_vs_mesh(bad2, mesh, man, tdir)),
                  '%s: comparator rejects a GLB with swapped U/V wrap modes' % n)


# this lane's validate_render (tools/content has a module of the same name earlier on sys.path
# once test_content is loaded)
_vs = importlib.util.spec_from_file_location('stunt_validate_render', os.path.join(HERE, 'validate_render.py'))
VR = importlib.util.module_from_spec(_vs)
_vs.loader.exec_module(VR)
# Floors for the render-vs-emulator pixel diff (measured 2026-11-07, references/tracks-and-roads.md)
MAX_MAE = 16.0
MIN_P32 = 0.75


def t_render():
    """Recompute the render-vs-emulator pixel diff from the stored validation
    frame (validation/emulator.png = screenshot of the dump's frame) and the
    game camera (validation/camera.json) with the CURRENT exported mesh."""
    for n in ASSETS:
        vdir = os.path.join(ROOT, 'assets', 'tracks', n, 'validation')
        cj = json.load(open(os.path.join(vdir, 'camera.json')))
        M = np.array(cj['world_to_clip_row_vector'])
        oM = np.array(cj['other_world_to_clip_row_vector'])
        emu = np.asarray(Image.open(os.path.join(vdir, 'emulator.png')).convert('RGB'))
        mesh = json.load(open(os.path.join(RES, n + '_mesh.json')))
        man, tex = render.load_textures(os.path.join(RES, n + '_textures.json'), RES)
        H, W = emu.shape[:2]
        mask = VR.make_mask(n, H, W)
        img = np.asarray(render.render(mesh, man, tex, W, H, clip=M, bg=VR.BG, bilinear=True))
        cover = VR.cover_of(img, mask)
        res = VR.metrics(emu, img, cover)
        sh, am, scan = VR.controls(emu, img, cover, mask)
        oimg = np.asarray(render.render(mesh, man, tex, W, H, clip=oM, bg=VR.BG, bilinear=True))
        oth = VR.metrics(emu, oimg, VR.cover_of(oimg, mask))
        check(res['pixels'] > 100000, '%s: render covers %d unmasked px of the emulator frame' % (n, res['pixels']))
        check(max(abs(am[0]), abs(am[1])) <= 2,
              '%s: alignment scan best shift %s px (|dx|,|dy| <= 2)' % (n, am))
        check(res['mae'] <= MAX_MAE and res['p32'] >= MIN_P32,
              '%s: pixel diff vs emulator mae %.1f (<= %.0f), %.1f %% px within 32 levels (>= %.0f %%)'
              % (n, res['mae'], MAX_MAE, 100 * res['p32'], 100 * MIN_P32))
        yimg = np.asarray(render.render(mesh, man, tex, W, H, clip=VR.yawed(M), bg=VR.BG, bilinear=True))
        yaw = VR.metrics(emu, yimg, VR.cover_of(yimg, mask))
        check(all(res['mae'] < c['mae'] and res['ncc'] > c['ncc'] for c in (sh, yaw, oth)),
              '%s: beats controls: mae %.1f / ncc %.3f vs shift16 %.1f / %.3f, yaw2deg %.1f / %.3f, %s camera %.1f / %.3f'
              % (n, res['mae'], res['ncc'], sh['mae'], sh['ncc'], yaw['mae'], yaw['ncc'], cj['other_camera'],
                 oth['mae'], oth['ncc']))


def t_dumps():
    from rdram import RDRAM
    import locate
    for n, tid in ASSETS.items():
        dump = os.path.join(DUMPS, n + '_t08.bin')
        if not os.path.exists(dump):
            skip('%s missing (re-extraction / camera checks)' % dump)
            continue
        ram = RDRAM(dump)
        out, rep, sk, texs = track_mesh.build(ram, LABEL[n], tid)
        for t in out['triangles']:
            for k in ('tile', 'mips', 'flags', 'm'):
                t.pop(k, None)
        disk = json.load(open(os.path.join(RES, n + '_mesh.json')))
        for t in disk['triangles']:
            t.pop('m', None)
        check(out['triangles'] == disk['triangles'], '%s: re-extraction from %s equals the export (%d tris)'
              % (n, os.path.basename(dump), len(out['triangles'])))
        ob, obn, ib, _ = locate.find_track(ram, tid)
        obhd = locate.read_obhd(ram, ob, obn)
        insts = locate.read_instances(ram, ib, set(obhd))
        cj = json.load(open(os.path.join(ROOT, 'assets', 'tracks', n, 'validation', 'camera.json')))
        Ms = []
        for root in gamecam.find_frame_roots(ram):
            M, info = gamecam.world_to_clip(ram, insts, obhd, root)
            Ms.append(M)
            check(info['consensus'] >= 3 and info['max_ndc_dev_all_instances'] < 2e-3,
                  '%s: frame DL %s: all %d drawn instances project like their static placement '
                  '(max NDC dev %.1e; %d share the exact matrix, rest drawn eye-scaled)'
                  % (n, info['root'], info['estimates'], info['max_ndc_dev_all_instances'], info['consensus']))
        check(any(np.allclose(M, cj['world_to_clip_row_vector']) for M in Ms),
              '%s: validation/camera.json is the game matrix of this dump' % n)


def t_rice():
    """Rice re-check of every exported tile, re-extracted from the dump with the
    shared pipeline (texexport.rice_check: effective image + tile-size view)."""
    from rdram import RDRAM
    from collections import Counter
    total = Counter()
    swapped_tot = swapped_caught = crc_tot = crc_hit = 0
    for n, tid in ASSETS.items():
        dump = os.path.join(DUMPS, n + '_t08.bin')
        mine = os.path.join(RICE_MINE, n)
        extra = sorted(glob.glob(os.path.join(RICE_MINE, n + '_*')))   # extra sessions, e.g. obstacle1_b
        roots = [r for r in [mine] + extra + [RICE_USER] if os.path.isdir(r)]
        if not os.path.exists(dump) or not os.path.isdir(mine):
            skip('%s: dump or own Rice session %s missing (Rice re-check)' % (n, mine))
            continue
        R = rice_compare.MultiRice(roots)
        ram = RDRAM(dump)
        out, rep, sk, texs = track_mesh.build(ram, LABEL[n], tid)
        man = json.load(open(os.path.join(RES, n + '_textures.json')))
        cnt, stale = Counter(), []
        for k in sorted(man):
            d = texs[k]
            v, f, alpha, note = texexport.rice_check(R, d, ram)
            cnt[v] += 1
            if man[k].get('rice', '').split(':')[0] != v:
                stale.append(k)
            if v != 'exact' or note:
                continue
            crc_tot += 1
            same_crc = int(f.split('#')[1], 16) == rice_compare.tex_crc(ram, d)
            crc_hit += same_crc
            if not same_crc or d['h'] < 2 or d['rgba'][:4 * d['w']] == d['rgba'][4 * d['w']:8 * d['w']]:
                continue
            w = d['w']
            px = d['indices'] is None
            src, bpp = (d['rgba'], 4) if px else (d['indices'], 1)
            mut = src[w * bpp:2 * w * bpp] + src[:w * bpp] + src[2 * w * bpp:]
            md = dict(d)
            md.pop('tile_view', None)
            if px:
                md['rgba'] = mut
            else:
                md['indices'] = mut
                md['rgba'] = b''.join(bytes(d['palette'][i]) for i in mut)
            mv = R.check(md, ram)
            if mv[0] in ('exact', 'crop') and mv[1] != f:
                continue
            swapped_tot += 1
            swapped_caught += mv[0] == 'mismatch'
        total.update(cnt)
        check(cnt['mismatch'] == 0, '%s: no texture contradicts a Rice dump (%s)' % (n, dict(cnt)))
        check(not stale, '%s: manifest Rice verdicts equal the re-check (%d stale)' % (n, len(stale)))
        check(cnt['exact'] + cnt['crop'] >= 0.8 * len(man),
              '%s: >= 80 %% of textures pixel-identical to Rice (%d exact + %d crop of %d)'
              % (n, cnt['exact'], cnt['crop'], len(man)))
    if crc_tot:
        check(crc_hit >= 0.9 * crc_tot, 'Rice CRC model reproduces the dump file CRC for %d/%d exact textures'
              % (crc_hit, crc_tot))
        check(swapped_tot > 0 and swapped_caught == swapped_tot,
              'row-swapped decodes of %d Rice-validated textures are all caught as mismatch (%d)'
              % (swapped_tot, swapped_caught))
    print('Rice totals:', dict(total))


def main():
    for t in (t_gbi, t_shade, t_mtx, t_exports, t_glb, t_render, t_dumps, t_rice):
        print('---', t.__name__)
        try:
            t()
        except Exception as e:
            import traceback
            traceback.print_exc()
            check(False, '%s raised %r' % (t.__name__, e))
    print('=== %d passed, %d failed' % (NPASS[0], len(FAIL)))
    for f in FAIL:
        print('  FAILED:', f)
    return 1 if FAIL else 0


if __name__ == '__main__':
    sys.exit(main())
