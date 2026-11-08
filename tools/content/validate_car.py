#!/opt/homebrew/bin/python3.13
"""Render an exported car (3 views) next to the emulator's car-select and
race frames from the same capture session.
usage: validate_car.py car_NN [select.png] [race.png]"""
import sys, os, json, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import render
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))


def main():
    name = sys.argv[1]
    res = os.path.join(ROOT, 'Rush2049-Mac', 'Resources', 'meshes')
    mesh = json.load(open(os.path.join(res, name + '_mesh.json')))
    man, tex = render.load_textures(os.path.join(res, name + '_textures.json'), res)
    views = []
    # car-local units 1/16 ft; nose +z. 3/4 front-left, side, rear-3/4
    for az, el in ((35, 18), (90, 8), (215, 22)):
        r = 260.0
        ex = r * math.cos(math.radians(el)) * math.sin(math.radians(az))
        ez = r * math.cos(math.radians(el)) * math.cos(math.radians(az))
        ey = r * math.sin(math.radians(el)) + 20
        views.append(render.render(mesh, man, tex, 320, 240, cam=((ex, ey, ez), (0, 18, 0)), fov=45,
                                   bg=(30, 30, 50)))
    out = Image.new('RGB', (960, 480 if len(sys.argv) > 2 else 240), (0, 0, 0))
    for i, v in enumerate(views):
        out.paste(v, (i * 320, 0))
    x = 0
    for p in sys.argv[2:4]:
        if p and os.path.exists(p):
            im = Image.open(p).convert('RGB').resize((320, 240))
            out.paste(im, (x, 240))
            x += 320
    adir = os.path.join(ROOT, 'assets', 'cars', name, 'validation')
    os.makedirs(adir, exist_ok=True)
    out.save(os.path.join(adir, 'render_vs_emulator.png'))
    print('ok', name)


if __name__ == '__main__':
    main()
