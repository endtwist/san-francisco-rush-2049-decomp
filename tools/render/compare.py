#!/opt/homebrew/bin/python3.13
"""Structural comparison of a rendered draw list against the emulator frame
. Validation is visual/structural equivalence, not pixel
identity.

  compare.py FRAMEDIR EMU.png DUMP.bin [--manifest TEXTURES.json] [--nocull FRAMEDIR2] [--out SIDE.png]
  (FRAMEDIR2 = rdl_dump --no-culldl output of the same task)

Checks:
  1. image: MAE / PSNR vs the emulator screenshot, Pearson r of Sobel edge maps
     (geometry/placement), 4x4 region MAE grid.
  2. textures: every draw whose texture program is in a tools/content manifest
     must decode to the manifest's RGBA (sha1) -- an independent decoder that
     was itself validated against Rice dumps.
  3. objects: object-stream draws found by the independent Python frame-DL
     walker (tools/content/framedl.py, references/tracks-and-roads.md) vs the C interpreter's object
     attribution (same streams, same order).
Writes FRAMEDIR/compare.json and a side-by-side PNG (emulator | render | diff x4).
"""
import hashlib, json, os, sys
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'content'))


def sobel(g):
    gx = np.zeros_like(g); gy = np.zeros_like(g)
    gx[1:-1, 1:-1] = (g[:-2, 2:] + 2 * g[1:-1, 2:] + g[2:, 2:]) - (g[:-2, :-2] + 2 * g[1:-1, :-2] + g[2:, :-2])
    gy[1:-1, 1:-1] = (g[2:, :-2] + 2 * g[2:, 1:-1] + g[2:, 2:]) - (g[:-2, :-2] + 2 * g[:-2, 1:-1] + g[:-2, 2:])
    return np.hypot(gx, gy)


def image_metrics(emu, ren):
    e = np.asarray(emu.convert('RGB').resize((640, 480)), dtype=np.float64)
    r = np.asarray(ren.convert('RGB').resize((640, 480)), dtype=np.float64)
    d = np.abs(e - r)
    mae = d.mean()
    mse = (d ** 2).mean()
    psnr = 10 * np.log10(255 ** 2 / mse) if mse > 0 else 99.0
    # edges at native-ish scale (320x240) so 1-px AA differences do not dominate
    eg = np.asarray(emu.convert('L').resize((320, 240), Image.BILINEAR), dtype=np.float64)
    rg = np.asarray(ren.convert('L').resize((320, 240), Image.BILINEAR), dtype=np.float64)
    es, rs = sobel(eg).ravel(), sobel(rg).ravel()
    edge_r = float(np.corrcoef(es, rs)[0, 1])
    grid = [[round(float(d[y * 120:(y + 1) * 120, x * 160:(x + 1) * 160].mean()), 1) for x in range(4)] for y in range(4)]
    return {'mae': round(float(mae), 2), 'psnr': round(float(psnr), 2), 'edge_r': round(edge_r, 3), 'mae_grid_4x4': grid}, d


def texture_check(frame, framedir, manifest):
    """Two manifest generations are supported:
    - keyed by references/display-lists-and-textures.md texture key (tools/content since references/display-lists-and-textures.md): every texture
      whose key is in the manifest must have the manifest's RGBA (sha1) and dims;
    - legacy (keyed by texture-program address): compared via draw.texprog."""
    man = json.load(open(manifest))
    keyed = all(isinstance(v, dict) and v.get('key') == k for k, v in list(man.items())[:8])
    ok, bad, miss, bads = 0, 0, 0, []
    if keyed:
        for t in frame['textures']:
            m = man.get(t['key'])
            if m is None:
                miss += 1
                continue
            rgba = Image.open(os.path.join(framedir, 'tex', t['key'] + '.png')).convert('RGBA').tobytes()
            if (t['w'], t['h']) == (m['w'], m['h']) and hashlib.sha1(rgba).hexdigest() == m['sha1']:
                ok += 1
            else:
                bad += 1
                bads.append(t['key'])
        return {'manifest': 'references/display-lists-and-textures.md keys', 'keys_checked': ok + bad, 'exact': ok, 'mismatch': bad,
                'not_in_manifest': miss, 'mismatches': bads[:20]}
    seen = set()
    for d in frame['draws']:
        tp = d['texprog']
        if not d['tex'] or d['tex'][0] < 0 or tp in seen:
            continue
        seen.add(tp)
        if tp not in man:
            miss += 1
            continue
        t = frame['textures'][d['tex'][0]]
        m = man[tp]
        rgba = Image.open(os.path.join(framedir, 'tex', t['key'] + '.png')).convert('RGBA').tobytes()
        if (t['w'], t['h']) == (m['w'], m['h']) and hashlib.sha1(rgba).hexdigest() == m['sha1']:
            ok += 1
        else:
            bad += 1
            bads.append(tp)
    return {'manifest': 'legacy (texture program)', 'programs_checked': ok + bad, 'exact': ok, 'mismatch': bad,
            'not_in_manifest': miss, 'mismatches': bads[:20]}


