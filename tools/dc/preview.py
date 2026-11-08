#!/opt/homebrew/bin/python3.13
"""Render previews with tools/content/render.py (same rasterizer as the N64 validation).
usage: preview.py <mesh.json> <out_prefix> [--cam ex ey ez tx ty tz]"""
import sys, os, json
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'content'))
import render
from PIL import Image, ImageDraw

def load(mesh_path):
    mesh = json.load(open(mesh_path))
    man_path = mesh_path.replace('_mesh.json', '_textures.json')
    man, tex = render.load_textures(man_path, os.path.dirname(man_path))
    return mesh, man, tex

def bounds(mesh):
    P = [p for t in mesh['triangles'] for p in t['p']]
    lo = [min(p[a] for p in P) for a in range(3)]; hi = [max(p[a] for p in P) for a in range(3)]
    return lo, hi

def oblique_cam(mesh, k=1.0):
    lo, hi = bounds(mesh)
    c = [(lo[a] + hi[a]) / 2 for a in range(3)]
    span = max(hi[0] - lo[0], hi[2] - lo[2])
    return ((c[0] + 0.55 * span * k, hi[1] + 0.55 * span * k, c[2] + 0.75 * span * k), (c[0], lo[1], c[2]))

def label(im, text):
    d = ImageDraw.Draw(im); d.rectangle((0, 0, 8 + 6 * len(text), 14), fill=(0, 0, 0)); d.text((4, 2), text, fill=(255, 255, 255))
    return im

def overlay_points(im, mesh, pts, color, W, H):
    """Mark world points (x,z) on a --top render (same mapping as render.py top view, z mirrored)."""
    lo, hi = bounds(mesh)
    zlo, zhi = -hi[2], -lo[2]
    sc = min((W - 20) / (hi[0] - lo[0] + 1e-6), (H - 20) / (zhi - zlo + 1e-6))
    d = ImageDraw.Draw(im)
    for (x, z, tag) in pts:
        X = (x - lo[0]) * sc + 10; Y = (-z - zlo) * sc + 10
        d.ellipse((X - 4, Y - 4, X + 4, Y + 4), outline=color, width=2)
        if tag: d.text((X + 5, Y - 5), tag, fill=color)
    return im

if __name__ == '__main__':
    mp, outp = sys.argv[1], sys.argv[2]
    k = float(sys.argv[sys.argv.index('--k') + 1]) if '--k' in sys.argv else 1.0
    skip = set(sys.argv[sys.argv.index('--skip') + 1].split(',')) if '--skip' in sys.argv else set()
    mesh, man, tex = load(mp)
    if skip:   # drop whole instances (e.g. a roof dome that hides the top view)
        keep = []; i = 0
        for inst in mesh['instances']:
            if inst['name'] not in skip: keep += mesh['triangles'][i:i + inst['triangles']]
            i += inst['triangles']
        mesh = dict(mesh, triangles=keep)
    render.render(mesh, man, tex, 800, 800, top=True).save(outp + '_top.png')
    render.render(mesh, man, tex, 960, 600, cam=oblique_cam(mesh, k), fov=55).save(outp + '_oblique.png')
