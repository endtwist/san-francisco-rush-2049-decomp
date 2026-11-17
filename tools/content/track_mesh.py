#!/usr/bin/env python3
"""Build a venue's world-space mesh (app JSON format) from a race RDRAM dump.

Placement recipe as references/display-lists-and-textures.md (OBHD catalog + instance table found by
signature scan, world = instance.pos + instance.matrix(rows) . (local/16)).
Geometry AND textures come from dlwalk: every object stream is
interpreted with the RDP texture state of the frame, so each triangle carries
the key of the tile the RDP samples (G_TEXTURE tile/level/on, G_SETTILE,
G_SETTILESIZE, LOADBLOCK/LOADTILE/LOADTLUT into an emulated TMEM, palette,
combiner). Initial state of a stream = the state of the frame DL at its first
call into a venue object (cycle type, combiner, othermode, G_TEXTURE), with
TMEM marked EMPTY: a triangle that samples TMEM its own stream did not load
is reported (stale_tmem_tris) and dropped, never guessed.
Triangles whose combiner reads no texel (or drawn with G_TEXTURE off) are
kept with tex = "SHADE" (vertex colour; alpha replaced by the combiner's
constant alpha when the alpha equation does not read shade alpha).
"""
import dlwalk, locate, rdp
from rdram import RDRAM

SCALE = 1.0 / 16.0
SHADE_KEY = dlwalk.SHADE


class StreamWalker(dlwalk.Walker):
    def __init__(self, ram, state):
        super().__init__(ram, state=state)
        self.skipped = []

    def on_branch(self, a, tgt):
        sub = dlwalk.Walker(self.ram, state=self.st.copy())
        sub.buf = list(self.buf)
        sub.textures = self.textures
        sub.run(a + 8, self.skipped.append, stop=tgt, max_cmds=100000)


def frame_state(ram, streams):
    """-> (state at the first venue-object call, [per-call (name, at, state)], frame start)."""
    for start, root in dlwalk.find_frame_starts(ram):
        w = dlwalk.Walker(ram, frame=True)
        calls = []

        def oc(wk, tgt, at):
            if tgt in streams:
                calls.append((streams[tgt], at, wk.st.copy()))
            return False
        w.on_call = oc
        try:
            w.run(start, lambda t: None)
        except dlwalk.UnknownCommand:
            continue
        if calls:
            return calls[0][2], calls, start
    raise RuntimeError('no frame display list calls a venue object in %s' % ram.path)


def fresh(state):
    s = state.copy()
    s.tmem = bytearray(4096)              # unknown TMEM reads as zero (deterministic)
    s.tmem_set = bytearray(512)
    s.word_load = [None] * 512
    s.loads = []
    return s


def walk_stream(ram, cmds, state, follow_branch=True):
    w = StreamWalker(ram, fresh(state))
    if not follow_branch:
        w.on_branch = lambda a, tgt: None
    tris = []
    w.run(cmds, tris.append)
    return tris, w


def colour(t, v):
    c = list(v[5])
    if t.tex == SHADE_KEY and t.alpha is not None and t.alpha[0] == 0:
        c[3] = max(0, min(255, int(round(t.alpha[1] * 255))))
    return c


RENDER_FIELDS = ('omh', 'oml', 'combine', 'geom', 'prim', 'env', 'fog', 'blend')


def inherit(st0, rs):
    """st0 (texture state, TMEM cleared) with the render fields of an observed
    call state (rdp.RDPState.render_state() order)."""
    s = fresh(st0)
    for k, v in zip(RENDER_FIELDS, rs[:8]):
        setattr(s, k, v)
    return s