def object_check(frame, dump, nocull_frame=None):
    from rdram import RDRAM
    import framedl, locate
    if dump.endswith('.gz'):
        import gzip, tempfile
        tmp = tempfile.NamedTemporaryFile(suffix='.bin', delete=False)
        tmp.write(gzip.open(dump).read()); tmp.close()
        ram = RDRAM(tmp.name)
        os.unlink(tmp.name)
    else:
        ram = RDRAM(dump)
    streams = {}
    for base, n in locate.find_catalogs(ram, min_len=1):
        for name, e in locate.read_obhd(ram, base, n).items():
            for li, l in enumerate(e['lods']):
                streams.setdefault(l['cmds'], (name, li))
    root = int(frame['dl_start'], 16)
    try:
        py = framedl.walk(ram, root, stop_at=set(streams))
    except Exception as ex:      # the Python walker is strict (unknown opcodes raise)
        return {'python_walker_error': str(ex)}
    py_seq = [streams[d['target']][0] for d in py if d.get('target')]
    out = {'python_object_calls': len(py_seq)}
    if nocull_frame:
        c_seq = json.load(open(os.path.join(nocull_frame, 'frame.json')))['object_calls']
        out['c_object_calls_nocull'] = len(c_seq)
        out['sequence_identical'] = c_seq == py_seq
        if c_seq != py_seq:
            k = next((i for i, (x, y) in enumerate(zip(c_seq, py_seq)) if x != y), min(len(c_seq), len(py_seq)))
            out['first_difference'] = {'index': k, 'c': c_seq[k:k + 3], 'python': py_seq[k:k + 3]}
    c_calls = frame.get('object_calls', [])
    out['c_object_calls_after_culldl'] = len(c_calls)
    out['c_objects_with_triangles'] = len(frame['objects'])
    return out


def main():
    a = sys.argv
    framedir, emu_png, dump = a[1], a[2], a[3]
    manifest = a[a.index('--manifest') + 1] if '--manifest' in a else None
    out = a[a.index('--out') + 1] if '--out' in a else os.path.join(framedir, 'side_by_side.png')
    frame = json.load(open(os.path.join(framedir, 'frame.json')))
    emu = Image.open(emu_png).convert('RGB')
    ren = Image.open(os.path.join(framedir, 'render.png')).convert('RGB')
    if ren.size[1] < emu.size[1] and ren.size[0] == emu.size[0]:
        # VI stage: the emulator (glide64, VI scale of a 220-line image) shows
        # 476 content lines + 4 black lines at 640x480; render at 640x476.
        pad = Image.new('RGB', emu.size)
        pad.paste(ren, (0, 0))
        ren = pad
    rep = {'frame': framedir, 'emulator': emu_png}
    kinds = [0, 0, 0]
    tris = 0
    for d in frame['draws']:
        kinds[d['kind']] += 1
        if d['kind'] == 0:
            tris += d['n'] // 3
    rep['drawlist'] = {'draws': len(frame['draws']), 'tri_draws': kinds[0], 'texrects': kinds[1], 'fillrects': kinds[2],
                       'triangles': tris, 'textures': len(frame['textures']),
                       'objects_drawn': len(frame['objects']), 'interp_errors': frame['stats']['errors'],
                       'unknown_ops': frame['stats']['unknown_ops']}
    rep['image'], diff = image_metrics(emu, ren)
    if manifest:
        rep['textures_vs_manifest'] = texture_check(frame, framedir, manifest)
    nocull = a[a.index('--nocull') + 1] if '--nocull' in a else None
    rep['objects_vs_python_walker'] = object_check(frame, dump, nocull)
    side = Image.new('RGB', (1920, 480))
    side.paste(emu.convert('RGB').resize((640, 480)), (0, 0))
    side.paste(ren.convert('RGB').resize((640, 480)), (640, 0))
    side.paste(Image.fromarray(np.clip(diff * 4, 0, 255).astype(np.uint8)), (1280, 0))
    side.save(out)
    json.dump(rep, open(os.path.join(framedir, 'compare.json'), 'w'), indent=1)
    print(json.dumps(rep, indent=1))


if __name__ == '__main__':
    main()
