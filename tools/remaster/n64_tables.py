#!/usr/bin/env python3
"""The N64 side of the remaster pack, made on your machine from the game data ./extract.sh wrote from your own ROM.

  n64_tables.py --resources RES --out DIR [--jobs N] [--only NAME[,NAME]] [--keep-dumps]

The texture matcher (texpack/texpack.py) and the car paint maps (car_paint.py) compare the arcade and Dreamcast art with the
N64's: per venue the texture keys the renderer looks up and their texels, the animated (flipbook) keys, and per car the N64 race
body's triangles. This builds them with the repository's own tools, from nothing but RES:

  1. dumps    the headless runner (tools/playable/run) plays the game from power-on with scripted pad presses into each
              venue (TRACK 1-6, BATTLE 1-8, STUNT 1-4, OBSTACLE 1) and into a TRACK 1 race with each of the 13 cars ("Unlock
              all" on, so no CHEATS codes are needed), and at a field of the race writes the console memory image the native
              state serializes to (--native-image --ram-dump-at: the N64 layout of every object, OBHD records included)
  2. tables   the content exporters (tools/content track_export.py, car_export.py, tools/content_stunt/export.py) read
              each image as they read an RDRAM dump, with their outputs sent to DIR:
                DIR/meshes/<venue>[_props|_sky]_{mesh,textures}.json, DIR/meshes/<venue>_aliases.json,
                DIR/meshes/car_NN_{mesh,textures,sheen}.json, DIR/textures/<KEY>.png
              (the key is the renderer's own texture key, references/display-lists-and-textures.md)

Everything written is derived from the ROM: DIR must be outside the repository (build_pack.sh puts it in the pack's work
folder). A venue or car whose tables exist is skipped; delete DIR (or --only) to make them again. About a minute per item.
"""
import argparse, json, os, subprocess, sys, time
from concurrent.futures import ProcessPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))

# name, quick-start venue index (gcb.c gcb_boot_quickstart: 0-5 TRACK 1-6, 6-13 BATTLE 1-8, 14-17 STUNT 1-4, 18 OBSTACLE 1), ROM id
VENUES = ([('track%d' % (i + 1), i, 'TRACK%d' % (i + 1)) for i in range(6)] +
          [('battle%d' % (i + 1), 6 + i, 'DM%d' % (i + 1)) for i in range(8)] +
          [('stunt%d' % (i + 1), 14 + i, 'STUNT%d' % (i + 1)) for i in range(4)] + [('obstacle1', 18, 'OBSTACLE1')])
CARS = [('car_%02d' % i, i) for i in range(13)]
DUMP_AFTER = 600       # fields after the last menu press: the race is loaded and drawn


# ------------------------------------------------------------------ 1. the menu presses (gcb.c sa_build, "Unlock all" on)

START, A, B, D_DOWN, D_RIGHT = 0x1000, 0x8000, 0x4000, 0x0400, 0x0100
CAR_ORDER_ALL = [2, 3, 0, 1, 5, 6, 7, 4, 8, 9, 10, 11, 12]   # D-rights to car k on the car select screen with every car available


def presses(venue, car):
    """[(field, buttons, pad)] that start `venue` with `car` from power-on (the app's developer quick start, gcb.c sa_build, with
    every venue and car available), and the field after the last press. BATTLE arenas: BATTLE mode, two players."""
    battle, stunt, obstacle = 6 <= venue <= 13, 14 <= venue <= 17, venue == 18
    out = []
    f = [300]

    def add(b, gap, pad=0, at=None):
        out.append((f[0] if at is None else at, b, pad))
        if at is None:
            f[0] += gap
    add(START, 60); add(START, 60)                       # -> main menu
    if battle:
        add(D_RIGHT, 0, at=f[0] - 20)                     # PLAYERS: 2 players
    add(A, 60)                                           # -> players screen
    if battle:
        add(A, 0, pad=1, at=f[0])
    add(A, 60)                                           # -> SELECT MODE
    downs, first = (4, 14) if stunt else (3, 6) if battle else (5, 18) if obstacle else (0, 0)
    for _ in range(downs):
        add(D_DOWN, 20)
    add(A, 60)                                           # -> SELECT TRACK
    for _ in range(venue - first):
        add(D_RIGHT, 30)
    f[0] += 30
    add(A, 100)                                          # -> car select
    for pad in ([1, 0] if battle else [0]):
        for _ in range(CAR_ORDER_ALL[car]):
            add(D_RIGHT, 40, pad=pad)
    f[0] += 20
    if battle:
        add(A, 20, pad=1)                                # player 2 confirms first
    add(A, 60)                                           # the race
    return sorted(out), f[0]


