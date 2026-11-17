#!/opt/homebrew/bin/python3.13
"""Render an exported track from the player's position in its own RDRAM dump
and place it beside the emulator screenshot taken in the same session.

Camera: player car struct 0x8014A250 (+0x22C position ft, references/car-physics.md; +0x2EC
orientation matrix M[9], game/physics/car_physics.h). Heading = row 2 of M
(= world image of local +z, the nose): checked against velLocal/velWorld in
the track2 dump (velLocal (0,0,33.5) -> velWorld (-33.5,0,0) = 33.5*M[6..8]).
Velocity is NOT a heading (track5's car was rolling backwards). The chase-cam
offset (24 ft back, 10 ft up, references/car-physics.md) is the APP's camera, not the game's
(the game camera is not decoded yet) -- so the comparison is scene content
and texturing at the same place, not a pixel diff.

usage: validate_render.py <name> <dump> <shot.png> [--back 24 --up 10 --fov 60]
"""
import sys, os, json, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdram import RDRAM
import render
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))


def main():
    a = sys.argv
    name, dump, shot = a[1], a[2], a[3]
    back = float(a[a.index('--back') + 1]) if '--back' in a else 24.0
    up = float(a[a.index('--up') + 1]) if '--up' in a else 10.0
    fov = float(a[a.index('--fov') + 1]) if '--fov' in a else 60.0
    r = RDRAM(dump)
    b = 0x8014A250
    pos = [r.f32(b + 0x22C + 4 * i) for i in range(3)]
    vel = [r.f32(b + 0x220 + 4 * i) for i in range(3)]
    M = [r.f32(b + 0x2EC + 4 * i) for i in range(9)]
    h = math.hypot(M[6], M[8])
    if h < 1e-3:
        raise SystemExit('car orientation matrix degenerate')
    fx, fz = M[6] / h, M[8] / h
    eye = (pos[0] - fx * back, pos[1] + up, pos[2] - fz * back)
    tgt = (pos[0] + fx * 60, pos[1] + 4, pos[2] + fz * 60)
    adir = os.path.join(ROOT, 'assets', 'tracks', name)
    mesh = json.load(open(os.path.join(ROOT, 'tools', 'content', 'meshes', name + '_mesh.json')))
    man, tex = render.load_textures(os.path.join(ROOT, 'tools', 'content', 'meshes', name + '_textures.json'), None)
    im = render.render(mesh, man, tex, 640, 480, cam=(eye, tgt), fov=fov)
    top = render.render(mesh, man, tex, 480, 480, top=True)
    os.makedirs(os.path.join(adir, 'validation'), exist_ok=True)
    im.save(os.path.join(adir, 'validation', 'render_player_view.png'))
    top.save(os.path.join(adir, 'validation', 'render_top.png'))
    emu = Image.open(shot).convert('RGB')
    m = Image.new('RGB', (1280, 480))
    m.paste(emu, (0, 0))
    m.paste(im, (640, 0))
    m.save(os.path.join(adir, 'validation', 'emulator_vs_render.png'))
    emu.save(os.path.join(adir, 'validation', 'emulator.png'))
    json.dump({'dump': dump, 'shot': shot, 'car_pos': pos, 'car_vel': vel, 'car_M': M, 'eye': eye, 'target': tgt,
               'fov': fov, 'note': 'app chase-cam approximation; game camera not decoded'},
              open(os.path.join(adir, 'validation', 'camera.json'), 'w'), indent=1)
    print('ok', name, pos)


if __name__ == '__main__':
    main()
