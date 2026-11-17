#!/usr/bin/env python3
"""Frame-DL observations shared by the venue/car exporters.

A venue object stream rarely sets its own render mode: the game's draw driver
sets othermode/combiner before the call (e.g. TRACK1L54132, coins, smoke and
flames are drawn G_RM_AA_ZB_XLU_SURF from the frame DL; their streams do not
say so). The only ground truth for that inherited state is the frame display
list left in RDRAM. This module replays the frame DLs of every archived dump
of a venue and records, per object name, the state each call inherited.

  venue_dumps(track_id)      archived race dumps of that venue (dumps/), via
                             fixtures/dump_index.json (track byte 0x8014978C +
                             the venue's placement header resolving)
  observations(dumps)        {object name: [(render_state tuple, dump, lod)]}
  frame_calls(ram)           [(frame start, [call dict])] (car_extract.frame_draws)
  camera(ram, calls, insts)  the frame's camera matrix C with MV = W_instance . C
"""
import json, os
from rdram import RDRAM
import car_extract, locate, paths

HERE = os.path.dirname(os.path.abspath(__file__))
INDEX = os.path.join(HERE, 'fixtures', 'dump_index.json')
DIRS = (paths.D, paths.SD, paths.CTL, paths.DRIVE)


def _scan():
    idx = {}
    for d in DIRS:
        if not os.path.isdir(d):
            continue
        for f in sorted(os.listdir(d)):
            if not f.endswith('.bin'):
                continue
            p = os.path.join(d, f)
            if os.path.getsize(p) != 0x800000:
                continue
            try:
                ram = RDRAM(p)
            except ValueError:
                continue
            t = ram.u8(0x8014978C)
            idx[os.path.relpath(p, paths.ROOT)] = {'trk': t - 256 if t > 127 else t,
                                                   'size': os.path.getsize(p)}
    return idx


def dump_index(refresh=False):
    if not refresh and os.path.exists(INDEX):
        idx = json.load(open(INDEX))
        have = {os.path.relpath(os.path.join(d, f), paths.ROOT) for d in DIRS if os.path.isdir(d)
                for f in os.listdir(d) if f.endswith('.bin') and os.path.getsize(os.path.join(d, f)) == 0x800000}
        if have == set(idx):               # same archived dumps: index still valid
            return idx
    idx = _scan()
    json.dump(idx, open(INDEX, 'w'), indent=1, sort_keys=True)
    return idx


def find_dump(basename):
    """Path of an archived dump by its basename (observations record basenames)."""
    for rel in dump_index():
        if os.path.basename(rel) == basename:
            return os.path.join(paths.ROOT, rel)
    return None


def venue_dumps(track_id, primary=None, limit=8):
    """Archived dumps in which `track_id`'s placement table resolves and a frame
    DL draws (primary first). Same track byte as the primary dump."""
    idx = dump_index()
    out = []
    want = None
    if primary:
        want = RDRAM(primary).u8(0x8014978C)
        want = want - 256 if want > 127 else want
        out.append(primary)
    for rel, e in sorted(idx.items()):
        p = os.path.join(paths.ROOT, rel)
        if len(out) >= limit:
            break
        if primary and (os.path.abspath(p) == os.path.abspath(primary) or e['trk'] != want):
            continue
        try:
            locate.find_instance_header(RDRAM(p), track_id)
        except RuntimeError:
            continue
        out.append(p)
    return out


def frame_calls(ram, objs=None):
    if objs is None:
        objs, _ = car_extract.all_objects(ram)
    return [(s, dr) for s, r, dr in car_extract.frame_draws(ram, objs)]


def observations(dumps, skip_first=False, track_id=None):
    """-> (obs, props).
    obs   = {name: [(render_state, dump basename, lod), ...]} over every frame-DL
            call (deduplicated per name by render state);
    props = [[instance name, [x, y, z], dump basename, [object names], all rotation-equal]]:
            per placement record that is NOT in the venue catalog (shared props:
            coins, cones, flags, meters, weapon icons ...), the objects of the
            frame whose drawn transform (MV . C^-1, eye scale k removed) puts them
            within 0.5 ft of that record.
    track_id=None: props are not matched."""
    import math
    out, props = {}, []
    for i, p in enumerate(dumps):
        ram = RDRAM(p)
        fc = frame_calls(ram)
        if not (skip_first and i == 0):
            for start, dr in fc:
                for d in dr:
                    rs = d['state'].render_state()
                    lst = out.setdefault(d['name'], [])
                    if all(x[0] != rs for x in lst):
                        lst.append((rs, os.path.basename(p), d['lod']))
        if track_id is None:
            continue
        ob, obn, ib, _ = locate.find_track(ram, track_id)
        obhd = locate.read_obhd(ram, ob, obn)
        insts = locate.read_instances(ram, ib, set(obhd))
        byname = {}
        for ins in insts:
            byname.setdefault(ins['name'], []).append(ins)
        unpl = [ins for ins in insts if not ins['in_obhd']]
        for start, dr in fc[:1]:
            C, agree = camera(dr, byname)
            if C is None or agree < 3 or not unpl:
                continue
            iC = car_extract.inv4(C)
            at = {}
            for d in dr:
                if d['name'] in obhd or d['mv'] is None:
                    continue
                Wc = mul(d['mv'], iC)
                k = 16 * math.sqrt(sum(Wc[0][j] ** 2 for j in range(3)))
                if k < 1e-6:
                    continue
                pos = [Wc[3][j] / k for j in range(3)]
                best = min(unpl, key=lambda q: sum((q['position'][j] - pos[j]) ** 2 for j in range(3)))
                if math.sqrt(sum((best['position'][j] - pos[j]) ** 2 for j in range(3))) > 0.5:
                    continue
                W = inst_world(best)
                rot_eq = max(abs(Wc[r][c] / k - W[r][c]) * 16 for r in range(3) for c in range(3)) < 1e-3
                e = at.setdefault(best['entry'], [best['name'], [round(x, 2) for x in best['position']],
                                                  os.path.basename(p), [], True])
                if d['name'] not in e[3]:
                    e[3].append(d['name'])
                e[4] = e[4] and rot_eq
            props += [v[:3] + [sorted(v[3]), v[4]] for k, v in sorted(at.items())]
    return out, props


