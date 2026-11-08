#!/opt/homebrew/bin/python3.13
"""Per-object render-vs-emulator check (docs/062 sec. 5). Run via test.sh.

Re-renders every dumped frame that has a same-moment emulator screenshot from
its own display list (framerender.py), once with the docs/062 TMEM texture
model and once with the legacy model (tile 0 of the last texture program),
and compares crops of each drawn object instance -- here specifically the
pixels drawn by tile-2 (tread) triangles of every wheel instance.
Pass criteria (per frame with tread pixels):
  * the replay lines up with the screenshot: whole-frame crop MAE <= 30;
  * every wheel with >= 100 tread pixels: TMEM MAE <= 15 and <= legacy MAE;
  * tread-pixel-weighted MAE: TMEM <= 12 and legacy >= 2 x TMEM;
  * negative control: the legacy render FAILS the weighted criterion.
Mip chain (docs/062 sec. 5): every frame is also rendered sampling the
G_TEXTURE level chain vs the base tile only; over the pixels the RDP samples
at LOD >= 1 the mip render must be at least as close to the screenshot as the
base-only render (pixel-weighted over all frames), and >= 100k such pixels
must exist (a pipeline that drops the mips has none). The emulator's Rice
plugin builds its own host mipmaps from the base texture, so this is a weak
signal; the Rice texture dumps of LOD tiles (test_content.py) are the strong one.
SKIPs (exit 0) when the screenshots (dumps/content/shots, fallback /tmp) are absent. Writes nothing into the repo (output in a temp dir).
"""
import json, os, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import validate_frames

FAIL, NPASS = [], [0]


def check(c, m):
    (NPASS.__setitem__(0, NPASS[0] + 1) if c else FAIL.append(m))
    print('PASS' if c else 'FAIL', m)


def main():
    pairs = validate_frames.pairs()
    if not pairs:
        print('SKIP: no dump/screenshot pairs (emulator screenshots not present)')
        return 0
    with tempfile.TemporaryDirectory() as td:
        r = subprocess.run([sys.executable, os.path.join(HERE, 'validate_frames.py'), '--out', td, '-j', '8'],
                           capture_output=True, text=True)
        if r.returncode:
            print(r.stdout[-2000:], r.stderr[-2000:])
            check(False, 'validate_frames.py ran')
            return 1
        res = json.load(open(os.path.join(td, 'frame_validation.json')))
    with_tread = 0
    for n, v in sorted(res.items()):
        check(v['frame_mae'] <= 30, '%s: frame replay lines up with the emulator screenshot (crop MAE %.1f <= 30)'
              % (n, v['frame_mae']))
        wheels = {k: o for k, o in v['objects'].items() if o.get('tile2_px')}
        if not wheels:
            continue
        with_tread += 1
        big = {k: o for k, o in wheels.items() if o['tile2_px'] >= 100}
        bad = [(k.split('#')[1], o['tile2_mae'], o['legacy_tile2_mae']) for k, o in big.items()
               if not (o['tile2_mae'] <= 15 and o['tile2_mae'] <= o['legacy_tile2_mae'])]
        check(not bad, '%s: %d wheels with >= 100 tread px: TMEM tread MAE <= 15 and <= legacy %s'
              % (n, len(big), bad))
        px = sum(o['tile2_px'] for o in wheels.values())
        tm = sum(o['tile2_px'] * o['tile2_mae'] for o in wheels.values()) / px
        lg = sum(o['tile2_px'] * o['legacy_tile2_mae'] for o in wheels.values()) / px
        check(tm <= 12 and lg >= 2 * tm, "%s: tread pixels (%d over %d wheels): TMEM MAE %.1f <= 12, legacy %.1f >= 2x"
              % (n, px, len(wheels), tm, lg))
        check(lg > 12, "%s: negative control -- the legacy (hubcap-on-tread) render fails the criterion (MAE %.1f > 12)"
              % (n, lg))
    check(with_tread >= 20, '%d frames show wheel treads (13 car grids + venues with the player car in view)' % with_tread)
    mp = [v['mip'] for v in res.values() if v.get('mip', {}).get('mip_px')]
    px = sum(m['mip_px'] for m in mp)
    wm = sum(m['mip_px'] * m['mae_mip'] for m in mp) / px if px else 0
    wb = sum(m['mip_px'] * m['mae_base'] for m in mp) / px if px else 0
    check(px >= 100000, 'mip levels sampled: %d px at LOD >= 1 over %d frames' % (px, len(mp)))
    check(px and wm <= wb, 'mip chain vs emulator: MAE %.2f (mips) <= %.2f (base tile only) over LOD>=1 pixels'
          % (wm, wb))
    print('\n%d passed, %d failed' % (NPASS[0], len(FAIL)))
    return 1 if FAIL else 0


if __name__ == '__main__':
    sys.exit(main())