def script_text(venue, car):
    ps, last = presses(venue, car)
    lines = ['# n64_tables.py: venue %d, car %d (gcb.c quick start presses, Unlock all)' % (venue, car)]
    lines += ['%d %04X 0 0 6 %d' % (fl, b, pad) for fl, b, pad in ps]
    return '\n'.join(lines) + '\n', last


def runner(build_dir):
    env = dict(os.environ, GC_BUILD_DIR=build_dir)
    r = subprocess.run([os.path.join(ROOT, 'tools', 'playable', 'run'), '--build-only'], env=env, capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit('n64_tables: the runner did not build:\n' + r.stdout[-2000:] + r.stderr[-2000:])
    return r.stdout.strip().splitlines()[-1]


def dump(args_):
    """Play into one venue / car and write its memory image. -> (name, path or None, log tail)"""
    binary, res, out, name, venue, car = args_
    path = os.path.join(out, 'dumps', name + '.rdram')
    if os.path.exists(path):
        return name, path, 'cached'
    text, last = script_text(venue, car)
    sp = os.path.join(out, 'dumps', name + '.txt')
    with open(sp, 'w') as f:
        f.write(text)
    field = last + DUMP_AFTER
    cmd = [binary, '--resources', res, '--other', os.path.join(ROOT, 'tools', 'playable', 'other_lanes.txt'), '--script', sp,
           '--name', name, '--fields', str(field + 1), '--unlock-all', '--native-image',
           '--ram-dump-at', str(field), os.path.join(out, 'dumps', name)]
    r = subprocess.run(cmd, env=dict(os.environ, PP_STUB_QUIET='1'), capture_output=True, text=True, timeout=1800)
    summary = [l for l in r.stdout.splitlines() if l.startswith(('SUMMARY', 'DIED', 'TIMEOUT'))]
    scratch = os.path.join(out, 'dumps', name + '.scratch')
    if os.path.exists(scratch):
        os.remove(scratch)
    return name, path if os.path.exists(path) else None, (summary[-1] if summary else (r.stdout + r.stderr)[-400:])


# ------------------------------------------------------------------ 2. the exporters, writing to DIR

def _setup(out):
    """Send the content exporters' outputs to OUT (they write the repository's paths by default) and read the image as written:
    the runner's image is big-endian with no exception vector at 0x80000000, which rdram.py's byte-order probe looks for."""
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'content'))
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'content_stunt'))
    import paths, rdram
    rdram.looks_swapped = lambda data: False
    paths.RES_ROOT = out
    paths.MESHES = os.path.join(out, 'meshes')
    paths.TEXTURES = os.path.join(out, 'textures')
    import dlwalk, observe
    # The two-player BATTLE frame (split screen) multiplies a modelview before it loads one; the walker starts from none. Take the
    # missing matrix as the identity so the frame's object calls (props, sky, animated textures) are walked.
    mul = dlwalk.mul
    dlwalk.mul = lambda a, b: mul(a, b) if a is not None and b is not None else (a if b is None else b)

    def observations(name, track_id, primary, limit=24):
        """The render states and shared props of a venue, observed in the one image of it (the exporter's archive of
        driven-race dumps is not used)."""
        return observe.observations([primary], skip_first=True, track_id=track_id) + ([primary],)
    observe.cached_observations = observations
    import track_export, car_export
    track_export.RES = car_export.RES = paths.MESHES
    track_export.ASSETS = os.path.join(out, 'assets', 'tracks')
    car_export.ASSETS = os.path.join(out, 'assets', 'cars')


