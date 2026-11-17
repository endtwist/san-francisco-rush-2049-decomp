#!/opt/homebrew/bin/python3.13
"""Side-by-side: N64 battle1 (Rush2049-Mac/Resources, extracted from the ROM/emulator,
references/tracks-and-roads.md) vs the DC DM1 converted by export_arena.py (Aug-2000 build = same content
generation as the N64 release; Apr build for reference). Same camera, same rasterizer.
Also reports a geometric check: fraction of DC triangle centroids within 1 ft of the
N64 surface set (nearest-centroid test)."""
import sys, os, json
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, 'tools', 'content'))
import render, preview
from PIL import Image

def drop(mesh, names):
    keep = []; i = 0
    for inst in mesh['instances']:
        n = inst['triangles']
        if inst['name'] not in names: keep += mesh['triangles'][i:i + n]
        i += n
    return dict(mesh, triangles=keep)

def main():
    res = os.path.join(ROOT, 'tools', 'content', 'meshes')
    n64 = preview.load(os.path.join(res, 'battle1_mesh.json'))
    aug = preview.load(os.path.join(ROOT, 'assets/dc_cut/dm1_aug/meshes/dm1_aug_mesh.json'))
    apr = preview.load(os.path.join(ROOT, 'assets/dc_cut/dm1_apr/meshes/dm1_apr_mesh.json'))
    augm = drop(aug[0], {'DM1L17'})        # DC-only roof/dome piece (not in the N64 instance list)
    lo, hi = preview.bounds(n64[0])
    c = [(lo[a] + hi[a]) / 2 for a in range(3)]
    cam = ((c[0] + 500, hi[1] + 700, c[2] + 900), (c[0], lo[1], c[2]))
    tiles = []
    for (m, man, tex), lab in ((n64, 'N64 battle1 (ROM, references/tracks-and-roads.md)'), ((augm, aug[1], aug[2]), 'DC Aug-2000 DM1 (converted)'),
                               ((apr[0], apr[1], apr[2]), 'DC Apr-2000 DM1 (converted)')):
        # common top-view frame: pad every mesh with the union bbox by rendering with fixed bounds
        top = render.render(m, man, tex, 520, 520, top=True)
        obl = render.render(m, man, tex, 520, 390, cam=cam, fov=55)
        col = Image.new('RGB', (520, 910), (20, 20, 24)); col.paste(top, (0, 0)); col.paste(obl, (0, 520))
        tiles.append(preview.label(col, lab))
    out = Image.new('RGB', (520 * 3 + 8, 910), (0, 0, 0))
    for i, t in enumerate(tiles): out.paste(t, (i * 524, 0))
    p = os.path.join(ROOT, 'assets/dc_cut/compare/dm1_n64_vs_dc.png'); os.makedirs(os.path.dirname(p), exist_ok=True)
    out.save(p)
    # geometry check
    def cents(m): return np.array([np.mean(t['p'], 0) for t in m['triangles']])
    A = cents(n64[0]); B = cents(augm)
    d = np.sqrt(((B[:, None, :] - A[None, :, :]) ** 2).sum(-1)).min(1)
    rep = dict(n64_tris=len(A), dc_aug_tris=len(B), dc_apr_tris=len(apr[0]['triangles']),
               dc_centroids_within_1ft=float((d < 1).mean()), within_8ft=float((d < 8).mean()),
               median_ft=float(np.median(d)))
    json.dump(rep, open(os.path.join(ROOT, 'assets/dc_cut/compare/dm1_geometry_check.json'), 'w'), indent=1)
    print(p, rep)

if __name__ == '__main__':
    main()
