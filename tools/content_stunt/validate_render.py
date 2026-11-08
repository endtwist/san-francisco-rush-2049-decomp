#!/opt/homebrew/bin/python3.13
"""Render an exported arena with the GAME'S OWN camera and pixel-diff it
against the emulator screenshot of the SAME frame (docs/053).

capture.py writes <name>_<tag>.png and <name>_<tag>.bin from one frame
callback. gamecam.world_to_clip reads the projection/modelview matrices the
frame DL in that dump uses and turns them into one world->clip matrix; the
exported app mesh (Resources/<name>_mesh.json + .rgba textures) is rendered
with it. Both frame-DL buffers are tried (the screenshot shows the one the
RDP finished, the other may be one frame ahead); the better one is reported.

Metric (over pixels the render covers, minus the HUD/player-car mask
`MASK` below, which the static mesh does not contain):
  mae   mean |emu - render| over RGB, 0..255
  p32   fraction of pixels whose max channel diff <= 32
  ncc   normalized cross-correlation of the gray-level gradient magnitude
        (structure/edge alignment; 1 = identical edges)
Controls computed the same way, which the real render must beat:
  shift  the render displaced 16 px right   (alignment sensitivity)
  other  the mesh rendered with ANOTHER arena's camera (wrong viewpoint)
  yaw2   the game camera turned 2 degrees about the vertical through its eye
Alignment scan: mae of the render shifted by (dx, dy) in -12..12 px (step 2)
against the emulator frame; `scan_argmin` must be within 2 px of (0, 0).
Textures are sampled bilinearly here (the emulator's glide plugin filters);
glb_compare.py keeps nearest sampling.
Writes assets/tracks/<name>/validation/{emulator.png, render_gamecam.png,
emulator_vs_render.png (emu | render | |diff|x2), render_top.png,
camera.json, pixel_diff.json}.

usage: validate_render.py <name> [--tag t08] [--dumps DIR] [--shots DIR] [--other NAME]
"""
import sys, os, json
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'lib'))
import numpy as np
from PIL import Image
from rdram import RDRAM
import render, locate, gamecam

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
_SSHOTS = next(p for p in (os.path.join(ROOT, 'dumps', 'content', 'shots', 'stunt'), '/tmp/m64-stunt/shots') if os.path.isdir(p) or p.startswith('/tmp'))
RES = os.path.join(ROOT, 'Rush2049-Mac', 'Resources', 'meshes')   # single resources folder
IDS = {'stunt1': 'STUNT1', 'stunt2': 'STUNT2', 'stunt3': 'STUNT3', 'stunt4': 'STUNT4', 'obstacle1': 'OBSTACLE1'}
# HUD + player car regions in the 640x480 emulator frame (stunt HUD: speed /
# coin counters top-left, timer top-right, trick box bottom; obstacle HUD:
# left gauge, right lap/map/timer column). Excluded from every metric.
MASK = {
    'stunt': [(0, 0, 640, 110), (210, 250, 430, 400), (260, 410, 380, 480)],
    'obstacle': [(0, 0, 640, 80), (0, 0, 110, 480), (510, 0, 640, 480), (220, 260, 420, 420)],
}


def camera(name, dump):
    ram = RDRAM(dump)
    ob, obn, ib, _ = locate.find_track(ram, IDS[name])
    obhd = locate.read_obhd(ram, ob, obn)
    insts = locate.read_instances(ram, ib, set(obhd))
    out = []
    for root in gamecam.find_frame_roots(ram):
        M, info = gamecam.world_to_clip(ram, insts, obhd, root)
        out.append((M, info))
    if not out:
        raise SystemExit('%s: no frame-DL root in %s' % (name, dump))
    return out


def metrics(emu, img, cover):
    m = cover.copy()
    e = emu.astype(np.float32)
    r = img.astype(np.float32)
    d = np.abs(e - r)
    if m.sum() < 1000:
        return {'pixels': int(m.sum()), 'mae': 255.0, 'p32': 0.0, 'ncc': 0.0}
    def grad(a):
        g = a.mean(2)
        gx = np.zeros_like(g); gy = np.zeros_like(g)
        gx[:, 1:-1] = g[:, 2:] - g[:, :-2]
        gy[1:-1, :] = g[2:, :] - g[:-2, :]
        return np.hypot(gx, gy)
    ge, gr = grad(e)[m], grad(r)[m]
    ge = ge - ge.mean(); gr = gr - gr.mean()
    ncc = float((ge * gr).sum() / (np.sqrt((ge ** 2).sum() * (gr ** 2).sum()) + 1e-9))
    return {'pixels': int(m.sum()), 'mae': float(d[m].mean()),
            'p32': float((d.max(2)[m] <= 32).mean()), 'ncc': ncc}


def make_mask(name, H=480, W=640):
    mask = np.ones((H, W), bool)
    for x0, y0, x1, y1 in MASK['obstacle' if name.startswith('obstacle') else 'stunt']:
        mask[y0:y1, x0:x1] = False
    return mask


BG = (255, 0, 255)


def cover_of(img, mask):
    return mask & ~np.all(img == np.array(BG, np.uint8), axis=2)


def controls(emu, img, cover, mask):
    """-> (shift-16 control metrics, alignment-scan argmin (dx, dy), scan)"""
    sh = img.copy()
    sh[:, 16:] = img[:, :-16]
    ctrl_shift = metrics(emu, sh, cover)
    scan = {}
    for dy in range(-12, 13, 2):
        for dx in range(-12, 13, 2):
            sh2 = np.roll(np.roll(img, dy, 0), dx, 1)
            cv2 = np.roll(np.roll(cover, dy, 0), dx, 1) & mask
            e = np.abs(emu.astype(np.float32) - sh2.astype(np.float32))[cv2]
            scan[(dx, dy)] = float(e.mean())
    am = min(scan, key=scan.get)
    return ctrl_shift, am, scan