def export(job):
    out, kind, name, dump_path, ident = job
    _setup(out)
    t0 = time.time()
    try:
        if kind == 'car':
            import car_export
            mesh, man, rep = car_export.export(dump_path, ident, None, app=True)
        elif name.startswith(('track', 'battle')):
            import track_export
            mesh, man, rep = track_export.export(dump_path, ident, name, None, app=True)
        else:
            import importlib.util
            spec = importlib.util.spec_from_file_location('stunt_export', os.path.join(ROOT, 'tools', 'content_stunt', 'export.py'))
            se = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(se)
            mesh, man, rep = se.export(dump_path, ident, name, None, assets=os.path.join(out, 'assets', 'tracks'), app=True)
    except Exception as e:  # one venue failing leaves the others usable; texpack skips a venue without tables
        return name, 'FAILED: %s: %s' % (type(e).__name__, e)
    return name, '%d triangles, %d textures (%.0f s)' % (len(mesh['triangles']), len(man), time.time() - t0)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--resources', default=os.environ.get('RUSH_RESOURCES') or os.path.join(ROOT, 'Rush2049-Mac', 'Resources'),
                    help='the resources folder ./extract.sh wrote (default Rush2049-Mac/Resources)')
    ap.add_argument('--out', required=True, help='where the tables go (outside the repository)')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--only', help='comma-separated venue / car names (track1, car_02, ...)')
    ap.add_argument('--keep-dumps', action='store_true', help='keep the memory images (8 MB each) in OUT/dumps')
    a = ap.parse_args()
    out = os.path.abspath(a.out)
    if (out + os.sep).startswith(ROOT + os.sep):
        sys.exit('n64_tables: --out %s is inside the repository; these tables come from the ROM and must not be committed' % out)
    if not os.path.exists(os.path.join(a.resources, 'data', 'MANIFEST.txt')):
        sys.exit('n64_tables: no game data in %s: run ./extract.sh with your ROM first' % a.resources)
    for d in ('dumps', 'meshes', 'textures'):
        os.makedirs(os.path.join(out, d), exist_ok=True)
    only = set(a.only.split(',')) if a.only else None
    items = [(n, v, rid, None) for n, v, rid in VENUES] + [(n, 0, None, c) for n, c in CARS]
    items = [it for it in items if (only is None or it[0] in only) and
             not os.path.exists(os.path.join(out, 'meshes', it[0] + '_textures.json'))]
    if not items:
        print('[n64] tables up to date in %s' % out)
        return
    binary = runner(os.path.join(out, 'runner-build'))
    print('[n64] %d venues / cars: memory images (runner %s)' % (len(items), binary), flush=True)
    jobs = [(binary, os.path.abspath(a.resources), out, n, v, c if c is not None else 2) for n, v, rid, c in items]
    dumps = {}
    with ProcessPoolExecutor(max(1, a.jobs)) as ex:
        for name, path, log in ex.map(dump, jobs):
            print('[n64]   %-10s %s' % (name, log), flush=True)
            if path:
                dumps[name] = path
    exports = [(out, 'car' if c is not None else 'venue', n, dumps[n], c if c is not None else rid)
               for n, v, rid, c in items if n in dumps]
    print('[n64] tables -> %s' % out, flush=True)
    failed = 0
    with ProcessPoolExecutor(max(1, a.jobs)) as ex:
        for name, msg in ex.map(export, exports):
            print('[n64]   %-10s %s' % (name, msg), flush=True)
            failed += msg.startswith('FAILED')
    if not a.keep_dumps:
        for p in dumps.values():
            os.remove(p)
    missing = [n for n, _, _, _ in items if n not in dumps]
    if missing or failed:
        print('[n64] %d without a memory image (%s), %d exports failed: the pack leaves those venues / cars out' %
              (len(missing), ','.join(missing), failed))


if __name__ == '__main__':
    main()