def inst_world(ins):
    """Row-vector 4x4 local->world of a placement record (track_mesh: w = m.(v/16) + pos)."""
    m, p = ins['matrix'], ins['position']
    return [[m[0][0] / 16, m[1][0] / 16, m[2][0] / 16, 0.0], [m[0][1] / 16, m[1][1] / 16, m[2][1] / 16, 0.0],
            [m[0][2] / 16, m[1][2] / 16, m[2][2] / 16, 0.0], [p[0], p[1], p[2], 1.0]]


def mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def camera(calls, insts_by_name, n=64):
    """C such that MV = W_instance . C for the venue objects of one frame: the
    consensus of the first calls whose object has exactly one placement.

    Far objects are drawn with the whole MV scaled toward the eye by a per-object
    k <= 1 (references/tracks-and-roads.md; e.g. Stunt 2: STUNT2L2 k = 0.852, STUNT2L21 k = 1), so each
    candidate is compared after removing its scale (row-0 norm of the linear
    part); the camera is the agreeing candidate with the largest scale (k = 1).
    -> (C, number of candidates that agree with it)."""
    import math
    cands = []
    for d in calls:
        lst = insts_by_name.get(d['name'])
        if not lst or len(lst) != 1 or d['mv'] is None:
            continue
        C = mul(car_extract.inv4(inst_world(lst[0])), d['mv'])
        s = math.sqrt(sum(C[0][j] ** 2 for j in range(3)))
        if s < 1e-9:
            continue
        cands.append((C, s))
        if len(cands) >= n:
            break
    if not cands:
        return None, 0

    def close(a, b):
        (A, sa), (B, sb) = a, b
        lin = max(abs(A[i][j] / sa - B[i][j] / sb) for i in range(3) for j in range(4))
        # camera position in feet (translation / scale): within 0.1 ft
        tr = max(abs(A[3][j] / sa - B[3][j] / sb) for j in range(3))
        return lin < 1e-3 and tr < 0.1

    best = max(cands, key=lambda c: (sum(1 for d in cands if close(c, d)), c[1]))
    group = [c for c in cands if close(best, c)]
    ref = max(group, key=lambda c: c[1])
    return ref[0], len(group)


def placement_error(mv, W, C):
    """max |MV - k.(W.C)| over the matrix, k fitted (far objects are drawn with
    the whole MV scaled toward the eye, references/tracks-and-roads.md)."""
    P = mul(W, C)
    num = sum(mv[i][j] * P[i][j] for i in range(4) for j in range(3))
    den = sum(P[i][j] * P[i][j] for i in range(4) for j in range(3))
    k = num / den if den else 1.0
    scale = max(1.0, max(abs(P[3][j]) for j in range(3)))
    return max(abs(mv[i][j] - k * P[i][j]) for i in range(4) for j in range(3)) / scale, k


def _tup(x):
    return tuple(_tup(v) for v in x) if isinstance(x, list) else x


def cached_observations(name, track_id, primary, limit=24):
    """(obs, props, dumps): observations() over venue_dumps(), cached in
    fixtures/observations/<name>.json (invalidated when the dump list or sizes
    change). obs excludes the primary dump (track_mesh.build uses its own frame
    calls directly); props includes it."""
    dumps = venue_dumps(track_id, primary, limit)
    sig = [[os.path.relpath(p, paths.ROOT), os.path.getsize(p)] for p in dumps]
    d = os.path.join(HERE, 'fixtures', 'observations')
    f = os.path.join(d, name + '.json')
    if os.path.exists(f):
        c = json.load(open(f))
        if c.get('dumps') == sig:
            return ({k: [(_tup(rs), dp, lod) for rs, dp, lod in v] for k, v in c['obs'].items()},
                    c['props'], dumps)
    obs, props = observations(dumps, skip_first=True, track_id=track_id)
    os.makedirs(d, exist_ok=True)
    json.dump({'dumps': sig, 'obs': obs, 'props': props}, open(f, 'w'), separators=(',', ':'), sort_keys=True)
    return obs, props, dumps
