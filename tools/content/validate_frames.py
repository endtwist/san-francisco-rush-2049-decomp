#!/opt/homebrew/bin/python3.13
"""Per-object render-vs-emulator validation for every dump that has a
screenshot of the same moment.

For each pair it re-renders the frame from the dump's own display list twice
(framerender.py): with the references/display-lists-and-textures.md TMEM texture model and with the legacy
model (tile 0 of the last texture program -- the old wheel bug), crops every
drawn object instance, and writes
  tools/content/fixtures/frame_validation.json   per-instance crop MAE (tmem, legacy), pixels, tiles
  assets/{cars,tracks}/<name>/validation/frame_vs_emulator_062.png
        ours | emulator | legacy  + zoomed crops of the largest tread (tile 2) instances
usage: validate_frames.py [--out DIR (both outputs there instead)] [-j N] [name ...]
Pairs: dumps/m64-content/car_NN_race.bin + car_NN_race_a.png (pre-GO grid,
shot then dump), <venue>_race.bin + <venue>_race_a.png (t = 8 s), stunt
<name>_t08.bin + <name>_t08.png (same frame, references/tracks-and-roads.md).
"""
import json, os, sys
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE)
import framerender

from paths import SHOTS, SSHOTS   # dumps/content/shots/{content,stunt} (paths.py)
D = os.path.join(ROOT, 'dumps', 'm64-content')
SD = os.path.join(ROOT, 'dumps', 'm64-stunt')


def pairs():
    out = [('car_%02d' % i, os.path.join(D, 'car_%02d_race.bin' % i), os.path.join(SHOTS, 'car_%02d_race_a.png' % i))
           for i in range(13)]
    out += [(n, os.path.join(D, n + '_race.bin'), os.path.join(SHOTS, n + '_race_a.png'))
            for n in ['track2', 'track3', 'track5', 'track6'] + ['battle%d' % i for i in range(1, 9)]]
    out += [(n, os.path.join(SD, n + '_t08.bin'), os.path.join(SSHOTS, n + '_t08.png'))
            for n in ('stunt1', 'stunt2', 'stunt3', 'stunt4', 'obstacle1')]
    return [p for p in out if os.path.exists(p[1]) and os.path.exists(p[2])]


def one(args):
    name, dump, shot, outdir = args
    res = {}
    imgs = {}
    ref = None
    for legacy in (False, True):
        # legacy renders the SAME frame DL and is also scored on the tmem render's tread pixels
        r, img, sh, ref2 = framerender.frame_eval(dump, shot, None, legacy, mask_from=ref)
        ref = ref or ref2
        res['legacy' if legacy else 'tmem'] = r
        imgs[legacy] = np.clip(img * 255, 0, 255).astype(np.uint8)
    objs = {}
    for k, a in res['tmem']['objects'].items():
        b = res['legacy']['objects'].get(k)
        objs[k] = {'px': a['px'], 'tiles': a['tiles'], 'bbox': a['bbox'], 'mae': a['mae'],
                   'legacy_mae': b['mae'] if b else None,
                   'tile2_px': a.get('tile2_px', 0), 'tile2_mae': a.get('tile2_mae'),
                   'legacy_tile2_mae': b.get('tile2_mae_at') if b else None}
    out = {'dump': os.path.relpath(dump, ROOT), 'shot': os.path.relpath(shot, ROOT), 'frame_start': res['tmem']['frame_start'],
           'frame_mae': res['tmem']['frame_mae'], 'legacy_frame_mae': res['legacy']['frame_mae'], 'objects': objs,
           'mip': framerender.mip_eval(dump, shot)}
    # montage: ours | emulator | legacy, then the 4 largest tile-2 (tread) instances zoomed x4
    W, H = 640, 480
    shot_img = Image.open(shot).convert('RGB').resize((W, H))
    m = Image.new('RGB', (W * 3, H + 160), (0, 0, 0))
    m.paste(Image.fromarray(imgs[False]), (0, 0))
    m.paste(shot_img, (W, 0))
    m.paste(Image.fromarray(imgs[True]), (2 * W, 0))
    tread = sorted([(v['px'], k) for k, v in objs.items() if 2 in v['tiles']], reverse=True)[:4]
    x = 0
    for px, k in tread:
        b = objs[k]['bbox']
        box = (max(b[0] - 4, 0), max(b[1] - 4, 0), min(b[2] + 5, W), min(b[3] + 5, H))
        cw, ch = box[2] - box[0], box[3] - box[1]
        s = max(1, min(4, 150 // max(cw, ch, 1)))
        for src in (Image.fromarray(imgs[False]), shot_img, Image.fromarray(imgs[True])):
            c = src.crop(box).resize((cw * s, ch * s), Image.NEAREST)
            if x + c.size[0] <= 3 * W:
                m.paste(c, (x, H + 4))
            x += c.size[0] + 2
        x += 10
    vdir = outdir or os.path.join(ROOT, 'assets', 'cars' if name.startswith('car_') else 'tracks', name, 'validation')
    os.makedirs(vdir, exist_ok=True)
    m.save(os.path.join(vdir, ('%s_frame.png' % name) if outdir else 'frame_vs_emulator_062.png'))
    return name, out


def main():
    a = sys.argv[1:]
    outdir = a[a.index('--out') + 1] if '--out' in a else None
    nj = int(a[a.index('-j') + 1]) if '-j' in a else 6
    names = [x for x in a if not x.startswith('-') and x not in (outdir, str(nj))]
    jobs = [p + (outdir,) for p in pairs() if not names or p[0] in names]
    if outdir:
        os.makedirs(outdir, exist_ok=True)
    path = os.path.join(outdir or os.path.join(HERE, 'fixtures'), 'frame_validation.json')
    allres = json.load(open(path)) if names and os.path.exists(path) else {}
    with ProcessPoolExecutor(nj) as ex:
        for name, r in ex.map(one, jobs):
            allres[name] = r
            wh = {k.split('#')[1]: (v['tile2_px'], v['tile2_mae'], v['legacy_tile2_mae']) for k, v in r['objects'].items()
                  if v.get('tile2_px')}
            print(name, 'frame', r['frame_mae'], 'legacy', r['legacy_frame_mae'],
                  'tread pixels per wheel (px, tmem, legacy):', wh)
    json.dump(allres, open(path, 'w'), indent=1, sort_keys=True)


if __name__ == '__main__':
    main()