def context(ram, track_id):
    ob_base, ob_n, in_base, in_n = locate.find_track(ram, track_id)
    obhd = locate.read_obhd(ram, ob_base, ob_n)
    insts = locate.read_instances(ram, in_base, set(obhd))
    streams = {o['cmds']: nm for nm, o in obhd.items()}
    st0, calls, fstart = frame_state(ram, streams)
    return {'ob_base': ob_base, 'ob_n': ob_n, 'in_base': in_base, 'obhd': obhd, 'insts': insts,
            'streams': streams, 'st0': st0, 'calls': calls, 'fstart': fstart}


def stream_bytes(ram, a, limit=4096):
    """The words of an object stream up to and including its G_ENDDL (top level only)."""
    out = []
    for k in range(limit):
        w0, w1 = ram.u32(a + 8 * k), ram.u32(a + 8 * k + 4)
        out.append((w0, w1))
        if w0 >> 24 == 0xDF:
            break
    return out


def material_walk(ram, name, cmds, base, st0, calls, observations, mats, own_tmem=False):
    """Material index per triangle of one stream (same order as `base`).
    Inherited render state = the state the frame DL gave this object at its
    call: this dump's call, else another archived dump's call (render fields
    only), else the venue default st0 (not observed). Returns (indices, source)."""
    srcs = []
    for nm, at, st in calls:
        if nm == name:
            srcs.append((st if own_tmem else fresh(st), 'frame call @%08X' % at if isinstance(at, int) else 'frame call @%s' % at, True))
            break
    for rs, dump, lod in (observations or {}).get(name, []):
        srcs.append((inherit(st0, rs), 'frame call in %s' % dump, True))
    srcs.append((fresh(st0), 'not drawn in any captured frame: venue default state', False))
    for st, src, obs in srcs:
        w = StreamWalker(ram, st)
        w.on_branch = lambda a, tgt: None
        tris = []
        try:
            w.run(cmds, tris.append)
        except dlwalk.UnknownCommand:
            continue
        tris = [t for t in tris if t.tex is not None]
        if [(t.tex, t.tile) for t in tris] != [(t.tex, t.tile) for t in base]:
            continue                       # that state changes the textures: not this object's
        return [mats.get(t.tex, t.rs, obs) for t in tris], src
    raise RuntimeError('object %s: no state reproduces its textures' % name)


