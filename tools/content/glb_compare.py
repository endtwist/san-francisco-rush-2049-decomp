#!/opt/homebrew/bin/python3.13
"""Pixel-diff a GLB read-back render against the JSON-mesh render, SAME camera.

The GLB is decoded by glb_readback.load (positions, UVs, colours, embedded PNG
textures, samplers) and rendered with render.py; the app JSON mesh + .rgba
textures are rendered with the same camera expressed in the GLB's frame:
  tracks: GLB = 0.3048 * (x, y, -z)            (render's mirror_z frame, scaled)
  cars:   GLB = 0.3048/16 * (-x, y, z)         (= 180 deg about y of that frame)
The near plane is scaled with the geometry. Residual differences come from
float32 positions/colours in the GLB (edge pixels, colour LSBs).

Cameras: tracks use assets/tracks/<n>/validation/camera.json (player view);
cars use the 3/4 front view of validate_car.py.

usage: glb_compare.py [names...]   (default: every exported track/arena/car)
prints one line per asset: px differing (any channel) / px differing by > 4
levels, next to a NOISE FLOOR = the same metric between the JSON render and a
render of the JSON mesh with its positions/colours/UVs rounded through float32
the way the GLB stores them (this scene content is sensitive to sub-ulp
vertex moves: coplanar decals z-fight, UVs sit on texel boundaries). Writes
validation/glb_vs_json_diff.png and fixtures/glb_compare_last.json.
Exit 1 if any asset's > 4-level diff exceeds --max-pct (default 1.0) or
2 x its float32 floor + 0.05 %.
"""
import sys, os, json, math, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
import render, glb_readback

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
RES = os.path.join(ROOT, 'tools', 'content', 'meshes')   # single resources folder
FT = 0.3048


def compare(name):
    car = name.startswith('car_')
    adir = os.path.join(ROOT, 'assets', 'cars' if car else 'tracks', name)
    camdir = adir
    if name.endswith('_props'):            # references/display-lists-and-textures.md: assets/tracks/<venue>/props/, venue camera
        base = name[:-len('_props')]
        camdir = os.path.join(ROOT, 'assets', 'tracks', base)
        adir = os.path.join(camdir, 'props')
    mesh = json.load(open(os.path.join(RES, name + '_mesh.json')))
    man, tex = render.load_textures(os.path.join(RES, name + '_textures.json'), RES)
    gmesh, gtex = glb_readback.load(os.path.join(adir, name + '.glb'))
    if car:
        az, el, r = 35, 18, 260.0
        eye = (r * math.cos(math.radians(el)) * math.sin(math.radians(az)),
               r * math.sin(math.radians(el)) + 20,
               r * math.cos(math.radians(el)) * math.cos(math.radians(az)))
        tgt = (0.0, 18.0, 0.0)
        s = FT / 16.0
        g = lambda v: (-v[0] * s, v[1] * s, v[2] * s)      # JSON cam -> GLB frame
        W, H, fov, bg, near = 320, 240, 45, (30, 30, 50), 1.0
    else:
        cj = json.load(open(os.path.join(camdir, 'validation', 'camera.json')))
        eye, tgt, fov = cj['eye'], cj['target'], cj['fov']
        s = FT
        g = lambda v: (v[0] * s, v[1] * s, -v[2] * s)
        W, H, bg, near = 640, 480, (40, 40, 60), 1.0
    a = np.asarray(render.render(mesh, man, tex, W, H, cam=(eye, tgt), fov=fov, bg=bg, near=near), np.int16)
    # noise floor: the SAME JSON mesh with positions, colours and UVs rounded
    # through float32 exactly as the GLB stores them (in game units again)
    f32 = lambda x: float(np.float32(x))
    q = {'triangles': []}
    for t in mesh['triangles']:
        e = man.get(t['tex']) if t['tex'] else None
        tw, th = (e['w'], e['h']) if e else (1, 1)
        q['triangles'].append({'tex': t['tex'],
                               'p': [[f32(x * s) / s for x in v] for v in t['p']],
                               'c': [[f32(c / 255.0) * 255 for c in v] for v in t['c']],
                               'uv': [[f32(v[0] / 32.0 / tw) * tw * 32, f32(v[1] / 32.0 / th) * th * 32] for v in t['uv']]})
    fl = np.asarray(render.render(q, man, tex, W, H, cam=(eye, tgt), fov=fov, bg=bg, near=near), np.int16)
    b = np.asarray(render.render(gmesh, None, gtex, W, H, cam=(g(eye), g(tgt)), fov=fov, bg=bg,
                                 mirror_z=False, near=near * s), np.int16)
    d = np.abs(a - b).max(axis=2)
    n = d.size
    any_pct = 100.0 * (d > 0).sum() / n
    big_pct = 100.0 * (d > 4).sum() / n
    df = np.abs(a - fl).max(axis=2)
    floor_any, floor_big = 100.0 * (df > 0).sum() / n, 100.0 * (df > 4).sum() / n
    bgv = np.array(bg, np.int16)
    cover = 100.0 * (np.abs(a - bgv).max(axis=2) > 0).sum() / n
    os.makedirs(os.path.join(adir, 'validation'), exist_ok=True)
    vis = np.concatenate([a, b, np.repeat(np.clip(d * 16, 0, 255)[..., None], 3, 2)], axis=1).astype(np.uint8)
    Image.fromarray(vis).save(os.path.join(adir, 'validation', 'glb_vs_json_diff.png'))
    return any_pct, big_pct, cover, floor_any, floor_big


def main():
    a = sys.argv[1:]
    mx = 1.0
    if '--max-pct' in a:
        i = a.index('--max-pct')
        mx = float(a[i + 1])
        del a[i:i + 2]
    names = a or sorted(os.path.basename(p)[:-10] for p in glob.glob(os.path.join(RES, '*_mesh.json'))
                        if os.path.basename(p).startswith(('track2_', 'track3_', 'track5_', 'track6_', 'battle'))
                        or (os.path.basename(p)[:4] == 'car_' and os.path.basename(p)[4:6].isdigit()))
    names = [n for n in names if not n.endswith('_sky')]     # camera-anchored, local feet: no venue camera
    bad = 0
    res = {}
    for n in names:
        any_pct, big_pct, cover, fa, fb = compare(n)
        res[n] = {'px_diff_any_pct': round(any_pct, 4), 'px_diff_gt4_pct': round(big_pct, 4),
                  'float32_floor_any_pct': round(fa, 4), 'float32_floor_gt4_pct': round(fb, 4),
                  'coverage_pct': round(cover, 2)}
        ok = big_pct <= mx and big_pct <= 2 * fb + 0.05
        bad += not ok
        print('%-9s %s  GLB vs JSON: any %.4f%% >4 %.4f%% | JSON vs float32-rounded JSON: any %.4f%% >4 %.4f%% (cover %.1f%%)'
              % (n, 'ok ' if ok else 'BAD', any_pct, big_pct, fa, fb, cover))
    json.dump(res, open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'fixtures', 'glb_compare_last.json'), 'w'),
              indent=1, sort_keys=True)
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
