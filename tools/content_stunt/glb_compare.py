#!/opt/homebrew/bin/python3.13
"""Pixel-diff each arena's GLB read-back render against its JSON-mesh render
with the SAME camera: the game's own world->clip matrix stored by
validate_render.py in assets/tracks/<n>/validation/camera.json (docs/053).

GLB frame = 0.3048 * (x, y, -z) (lib/glb.py, mirror (1,1,-1)), so the GLB is
rendered with  clip_glb = diag(1/0.3048, 1/0.3048, -1/0.3048, 1) . M.
Noise floor = the JSON mesh with positions/colours/UVs rounded through float32
as the GLB stores them, rendered with M. Pass rule (as tools/content): the
> 4-level diff <= 1 % and <= 2 x the float32 floor + 0.05 %.
Writes validation/glb_readback.png, validation/glb_vs_json_diff.png and
fixtures/glb_compare_last.json. usage: glb_compare.py [names...]
"""
import sys, os, json
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'lib'))
import numpy as np
from PIL import Image
import render, glb_readback

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
RES = os.path.join(ROOT, 'Rush2049-Mac', 'Resources', 'meshes')   # single resources folder
NAMES = ['stunt1', 'stunt2', 'stunt3', 'stunt4', 'obstacle1']
FT = 0.3048


def pct(a, b):
    d = np.abs(a - b).max(2)
    return 100.0 * (d > 0).mean(), 100.0 * (d > 4).mean(), d


def compare(name):
    adir = os.path.join(ROOT, 'assets', 'tracks', name)
    M = np.array(json.load(open(os.path.join(adir, 'validation', 'camera.json')))['world_to_clip_row_vector'])
    mesh = json.load(open(os.path.join(RES, name + '_mesh.json')))
    man, tex = render.load_textures(os.path.join(RES, name + '_textures.json'), RES)
    gmesh, gtex = glb_readback.load(os.path.join(adir, name + '.glb'))
    G = np.diag([1 / FT, 1 / FT, -1 / FT, 1.0]) @ M
    W, H, bg = 640, 480, (40, 40, 60)
    a = np.asarray(render.render(mesh, man, tex, W, H, clip=M, bg=bg), np.int16)
    g = np.asarray(render.render(gmesh, None, gtex, W, H, clip=G, bg=bg), np.int16)
    f32 = {'triangles': [dict(t, p=np.float32(np.float32(np.array(t['p']) * np.array([FT, FT, -FT])) /
                                             np.float32([FT, FT, -FT])).astype(np.float64).tolist(),
                              c=(np.round(np.float32(np.array(t['c']) / 255.0) * 255)).tolist())
                       for t in mesh['triangles']]}
    fl = np.asarray(render.render(f32, man, tex, W, H, clip=M, bg=bg), np.int16)
    any_, big, d = pct(a, g)
    fany, fbig, _ = pct(a, fl)
    Image.fromarray(g.astype(np.uint8)).save(os.path.join(adir, 'validation', 'glb_readback.png'))
    Image.fromarray(np.concatenate([a, g, np.repeat((d * 16).clip(0, 255)[..., None], 3, 2)], 1).astype(np.uint8)
                    ).save(os.path.join(adir, 'validation', 'glb_vs_json_diff.png'))
    ok = big <= 1.0 and big <= 2 * fbig + 0.05
    return {'name': name, 'px_diff_pct': any_, 'px_diff_gt4_pct': big, 'f32_floor_pct': fany,
            'f32_floor_gt4_pct': fbig, 'ok': bool(ok)}


def main():
    names = sys.argv[1:] or NAMES
    out, rc = [], 0
    for n in names:
        r = compare(n)
        out.append(r)
        print('%-10s GLB vs JSON: %.4f %% px differ, %.4f %% by >4 | float32 floor %.4f %% / %.4f %%  %s'
              % (n, r['px_diff_pct'], r['px_diff_gt4_pct'], r['f32_floor_pct'], r['f32_floor_gt4_pct'],
                 'ok' if r['ok'] else 'BAD'))
        rc |= not r['ok']
    os.makedirs(os.path.join(HERE, 'fixtures'), exist_ok=True)
    json.dump(out, open(os.path.join(HERE, 'fixtures', 'glb_compare_last.json'), 'w'), indent=1)
    return rc


if __name__ == '__main__':
    sys.exit(main())