def build(ram, track_label, track_id=None, follow_branch=True, observations=None, ctx=None):
    """-> (mesh, report, branch-skipped, textures). mesh['materials'] = per-draw
    material records (material.py); every triangle carries 'm'."""
    import material
    ctx = ctx or context(ram, track_id)
    ob_base, in_base, obhd, insts = ctx['ob_base'], ctx['in_base'], ctx['obhd'], ctx['insts']
    st0, calls, fstart = ctx['st0'], ctx['calls'], ctx['fstart']
    ob_n = ctx['ob_n']
    textures = {}
    mats = material.Table()
    out = {'meta': {'track': track_label, 'units': 'feet',
                    'coordinate_system': 'x east, y up (ft), z south; origin at track data',
                    'texture_keys': 'references/display-lists-and-textures.md per-tile keys (rdp.texture_key); SHADE = untextured (vertex colour)',
                    'materials': 'references/display-lists-and-textures.md: triangle m = index into materials (render state the RDP '
                                 'draws it with: blend, depth, alpha compare, combiner, fog, texgen)',
                    'source': 'tools/content/track_mesh.py: OBHD@%08X x%d, instances@%08X x%d, frame DL %08X (%s)'
                              % (ob_base, ob_n, in_base, len(insts), fstart, ram.path)},
           'instances': [], 'triangles': [], 'materials': mats.list}
    report = {'obhd': '%08X' % ob_base, 'obhd_count': ob_n, 'instances': '%08X' % in_base,
              'instance_count': len(insts), 'unplaced_instances': {}, 'stale_tmem_tris': 0,
              'unresolved_tris': 0, 'branch_blocks': 0, 'census': {}, 'follow_branch': follow_branch,
              'frame_start': '%08X' % fstart, 'initial_state': state_summary(st0),
              'shade_tris': 0, 'texture_errors': {}, 'objects': {}}
    skipped = []
    cache = {}
    for ins in insts:
        if not ins['in_obhd']:
            report['unplaced_instances'][ins['name']] = report['unplaced_instances'].get(ins['name'], 0) + 1
            continue
        ob = obhd[ins['name']]
        if ob['cmds'] not in cache:
            try:
                tris, w = walk_stream(ram, ob['cmds'], st0, follow_branch)
            except dlwalk.UnknownCommand as e:
                raise dlwalk.UnknownCommand('object %s: %s' % (ins['name'], e))
            textures.update(w.textures)
            keep = [t for t in tris if t.tex is not None]
            stale = len(tris) - len(keep)
            mi, msrc = material_walk(ram, ins['name'], ob['cmds'], keep, st0, calls, observations, mats)
            cache[ob['cmds']] = (keep, w.skipped, mi)
            report['stale_tmem_tris'] += stale
            report['unresolved_tris'] += w.unresolved
            report['branch_blocks'] += len(w.branches)
            for m, n in w.tex_errors.items():
                report['texture_errors'][m] = report['texture_errors'].get(m, 0) + n
            for k, v in w.census.items():
                report['census']['%02X' % k] = report['census'].get('%02X' % k, 0) + v
            report['objects'][ins['name']] = obj_summary(keep, stale, w)
            report['objects'][ins['name']]['material_source'] = msrc
        keep, sk, mi = cache[ob['cmds']]
        m, pos = ins['matrix'], ins['position']
        out['instances'].append({'name': ins['name'], 'position': pos, 'radius': ob['radius'],
                                 'triangles': len(keep)})
        wpos = lambda v: [sum(m[r][k] * v[k] * SCALE for k in range(3)) + pos[r] for r in range(3)]
        for t in sk:
            skipped.append({'instance': ins['name'], 'tex': t.tex or '', 'uv': [dlwalk.apply_uv(v, t.uvx) for v in t.v],
                            'c': [colour(t, v) for v in t.v], 'p': [wpos(v) for v in t.v]})
        for t, mx in zip(keep, mi):
            if t.tex == SHADE_KEY:
                report['shade_tris'] += 1
            out['triangles'].append({'p': [wpos(v) for v in t.v], 'c': [colour(t, v) for v in t.v],
                                     'uv': [dlwalk.apply_uv(v, t.uvx) for v in t.v], 'tex': t.tex, 'm': mx,
                                     'tile': t.tile, 'mips': t.mips, 'flags': sorted(t.flags)})
    report['triangles'] = len(out['triangles'])
    report['branch_skipped_tris'] = len(skipped)
    report['texture_keys'] = len(set(t['tex'] for t in out['triangles']) - {SHADE_KEY})
    report['state_dependence'] = check_inherited(ram, calls, st0, obhd)
    report['materials'] = material_report(out)
    out_skipped = {'note': 'tris inside G_DL_NOPUSH-branched-over blocks (not executed by the RSP as the stream stands)',
                   'triangles': skipped}
    return out, report, out_skipped, textures


def material_report(mesh):
    import material
    from collections import Counter
    n = Counter(t['m'] for t in mesh['triangles'])
    mats = mesh['materials']
    return {'count': len(mats), 'by_tris': material.summary(mats, [n.get(i, 0) for i in range(len(mats))]),
            'unobserved_tris': sum(c for i, c in n.items() if not mats[i]['observed'])}


def state_summary(s):
    return {'cycle': s.cycle, 'textlut': s.textlut, 'textlod': s.textlod,
            'combine': '%08X %08X' % s.combine if s.combine else None,
            'tex_on': s.tex_on, 'tex_tile': s.tex_tile, 'tex_level': s.tex_level,
            'omh': '%08X' % s.omh, 'oml': '%08X' % s.oml, 'geom': '%08X' % s.geom}


