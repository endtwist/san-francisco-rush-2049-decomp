#!/usr/bin/env python3
"""Extract the ROM content that no shipped load path reaches into assets/cut/ (ROM-only).

usage: extract_cut.py [--out DIR]     (default: assets/cut)

What is extracted (reachability evidence: references/rom-and-resources.md, tools/census/test.sh):
  res069  results/records screen texture pack   - no code requests id 0x45
  res070-075  localized race-HUD word textures   - no code requests ids 0x46..0x4B
  res037 + res053  font 15 "AERO-PLAIN7KA64" atlas + metrics - no font-setter call yields 15
  res060 object TRK_S5G1  a 5th STUNT arena outline in the track-select icon pack (the game's
                          name tables stop at STUNT 4 / TRK_S4G1; no SPIC5 picture exists)
  0x36BCA8  8 bytes not covered by any resource stream
Each resource is also written decoded (.bin) so nothing depends on this script's decoders.
"""
import json, os, struct, sys, hashlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import restable, objs

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
LANG = ['english', 'spanish', 'italian', 'german', 'dutch', 'french']

def intensity(d, t):
    """Palette-less font atlases: 4-bit = I4, 8-bit = IA8 (high nibble intensity, low nibble alpha)."""
    w, h, bits = t['w'], t['h'], t['bits']; rb = w * bits // 8; px = []
    for y in range(h):
        row = d[t['off'] + y * rb:t['off'] + (y + 1) * rb]; out = []
        for xx in range(w):
            if bits == 4:
                v = (row[xx >> 1] >> (4 if xx % 2 == 0 else 0)) & 15; out.append((v * 17, v * 17, v * 17, 255 if v else 0))
            else:
                v = row[xx]; i, a = (v >> 4) * 17, (v & 15) * 17; out.append((i, i, i, a))
        px.append(out)
    return px[::-1]

def tex_pngs(d, outdir, prefix):
    t, p = objs.textures(d)
    ims = []; rows = []
    for x in t:
        px = objs.decode(d, x, p, swap_odd=False, flip=True) if x['pal'] < len(p) else intensity(d, x)
        fn = '%s_%s.png' % (prefix, x['name'].replace('/', '_'))
        objs.png(os.path.join(outdir, fn), px)
        ims.append(px)
        rows.append(dict(name=x['name'], w=x['w'], h=x['h'], bits=x['bits'], file=fn))
    if ims:
        objs.png(os.path.join(outdir, prefix + '_sheet.png'), objs.sheet(ims, width=640))
    return rows