def yawed(M, deg=2.0):
    """The same camera turned by `deg` about the world vertical axis through
    its eye (eye = the world point with clip x = y = w = 0)."""
    M = np.asarray(M)
    A = M[:3][:, [0, 1, 3]].T
    eye = np.linalg.solve(A, -M[3, [0, 1, 3]])
    c, s_ = np.cos(np.radians(deg)), np.sin(np.radians(deg))
    T1, R, T2 = np.eye(4), np.eye(4), np.eye(4)
    T1[3, :3] = -eye
    R[0, 0], R[0, 2], R[2, 0], R[2, 2] = c, s_, -s_, c
    T2[3, :3] = eye
    return T1 @ R @ T2 @ M


def main():
    a = sys.argv
    name = a[1]
    tag = a[a.index('--tag') + 1] if '--tag' in a else 't08'
    dumps = a[a.index('--dumps') + 1] if '--dumps' in a else os.path.join(ROOT, 'dumps', 'm64-stunt')
    shots = a[a.index('--shots') + 1] if '--shots' in a else _SSHOTS
    other = a[a.index('--other') + 1] if '--other' in a else ('stunt2' if name != 'stunt2' else 'stunt1')
    dump = os.path.join(dumps, '%s_%s.bin' % (name, tag))
    shot = os.path.join(shots, '%s_%s.png' % (name, tag))
    mesh = json.load(open(os.path.join(RES, name + '_mesh.json')))
    man, tex = render.load_textures(os.path.join(RES, name + '_textures.json'), RES)
    emu = np.asarray(Image.open(shot).convert('RGB'))
    H, W = emu.shape[:2]
    mask = make_mask(name, H, W)
    cams = camera(name, dump)
    results = []
    best = None
    for M, info in cams:
        img = np.asarray(render.render(mesh, man, tex, W, H, clip=M, bg=BG, bilinear=True))
        cover = cover_of(img, mask)
        res = metrics(emu, img, cover)
        res.update(info)
        results.append(res)
        if best is None or res['mae'] < best[0]['mae']:
            best = (res, img, cover, M)
    res, img, cover, M = best
    ctrl_shift, am, scan = controls(emu, img, cover, mask)
    yimg = np.asarray(render.render(mesh, man, tex, W, H, clip=yawed(M), bg=BG, bilinear=True))
    ctrl_yaw = metrics(emu, yimg, cover_of(yimg, mask))
    oname = other
    odump = os.path.join(dumps, '%s_%s.bin' % (oname, tag))
    oM, oinfo = camera(oname, odump)[0]
    oimg = np.asarray(render.render(mesh, man, tex, W, H, clip=oM, bg=BG, bilinear=True))
    ocover = cover_of(oimg, mask)
    ctrl_other = metrics(emu, oimg, ocover)
    ctrl_other['camera_from'] = oname
    vdir = os.path.join(ROOT, 'assets', 'tracks', name, 'validation')
    os.makedirs(vdir, exist_ok=True)
    Image.fromarray(emu).save(os.path.join(vdir, 'emulator.png'))
    Image.fromarray(img).save(os.path.join(vdir, 'render_gamecam.png'))
    diff = (np.abs(emu.astype(np.int16) - img.astype(np.int16)) * 2).clip(0, 255).astype(np.uint8)
    diff[~cover] = (diff[~cover] // 4)
    strip = np.concatenate([emu, img, diff], axis=1)
    Image.fromarray(strip).save(os.path.join(vdir, 'emulator_vs_render.png'))
    top = render.render(mesh, man, tex, 480, 480, top=True)
    top.save(os.path.join(vdir, 'render_top.png'))
    json.dump({'dump': dump, 'shot': shot, 'world_to_clip_row_vector': M.tolist(),
               'other_camera': oname, 'other_world_to_clip_row_vector': oM.tolist(),
               'note': 'game projection.modelview from the frame DL (gamecam.py). The frame DL viewport '
                       '(G_MOVEMEM before the projection load) is 320x220 centred at (160,110); the VI shows '
                       'it full-height, so NDC maps to the whole 640x480 frame.'},
              open(os.path.join(vdir, 'camera.json'), 'w'), indent=1)
    out = {'name': name, 'tag': tag, 'mask': MASK['obstacle' if name.startswith('obstacle') else 'stunt'],
           'best': res, 'scan_argmin': list(am), 'scan_mae_at_argmin': scan[am],
           'scan_mae_at_0': scan[(0, 0)], 'per_root': results, 'control_shift16': ctrl_shift, 'control_yaw2deg': ctrl_yaw, 'control_other_camera': ctrl_other}
    json.dump(out, open(os.path.join(vdir, 'pixel_diff.json'), 'w'), indent=1)
    print('%-10s argmin %s mae %.1f p32 %.3f ncc %.3f px %d | shift16 mae %.1f ncc %.3f | yaw2 mae %.1f ncc %.3f | other-cam mae %.1f ncc %.3f'
          % (name, am, res['mae'], res['p32'], res['ncc'], res['pixels'], ctrl_shift['mae'], ctrl_shift['ncc'],
             ctrl_yaw['mae'], ctrl_yaw['ncc'], ctrl_other['mae'], ctrl_other['ncc']))


if __name__ == '__main__':
    main()
