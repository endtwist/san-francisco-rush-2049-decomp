#!/usr/bin/env python3
"""Build a track's world-space mesh (app JSON format) from a race RDRAM dump.

Recipe = build_mesh_f3dex2.py / build_mesh_t4.py (references/display-lists-and-textures.md, 025) with the
section addresses found by signature scan (locate.py) instead of hardcoded,
and the strict walker (f3dex2.py) that raises on unknown opcodes.
World = instance.pos + instance.matrix(rows) . (local / 16).
"""
import f3dex2, locate

SCALE = 1.0 / 16.0
SHADE_KEY = 'SHADE'
SHADE_COMBINE = (0xFCFFFFFF, 0xFFFE7C38)


def shade_prefix(ram, start):
    """references/tracks-and-roads.md: some stunt/obstacle streams begin with geometry drawn BEFORE
    the first texture bind. Those tris are not garbage: the stream turns
    texturing off (G_TEXTURE D7000000, on=0) and sets the combiner
    FCFFFFFF FFFE7C38 = cycle 0 colour (0-0)*0+SHADE, alpha 1.0; cycle 1
    passes COMBINED -> vertex colour, opaque. This returns True only if, up
    to the first DE00 bind, every G_SETCOMBINE is exactly that and every
    G_TEXTURE before the first tri has on=0 -- otherwise the tris stay
    dropped (and counted) as in references/tracks-and-roads.md."""
    a = start
    seen_tri = False
    for _ in range(4096):
        w0, w1 = ram.u32(a), ram.u32(a + 4)
        op = w0 >> 24
        if op == 0xFC and (w0, w1) != SHADE_COMBINE:
            return False
        if op == 0xD7 and not seen_tri and (w0 >> 1) & 0x7F:
            return False
        if op in (0x05, 0x06, 0x07):
            seen_tri = True
        if op == 0xDE or op == 0xDF:
            return seen_tri
        a += 8
    return False


def build(ram, track_label, track_id=None, follow_branch=True, shade_untextured=False):
    ob_base, ob_n, in_base, in_n = locate.find_track(ram, track_id)
    obhd = locate.read_obhd(ram, ob_base, ob_n)
    insts = locate.read_instances(ram, in_base, set(obhd))
    cache = {}
    out = {'meta': {'track': track_label, 'units': 'feet',
                    'coordinate_system': 'x east, y up (ft), z south; origin at track data',
                    'source': 'tools/content/track_mesh.py: OBHD@%08X x%d, instances@%08X x%d (%s)'
                              % (ob_base, ob_n, in_base, len(insts), ram.path)},
           'instances': [], 'triangles': []}
    report = {'obhd': '%08X' % ob_base, 'obhd_count': ob_n, 'instances': '%08X' % in_base,
              'instance_count': len(insts), 'unplaced_instances': {}, 'untextured_tris': 0,
              'unresolved_tris': 0, 'branch_blocks': 0, 'census': {},
              'follow_branch': follow_branch, 'shade_untextured': shade_untextured,
              'shade_tris': 0, 'shade_streams': []}
    skipped = []
    for ins in insts:
        if not ins['in_obhd']:
            report['unplaced_instances'][ins['name']] = report['unplaced_instances'].get(ins['name'], 0) + 1
            continue
        ob = obhd[ins['name']]
        if ob['cmds'] not in cache:
            try:
                st = f3dex2.walk(ram, ob['cmds'], allow=f3dex2.TRACK_ALLOW, follow_branch=follow_branch,
                                 keep_untextured=shade_untextured)
                if shade_untextured:
                    nun = sum(1 for _, tx in st.tris if tx is None)
                    if nun and shade_prefix(ram, ob['cmds']):
                        st.tris = [(vs, SHADE_KEY if tx is None else tx) for vs, tx in st.tris]
                        report['shade_streams'].append('%s@%08X:%d' % (ins['name'], ob['cmds'], nun))
                    else:
                        st.untextured = nun
                        st.tris = [(vs, tx) for vs, tx in st.tris if tx is not None]
            except f3dex2.UnknownCommand as e:
                raise f3dex2.UnknownCommand('object %s: %s' % (ins['name'], e))
            cache[ob['cmds']] = st
            report['untextured_tris'] += st.untextured
            report['unresolved_tris'] += st.unresolved
            report['branch_blocks'] += len(st.uv_scroll)
            for k, v in st.census.items():
                report['census']['%02X' % k] = report['census'].get('%02X' % k, 0) + v
        st = cache[ob['cmds']]
        m, pos = ins['matrix'], ins['position']
        out['instances'].append({'name': ins['name'], 'position': pos, 'radius': ob['radius'],
                                 'triangles': len(st.tris)})
        for vs, tex in st.skipped:
            skipped.append({'instance': ins['name'], 'tex': tex, 'uv': [[v[3], v[4]] for v in vs],
                            'c': [list(v[5]) for v in vs],
                            'p': [[sum(m[r][k] * v[k] * SCALE for k in range(3)) + pos[r] for r in range(3)] for v in vs]})
        for vs, tex in st.tris:
            if tex == SHADE_KEY:
                report['shade_tris'] += 1
            wp = []
            for v in vs:
                lv = (v[0] * SCALE, v[1] * SCALE, v[2] * SCALE)
                wp.append([sum(m[r][k] * lv[k] for k in range(3)) + pos[r] for r in range(3)])
            out['triangles'].append({'p': wp, 'c': [list(v[5][:3]) + [255] if tex == SHADE_KEY else list(v[5]) for v in vs],
                                     'uv': [[v[3], v[4]] for v in vs], 'tex': tex})
    report['triangles'] = len(out['triangles'])
    report['branch_skipped_tris'] = len(skipped)
    out_skipped = {'note': 'tris inside G_DL_NOPUSH-branched-over blocks (not executed by the RSP as the stream stands)',
                   'triangles': skipped}
    report['texture_keys'] = len(set(t['tex'] for t in out['triangles']))
    return out, report, out_skipped