def obj_summary(tris, stale, w):
    keys = {}
    for t in tris:
        if t.tex != SHADE_KEY:
            keys.setdefault(t.tex, set()).add(t.tile)
    tiles = sorted({t.tile for t in tris if t.tex != SHADE_KEY})
    loads = {}
    for k in keys:
        d = w.textures[k]
        loads.setdefault(d.get('load_at'), set()).add(k)
    multi = {a: sorted(ks) for a, ks in loads.items() if a and len(ks) > 1}
    return {'tris': len(tris), 'shade': sum(1 for t in tris if t.tex == SHADE_KEY), 'stale': stale,
            'keys': len(keys), 'tiles': tiles,
            'nonzero_tile_tris': sum(1 for t in tris if t.tex != SHADE_KEY and t.tile != 0),
            'multi_texture_loads': multi}


def check_inherited(ram, calls, st0, obhd):
    """Walk every stream the frame actually calls from the state IT inherited
    there (TMEM cleared as above) and compare with the export walk from st0:
    any difference in per-triangle key/tile/flags = a state-dependent stream."""
    cmds = {o['cmds']: nm for nm, o in obhd.items()}
    byname = {nm: o['cmds'] for nm, o in obhd.items()}
    base, diff, checked = {}, {}, 0
    for nm, at, st in calls:
        c = byname[nm]
        if c not in base:
            t0, _ = walk_stream(ram, c, st0)
            base[c] = [(t.tex, t.tile, tuple(sorted(t.flags))) for t in t0]
        t1, _ = walk_stream(ram, c, st)
        sig = [(t.tex, t.tile, tuple(sorted(t.flags))) for t in t1]
        checked += 1
        if sig != base[c]:
            n = sum(1 for a, b in zip(sig, base[c]) if a != b) + abs(len(sig) - len(base[c]))
            diff['%s@%s' % (nm, at)] = n
    return {'calls_checked': checked, 'differing': diff}