def obj_mesh(d, name):
    """Untextured F3DEX2 object from an OBJS container: OBHD record +0x20 = DL offset,
    +0x24 = vertex pool offset (both file-relative). Returns (verts, tris)."""
    e = objs.directory(d)
    o, c = e['OBHD']
    names = objs.object_names(d)
    k = names.index(name)
    rec = d[o + 88 * k:o + 88 * (k + 1)]
    dl, vb = struct.unpack_from('>II', rec, 0x20)
    cache = [None] * 64; verts = []; tris = []; pc = dl
    while pc + 8 <= len(d):
        w0, w1 = struct.unpack_from('>II', d, pc); pc += 8
        op = w0 >> 24
        if op == 0x01:                         # G_VTX
            n = (w0 >> 12) & 0xFF; v0 = ((w0 >> 1) & 0x7F) - n
            for i in range(n):
                x, y, z = struct.unpack_from('>hhh', d, w1 + 16 * i)
                rgba = d[w1 + 16 * i + 12:w1 + 16 * i + 16]
                cache[v0 + i] = len(verts); verts.append((x, y, z, rgba.hex()))
        elif op == 0x05:                       # G_TRI1
            tris.append(tuple(cache[((w0 >> s) & 0xFF) // 2] for s in (16, 8, 0)))
        elif op == 0x06:                       # G_TRI2
            tris.append(tuple(cache[((w0 >> s) & 0xFF) // 2] for s in (16, 8, 0)))
            tris.append(tuple(cache[((w1 >> s) & 0xFF) // 2] for s in (16, 8, 0)))
        elif op == 0xDF:                       # G_ENDDL
            break
    return verts, tris

def svg(path, verts, tris, title):
    xs = [v[0] for v in verts]; zs = [v[2] for v in verts]
    x0, x1, z0, z1 = min(xs), max(xs), min(zs), max(zs)
    s = 300.0 / max(x1 - x0, z1 - z0, 1)
    out = ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">' %
           ((x1 - x0) * s + 20, (z1 - z0) * s + 40, (x1 - x0) * s + 20, (z1 - z0) * s + 40),
           '<rect width="100%" height="100%" fill="#202028"/>',
           '<text x="10" y="16" fill="#ccc" font-family="monospace" font-size="12">%s</text>' % title]
    for t in tris:
        pts = ' '.join('%.1f,%.1f' % ((verts[i][0] - x0) * s + 10, (verts[i][2] - z0) * s + 30) for i in t)
        out.append('<polygon points="%s" fill="#e0c040" stroke="#e0c040" stroke-width="0.5"/>' % pts)
    out.append('</svg>')
    open(path, 'w').write('\n'.join(out))

def raster(verts, tris, W=160):
    """Top view (x, z) filled-triangle preview."""
    xs = [v[0] for v in verts]; zs = [v[2] for v in verts]
    s = (W - 10) / max(max(xs) - min(xs), max(zs) - min(zs), 1)
    P = [((v[0] - min(xs)) * s + 5, (v[2] - min(zs)) * s + 5) for v in verts]
    img = [[(30, 30, 40, 255)] * W for _ in range(W)]
    for t in tris:
        a, b, c = [P[i] for i in t]
        for y in range(int(min(a[1], b[1], c[1])), int(max(a[1], b[1], c[1])) + 1):
            for x in range(int(min(a[0], b[0], c[0])), int(max(a[0], b[0], c[0])) + 1):
                e = [(q[0] - p[0]) * (y + .5 - p[1]) - (q[1] - p[1]) * (x + .5 - p[0]) for p, q in ((a, b), (b, c), (c, a))]
                if 0 <= x < W and 0 <= y < W and (min(e) >= 0 or max(e) <= 0): img[y][x] = (230, 190, 60, 255)
    return img

def objfile(path, verts, tris):
    with open(path, 'w') as f:
        f.write('# extracted from ROM by tools/census/extract_cut.py\n')
        for v in verts: f.write('v %d %d %d\n' % v[:3])
        for t in tris: f.write('f %d %d %d\n' % tuple(i + 1 for i in t))

def main(out=None, rom=None, quiet=False):
    """rom: the cartridge bytes in big-endian (.z64) order; read from $GC_ROM / the repo's .z64 when None."""
    if out is None:
        out = sys.argv[sys.argv.index('--out') + 1] if '--out' in sys.argv else os.path.join(ROOT, 'assets', 'cut')
    os.makedirs(out, exist_ok=True)
    import romimg
    img, res = restable.load(romimg.Image(rom) if rom is not None else None); r = img.r
    manifest = dict(generator='tools/census/extract_cut.py', rom_sha1=hashlib.sha1(r).hexdigest(), items=[])
    def dec(i):
        d, used = restable.decode(r, res[i])
        return d, used
    def raw(i, sub):
        d, used = dec(i)
        fn = os.path.join(sub, 'res%03d.bin' % i)
        open(os.path.join(out, fn), 'wb').write(d)
        return dict(id=i, rom='0x%06X' % res[i]['rom'], rom_len=used, method=restable.METHODS[res[i]['method']],
                    decoded_size=len(d), sha1=hashlib.sha1(d).hexdigest(), bin=fn), d
    # results / records screen
    sub = 'res069_results_screen'; os.makedirs(os.path.join(out, sub), exist_ok=True)
    it, d = raw(69, sub)
    it.update(kind='texture pack (OBJS, textures only)', textures=tex_pngs(d, os.path.join(out, sub), 'tex'),
              reachability='UNREACHABLE: no request of id 0x45 in boot/game/ovl_a/ovl_b; never DMA-d in any observed scenario')
    manifest['items'].append(it)
    # localized HUD words
    for k in range(6):
        i = 70 + k; sub = 'res%03d_hud_words_%s' % (i, LANG[k]); os.makedirs(os.path.join(out, sub), exist_ok=True)
        it, d = raw(i, sub)
        it.update(kind='texture pack (OBJS, textures only), language by content', language=LANG[k],
                  textures=tex_pngs(d, os.path.join(out, sub), 'tex'),
                  reachability='UNREACHABLE: no request of id 0x%X (0x46 + language) anywhere; never DMA-d' % i)
        manifest['items'].append(it)
    # font 15
    sub = 'res037_res053_font15_aero_plain7ka'; os.makedirs(os.path.join(out, sub), exist_ok=True)
    it, d = raw(37, sub)
    it.update(kind='FONT atlas (OBJS)', textures=tex_pngs(d, os.path.join(out, sub), 'atlas'),
              reachability='NO STATIC SITE: font loader 0x800B4200 loads 0x16+font; every constant font id passed to '
                           '0x800B42F0/0x800B4200 is 0-14; never DMA-d')
    manifest['items'].append(it)
    it, d = raw(53, sub)
    it.update(kind='font metrics for font 15', reachability='as res037 (id 0x26+15)')
    manifest['items'].append(it)
    # TRK_S5G1 + the shipped outlines for comparison
    sub = 'res060_TRK_S5G1_stunt5_outline'; os.makedirs(os.path.join(out, sub), exist_ok=True)
    d, used = dec(60)
    meshes = {}
    for nm in ('TRK_S1G1', 'TRK_S2G1', 'TRK_S3G1', 'TRK_S4G1', 'TRK_S5G1'):
        v, t = obj_mesh(d, nm)
        meshes[nm] = (v, t)
        svg(os.path.join(out, sub, nm + '.svg'), v, t, nm + (' (CUT: no STUNT 5)' if nm == 'TRK_S5G1' else ' (shipped)'))
        objfile(os.path.join(out, sub, nm + '.obj'), v, t)
    objs.png(os.path.join(out, sub, 'stunt_outlines_S1-S5.png'), objs.sheet([raster(*meshes[n]) for n in sorted(meshes)], width=900))
    v5 = sorted((x, z) for x, y, z, c in meshes['TRK_S5G1'][0])
    dup = [nm for nm in meshes if nm != 'TRK_S5G1' and sorted((x, z) for x, y, z, c in meshes[nm][0]) == v5]
    manifest['items'].append(dict(id=60, object='TRK_S5G1', kind='untextured F3DEX2 outline (track-select map shape)',
        verts=len(meshes['TRK_S5G1'][0]), tris=len(meshes['TRK_S5G1'][1]), duplicate_of=dup,
        files=[sub + '/TRK_S5G1.svg', sub + '/TRK_S5G1.obj', sub + '/stunt_outlines_S1-S5.png'],
        reachability='UNREACHABLE: resource 60 is loaded (track select), but the object is never named: ovl_a name table '
                     '0x803B8DDC lists TRK_T1-6, D1-8, S1-4, O1, SEL; level tables stop at STUNT 4 (19 levels); '
                     'no SPIC5 preview texture, no STUNT5 geometry/placement/road/route resource'))
    # 8 unreferenced bytes
    gap = r[0x36BCA8:0x36BCB0]
    manifest['items'].append(dict(rom='0x36BCA8', size=8, bytes=gap.hex(), kind='inter-resource gap (not a stream)',
        reachability='UNREACHABLE: between res059 end and res060 start'))
    json.dump(manifest, open(os.path.join(out, 'manifest.json'), 'w', newline='\n'), indent=1)
    if not quiet:
        print('wrote', out, len(manifest['items']), 'items; TRK_S5G1 duplicate_of', dup)
    return sum(len(fs) for _, _, fs in os.walk(out))

if __name__ == '__main__':
    main()
