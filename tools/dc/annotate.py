#!/opt/homebrew/bin/python3.13
"""Top-down render of an exported arena with its gameplay data drawn on top:
collision polygons from DMnROAD (green = drivable type 0, red = wall types 5/6/15,
yellow = other), AI start nodes + links from DMnPATH (cyan), weapon pickups from
DMnWORLDS (magenta, labelled).  usage: annotate.py <build> <DMn> <out_name>"""
import sys, os, json
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, 'tools', 'content'))
import render, preview, road, dcpath, dcworlds
from export_arena import load
from PIL import Image, ImageDraw

def main(build, lvl, out):
    od = os.path.join(ROOT, 'assets', 'dc_cut', out)
    mesh, man, tex = preview.load(os.path.join(od, 'meshes', out + '_mesh.json'))
    r = road.parse(load(build, lvl + 'ROAD')); polys = road.world_polys(r)
    path = dcpath.parse(load(build, lvl + 'PATH'))
    w = dcworlds.parse(load(build, lvl + 'WORLDS'))
    # common frame = union of mesh, collision, path, pickups
    P = [p for t in mesh['triangles'] for p in t['p']] + [p for pl in polys for p in pl['pts']] + \
        [n['pos'] for n in path['nodes']] + [list(o['pos']) for o in w['objects']]
    lo = [min(p[a] for p in P) for a in range(3)]; hi = [max(p[a] for p in P) for a in range(3)]
    W = H = 900
    frame = dict(mesh, triangles=mesh['triangles'] + [dict(p=[lo, lo, lo], c=[[0]*4]*3, uv=[[0, 0]]*3, tex='SHADE'),
                                                       dict(p=[hi, hi, hi], c=[[0]*4]*3, uv=[[0, 0]]*3, tex='SHADE')])
    im = render.render(frame, man, tex, W, H, top=True).convert('RGB')
    im = Image.blend(im, Image.new('RGB', im.size, (0, 0, 0)), 0.35)
    zlo, zhi = -hi[2], -lo[2]
    sc = min((W - 20) / (hi[0] - lo[0] + 1e-6), (H - 20) / (zhi - zlo + 1e-6))
    XY = lambda p: ((p[0] - lo[0]) * sc + 10, (-p[2] - zlo) * sc + 10)
    d = ImageDraw.Draw(im)
    for pl in polys:
        col = (60, 230, 60) if pl['type'] == 0 else (240, 60, 60) if pl['type'] in (5, 6, 15) else (240, 220, 40)
        pts = [XY(p) for p in pl['pts']]
        d.line(pts + [pts[0]], fill=col, width=1)
    for i, n in enumerate(path['nodes']):
        x, y = XY(n['pos'])
        d.ellipse((x - 3, y - 3, x + 3, y + 3), fill=(0, 230, 255))
        d.text((x + 4, y - 4), 'S%d' % i, fill=(0, 230, 255))
        dx, dz = n['dir'][0], n['dir'][2]; d.line((x, y, x + 14 * dx, y - 14 * dz), fill=(0, 230, 255), width=2)
    for o in w['objects']:
        if not o['name'].startswith('WEPICON'): continue
        x, y = XY(o['pos'])
        d.rectangle((x - 4, y - 4, x + 4, y + 4), outline=(255, 60, 255), width=2)
        d.text((x + 5, y + 2), o['name'][8:], fill=(255, 120, 255))
    d.rectangle((0, 0, 560, 30), fill=(0, 0, 0))
    d.text((4, 2), '%s %s: mesh + ROAD (green drivable / red wall) + PATH start nodes+heading (cyan) + pickups (magenta)' % (build, lvl), fill=(255, 255, 255))
    d.text((4, 16), '%d tris, %d collision polys, %d start nodes, %d pickups' % (len(mesh['triangles']), len(polys), len(path['nodes']),
            sum(o['name'].startswith('WEPICON') for o in w['objects'])), fill=(255, 255, 255))
    p = os.path.join(od, 'previews', out + '_gameplay_top.png'); im.save(p); print(p)

if __name__ == '__main__':
    main(*sys.argv[1:4])