def build_extras(ram, track_label, ctx, observations=None, props_map=None):
    """Shared-catalog props and the sky of a venue.

    props: placement records NOT in the venue catalog (GOLDCOIN, CONE1_FW,
      FLAG2_GRN_OFF1, METER, WEPICON_*...). The game draws them from shared
      catalogs under other object names; the instance -> object(s) mapping is
      observed in the frame DLs (observe.observations: an object drawn within
      0.5 ft of the record's position, e.g. GOLDCOIN -> GOLDCOING_COIN +
      COIN_GLOWG1). Every record of a mapped name gets those objects at its own
      placement (world = pos + m.(v/16), as venue objects). Records whose name
      was never seen drawn stay unresolved (trigger volumes such as COLLISION /
      CURVEHIT have no drawn object).
    sky: SKY* objects (SKYSKY). The frame DL draws the sky first with no depth
      test/write and MV = (local/16) + (camera x, 0, camera z) . C: anchored to
      the camera horizontally, world height as authored. Exported in local feet.
    -> (props mesh, sky mesh or None, report, textures)"""
    import material, observe, car_extract
    objs, names = car_extract.all_objects(ram)
    fc = observe.frame_calls(ram, objs)
    dr = fc[0][1] if fc else []
    calls_all = [(d['name'], d['at'], d['state']) for d in dr]
    called = {}
    for d in dr:
        called.setdefault(d['name'], d)
    st0 = ctx['st0']
    textures = {}
    rep = {'props': {'resolved_records': {}, 'unresolved_records': {}, 'objects': {}, 'stale_tmem_tris': 0,
                     'mapping': {}}, 'sky': None}

    other_calls = {}

    def other_call(on):
        """(ram, call) of `on` in another archived dump of this venue whose frame DL
        calls it and whose copy of the object's stream is byte-identical."""
        if on in other_calls:
            return other_calls[on]
        other_calls[on] = None
        for rs, dump, lod in (observations or {}).get(on, []):
            p = observe.find_dump(dump)
            if not p:
                continue
            r2 = RDRAM(p)
            o2, n2 = car_extract.all_objects(r2)
            if on not in n2 or stream_bytes(r2, n2[on]['cmds']) != stream_bytes(ram, names[on]['cmds']):
                continue
            for s2, dr2 in observe.frame_calls(r2, o2)[:1]:
                for d in dr2:
                    if d['name'] == on:
                        other_calls[on] = (r2, n2[on]['cmds'], d, dump)
                        return other_calls[on]
        return None

    def walk_obj(on):
        """-> (tris, stale count, walker, texture-state source, materials-from-walk or None)."""
        cmds, r = names[on]['cmds'], ram
        own = None
        if on in called:
            st, src = called[on]['state'].copy(), 'frame call'
        elif other_call(on):
            # not drawn in this dump: walk it in the dump that draws it, from that call's full
            # state (TMEM included; FLAG2O* take their texture from the caller)
            r, cmds, d, dump = other_call(on)
            st, src = d['state'].copy(), 'frame call in %s (stream bytes identical)' % dump
            own = True
        else:
            st, src = fresh(st0), 'venue default state (TMEM empty)'
        if own is None:
            ctx.setdefault('extra_streams', []).append((on, cmds, st.copy(), False))
        w = StreamWalker(r, st)
        w.on_branch = lambda a, tgt: None
        tris = []
        w.run(cmds, tris.append)
        textures.update(w.textures)
        keep = [t for t in tris if t.tex is not None]
        return keep, len(tris) - len(keep), w, src, own

    pm = material.Table()
    props = {'meta': {'track': track_label, 'units': 'feet',
                      'coordinate_system': 'x east, y up (ft), z south; origin at track data',
                      'content': 'shared-catalog props at their placement records; pose = '
                                 'placement record (animated objects -- coins, flags, windmills -- move at runtime)',
                      'source': 'tools/content/track_mesh.py build_extras (%s)' % ram.path},
             'instances': [], 'triangles': [], 'materials': pm.list}
    cache = {}
    # record -> drawn object set: this dump's observation of that record, else the
    # set most often drawn at records of that name (flags cycle FLAG2O1..10 frames)
    import os as _os
    from collections import Counter
    here = _os.path.basename(ram.path)
    by_rec, by_name = {}, {}
    for nm, pos, dump, onames, rot in (props_map or []):
        if dump == here:
            by_rec[(nm, tuple(pos))] = onames
        by_name.setdefault(nm, Counter())[tuple(onames)] += 1
    rep['props']['mapping'] = {nm: {'+'.join(k): n for k, n in c.items()} for nm, c in sorted(by_name.items())}
    rep['props']['rotation_equal'] = {nm: [sum(1 for x in props_map if x[0] == nm and x[4]),
                                           sum(1 for x in props_map if x[0] == nm)] for nm in sorted(by_name)}
    for ins in ctx['insts']:
        if ins['in_obhd']:
            continue
        nm = ins['name']
        rk = (nm, tuple(round(x, 2) for x in ins['position']))
        if rk in by_rec:
            onames, how = by_rec[rk], 'drawn at this record in this dump'
        elif nm in by_name:
            onames, how = list(by_name[nm].most_common(1)[0][0]), 'most frequent set drawn at %s records' % nm
        else:
            onames, how = [], None
        onames = [o for o in onames if o in names]
        if not onames:
            rep['props']['unresolved_records'][nm] = rep['props']['unresolved_records'].get(nm, 0) + 1
            continue
        rep['props']['resolved_records'][nm] = rep['props']['resolved_records'].get(nm, 0) + 1
        m, pos = ins['matrix'], ins['position']
        wpos = lambda v: [sum(m[r][k] * v[k] * SCALE for k in range(3)) + pos[r] for r in range(3)]
        for on in onames:
            if on not in cache:
                keep, stale, w, src, own = walk_obj(on)
                if own:
                    mi, msrc = [pm.get(t.tex, t.rs, True) for t in keep], src
                else:
                    mi, msrc = material_walk(ram, on, names[on]['cmds'], keep, st0, calls_all, observations, pm,
                                             own_tmem=True)
                cache[on] = (keep, mi)
                rep['props']['stale_tmem_tris'] += stale
                rep['props']['objects'][on] = {'tris': len(keep), 'stale': stale, 'texture_state': src,
                                               'material_source': msrc, 'texture_errors': dict(w.tex_errors)}
            keep, mi = cache[on]
            props['instances'].append({'name': on, 'record': nm, 'position': pos, 'triangles': len(keep),
                                       'mapping': how})
            for t, mx in zip(keep, mi):
                props['triangles'].append({'p': [wpos(v) for v in t.v], 'c': [colour(t, v) for v in t.v],
                                           'uv': [dlwalk.apply_uv(v, t.uvx) for v in t.v], 'tex': t.tex, 'm': mx,
                                           'tile': t.tile, 'mips': t.mips, 'flags': sorted(t.flags)})
    # sky
    sky = None
    sky_names = sorted(n for n in names if n.startswith('SKY') or n.endswith('SKYSKY'))
    if sky_names:
        sm = material.Table()
        sky = {'meta': {'track': track_label, 'units': 'feet (object-local / 16)',
                        'placement': 'camera-anchored: world = local + (camera.x, 0, camera.z); drawn first in the '
                                     'frame, no depth test or write',
                        'source': 'tools/content/track_mesh.py build_extras (%s)' % ram.path},
               'objects': sky_names, 'triangles': [], 'materials': sm.list}
        C, agree = observe.camera(dr, {i['name']: [j for j in ctx['insts'] if j['name'] == i['name']]
                                       for i in ctx['insts'] if i['in_obhd']})
        chk = {}
        for on in sky_names:
            if on not in called:
                # the catalog holds it but this frame never draws it (Battle 8): exporting it
                # would invent a sky the game does not show
                chk[on] = {'drawn': False, 'exported': False,
                           'note': 'in the catalog, not called by the frame DL of this dump'}
                continue
            keep, stale, w, src, own = walk_obj(on)
            mi, msrc = material_walk(ram, on, names[on]['cmds'], keep, st0, calls_all, observations, sm,
                                     own_tmem=True)
            for t, mx in zip(keep, mi):
                sky['triangles'].append({'p': [[v[k] * SCALE for k in range(3)] for v in t.v],
                                         'c': [colour(t, v) for v in t.v],
                                         'uv': [dlwalk.apply_uv(v, t.uvx) for v in t.v], 'tex': t.tex, 'm': mx,
                                         'tile': t.tile, 'mips': t.mips, 'flags': sorted(t.flags)})
            if on in called and C is not None:
                Ws = observe.mul(called[on]['mv'], car_extract.inv4(C))
                lin = max(abs(Ws[r][c] - (SCALE if r == c else 0.0)) for r in range(3) for c in range(3))
                chk[on] = {'linear_dev_from_identity_over_16': lin, 'world_y_offset': Ws[3][1],
                           'anchor_xz': [Ws[3][0], Ws[3][2]], 'camera_consensus': agree,
                           'drawn_first': dr[0]['name'] == on, 'tris': len(keep), 'stale': stale,
                           'material_source': msrc}
            else:
                chk[on] = {'drawn': True, 'camera_consensus': 0, 'note': 'camera not solved: anchoring unverified',
                           'tris': len(keep), 'stale': stale, 'material_source': msrc}
        rep['sky'] = chk
        sky['objects'] = [on for on in sky_names if chk[on].get('drawn', True)]
        if not sky['triangles']:
            sky = None
    rep['props']['triangles'] = len(props['triangles'])
    return props, sky, rep, textures
