#!/opt/homebrew/bin/python3.13
"""Parsers for the San Francisco Rush 2049 arcade track files and a glTF 2.0
writer for them (geometry layer and collision layer).

Formats (layouts read against the rushtherock headers, which are a read-only
reference; deltas for 2049 were found from the data and are marked "2049"):

objects.rom  (`MB/mb_struct.h` RomObjectList)
    104-byte header: TexFileName[32], PalFileName[32], Spare[12], u32 ObjAnimIdx,
    s32 ObjAnimCount, u32 MaxTexSize, u32 ObjDefIdx, u32 TexDefIdx, s32 ObjCount,
    s32 TexCount.  Then ObjCount x RomObject (140 B: f32 InvRad, f32 BndRad,
    s32 LodCount, 4 x RomLOD {f32 LodRad, u32 Flags, s32 VertCount, s32 VertIndex,
    s32 TriCount, s32 TriIndex, s32 Spam, s32 NormIndex}), then TexCount x RomTex
    (see ncc.py).  VertIndex/TriIndex are byte offsets from the file start.
    ObjDef (24 B: Name[16], f32 Radius, s16 Nanims, s16 AnimIndex) at ObjDefIdx.
    2049: a vertex is 28 bytes, not the 24 of the reference RomVert:
        f32 pos[3], f32 S, f32 T, s16 PrevPos, u8 R, G, B, A, u16 pad (0xDEAD)
    Triangle (8 B): u16 v0, v1, v2, u16 TexIndex.
    S/T follow the Glide 2 convention: the longer texture side spans 0..256, the
    shorter side 0..256/aspect.  LOD Flags bit 0 = LOD_ALPHA.
    2049: ObjAnimIdx is 0 and ObjAnimCount equals ObjCount, and ObjDef's two s16
    fields count 0, 1, 2, ... (the object index); no animation table is present.
    These fields are carried through but not interpreted.

worlds.rom  (`game/world.h`)
    s32 NWORLDS; NWORLDS x WORLDHDR {u32 woff, char wname[16]}; at woff a list of
    WOBJ (76 B): name[16], f32 matrix[3][3], f32 objpos[3], s32 dlflags,
    s16 next, s16 child, s16 sfx1, s16 sfx2.  The bytes after the NUL of a name
    are uninitialised memory and are ignored.

roaddat.rom  (`game/stree.h`)
    Several concatenated blocks (2049), each: STHEADER (64 B: s32 treebytes, tnum,
    snum, vnum, pnum, slnum, vlnum; a 16-byte block name at 0x1C where the
    reference has startpos (2049); s16 pathstart, pathend, pathloop at 0x3A),
    then STREE[tnum] (36 B), SURF[snum] (28 B: u16 flags, snd_flags, cut_flags,
    s16 uvs[3][3], s32 vli), SVERT[vnum] (s32 pos[3], 40 units per foot),
    PATH[pnum] (2049: 164 B: f32 fpos[3], f32 fuvs[3][3], f32 ve/vl/vr[3],
    f32 fwidth, w, m0, m1, wl, ml, wr, mr, m0l, m0r, m1l, m1r, s32 pos[3],
    s16 uvs[3][3], s16 width), slist (u16 x slnum), vlist (u16 x vlnum).
    A surface's vertex list is vlist[vli] = count, then count indices.  2049: only
    the first vertex is a world position; the others are offsets in the surface
    frame, rotated by the surface uvs (S16, 1.0 = 0x4000) and added to the first.

Frames (see references/arcade-and-dreamcast-editions.md for the evidence).
    roaddat (physics):  x = north, y = east, z = DOWN, feet after / 40.  Right-handed.
    objects/worlds:     x = east, y = UP, z = north.  Left-handed (the same frame
                        the N64 port uses, references/tracks-and-roads.md).
    road (x, y, z) = world (z, x, -y).
glTF output is right-handed, +Y up, in FEET (game units, not metres):
    glTF (X, Y, Z) = (east, up, south) = world (x, y, -z) = road (y, -z, -x)

usage: library; see rip_track8.py.
"""
import json, math, os, struct
import numpy as np

S16ONE = 16384.0
ROAD_UNITS_PER_FT = 40.0


# ---------------------------------------------------------------- objects.rom
def parse_objects(d):
    aidx, acnt, maxtex, odi, tdi, oc, tc = struct.unpack_from('<IiIIIii', d, 76)
    hdr = dict(tex_file=d[:32].split(b'\0')[0].decode('latin-1'),
               pal_file=d[32:64].split(b'\0')[0].decode('latin-1'),
               anim_idx=aidx, anim_count=acnt, max_tex_size=maxtex,
               objdef_idx=odi, texdef_idx=tdi, obj_count=oc, tex_count=tc)
    objs = []
    for i in range(oc):
        o = 104 + 140 * i
        inv, bnd, lc = struct.unpack_from('<ffi', d, o)
        name = d[odi + 24 * i:odi + 24 * i + 16].split(b'\0')[0].decode('latin-1')
        rad, nanim, animi = struct.unpack_from('<fhh', d, odi + 24 * i + 16)
        lods = []
        for k in range(max(0, min(lc, 4))):
            lr, flg, vc, vi, tcnt, ti, sp, ni = struct.unpack_from('<fIiiiiii', d, o + 12 + 32 * k)
            vraw = np.frombuffer(d, np.uint8, 28 * vc, vi).reshape(vc, 28) if vc else np.zeros((0, 28), np.uint8)
            fl = vraw[:, :20].copy().view('<f4').reshape(vc, 5) if vc else np.zeros((0, 5), np.float32)
            traw = np.frombuffer(d, '<u2', 4 * tcnt, ti).reshape(tcnt, 4) if tcnt else np.zeros((0, 4), np.uint16)
            lods.append(dict(lod_radius=lr, flags=flg, alpha=bool(flg & 1),
                             pos=fl[:, 0:3].astype(np.float64), st=fl[:, 3:5].astype(np.float64),
                             prev=vraw[:, 20:22].copy().view('<i2').reshape(-1),
                             rgba=vraw[:, 22:26].copy(), pad=vraw[:, 26:28].copy().view('<u2').reshape(-1),
                             tris=traw[:, 0:3].astype(np.int64), tex=traw[:, 3].astype(np.int64),
                             vert_index=vi, tri_index=ti, norm_index=ni, spam=sp))
        objs.append(dict(index=i, name=name, inv_radius=inv, bound_radius=bnd, lod_count=lc,
                         def_radius=rad, nanims=nanim, anim_index=animi, lods=lods))
    return hdr, objs


def objects_coverage(d, hdr, objs):
    """Bytes of objects.rom not explained by the parsed structures (0 = fully parsed)."""
    cov = np.zeros(len(d), bool)
    oc, tc = hdr['obj_count'], hdr['tex_count']
    cov[:104 + 140 * oc + 80 * tc] = True
    cov[hdr['objdef_idx']:hdr['objdef_idx'] + 24 * oc] = True
    cov[hdr['texdef_idx']:hdr['texdef_idx'] + 20 * tc] = True
    for o in objs:
        for L in o['lods']:
            cov[L['vert_index']:L['vert_index'] + 28 * len(L['pos'])] = True
            cov[L['tri_index']:L['tri_index'] + 8 * len(L['tris'])] = True
    return int((~cov).sum())


# ----------------------------------------------------------------- worlds.rom
def parse_worlds(d):
    n = struct.unpack_from('<i', d, 0)[0]
    worlds = []
    for w in range(n):
        off, = struct.unpack_from('<I', d, 4 + 20 * w)
        wname = d[8 + 20 * w:24 + 20 * w].split(b'\0')[0].decode('latin-1')
        worlds.append(dict(name=wname, offset=off, instances=[]))
    ends = sorted([w['offset'] for w in worlds]) + [len(d)]
    for w in worlds:
        end = min(e for e in ends if e > w['offset'])
        o = w['offset']
        while o + 76 <= end:
            raw_name = d[o:o + 16].split(b'\0')[0]
            if not raw_name:
                break
            m = struct.unpack_from('<9f', d, o + 16)
            p = struct.unpack_from('<3f', d, o + 52)
            dl, nx, ch, s1, s2 = struct.unpack_from('<i4h', d, o + 64)
            w['instances'].append(dict(name=raw_name.decode('latin-1'), matrix=[m[0:3], m[3:6], m[6:9]],
                                       pos=list(p), dlflags=dl, next=nx, child=ch, sfx1=s1, sfx2=s2))
            o += 76
        w['end'] = o
    return worlds


# ---------------------------------------------------------------- roaddat.rom
PATH_FIELDS = ['fpos', 'fuvs', 've', 'vl', 'vr', 'fwidth', 'w', 'm0', 'm1', 'wl', 'ml', 'wr', 'mr',
               'm0l', 'm0r', 'm1l', 'm1r']


def parse_roaddat(d):
    o, blocks = 0, []
    while o + 64 <= len(d):
        tb, tn, sn, vn, pn, sl, vl = struct.unpack_from('<7i', d, o)
        if tn <= 0 or sn <= 0 or vn <= 0:
            break
        name = d[o + 0x1C:o + 0x2C].split(b'\0')[0].decode('latin-1')
        ps, pe, pl = struct.unpack_from('<3h', d, o + 0x3A)
        t = o + 64; s = t + 36 * tn; v = s + 28 * sn; p = v + 12 * vn; slo = p + 164 * pn; vlo = slo + 2 * sl
        end = vlo + 2 * vl
        V = np.frombuffer(d, '<i4', 3 * vn, v).reshape(vn, 3).astype(np.float64)
        surfs = []
        for i in range(sn):
            fl, snd, cut = struct.unpack_from('<3H', d, s + 28 * i)
            uv = struct.unpack_from('<9h', d, s + 28 * i + 6)
            vli = struct.unpack_from('<i', d, s + 28 * i + 24)[0]
            cnt = struct.unpack_from('<H', d, vlo + 2 * vli)[0]
            idx = struct.unpack_from('<%dH' % cnt, d, vlo + 2 * vli + 2)
            U = np.array(uv, np.float64).reshape(3, 3) / S16ONE
            x0 = V[idx[0]]
            pts = [x0] + [x0 + U @ V[k] for k in idx[1:]]
            surfs.append(dict(flags=fl, snd_flags=snd, cut_flags=cut, uvs=uv, vidx=list(idx),
                              pts=np.array(pts) / ROAD_UNITS_PER_FT))
        paths = []
        for i in range(pn):
            q = p + 164 * i
            f = struct.unpack_from('<33f', d, q)
            rec = dict(fpos=f[0:3], fuvs=f[3:12], ve=f[12:15], vl=f[15:18], vr=f[18:21])
            for k, nm in enumerate(PATH_FIELDS[5:]):
                rec[nm] = f[21 + k]
            rec['pos'] = struct.unpack_from('<3i', d, q + 132)
            rec['uvs'] = struct.unpack_from('<9h', d, q + 144)
            rec['width'] = struct.unpack_from('<h', d, q + 162)[0]
            paths.append(rec)
        blocks.append(dict(name=name, offset=o, treebytes=tb, tnum=tn, snum=sn, vnum=vn, pnum=pn,
                           slnum=sl, vlnum=vl, pathstart=ps, pathend=pe, pathloop=pl, surfs=surfs,
                           paths=paths, end=end))
        o = (end + 3) & ~3
    return blocks, o


# ------------------------------------------------------------------- frames
def world_to_gltf(p):
    p = np.asarray(p, np.float64)
    return p * np.array([1.0, 1.0, -1.0])


def road_to_gltf(p):
    p = np.asarray(p, np.float64)
    return p[..., [1, 2, 0]] * np.array([1.0, -1.0, -1.0])


def gltf_to_road(p):
    p = np.asarray(p, np.float64)
    return np.stack([-p[..., 2], p[..., 0], -p[..., 1]], -1)


# ----------------------------------------------------------------- glTF writer
class Gltf:
    def __init__(self, generator):
        self.j = dict(asset=dict(version='2.0', generator=generator), scene=0,
                      scenes=[dict(nodes=[])], nodes=[], meshes=[], accessors=[], bufferViews=[],
                      buffers=[], materials=[])
        self.bin = bytearray()

    def _view(self, data, target=None):
        while len(self.bin) % 4:
            self.bin += b'\0'
        off = len(self.bin)
        self.bin += data
        v = dict(buffer=0, byteOffset=off, byteLength=len(data))
        if target:
            v['target'] = target
        self.j['bufferViews'].append(v)
        return len(self.j['bufferViews']) - 1

    def accessor(self, arr, kind, normalized=False, target=None, minmax=False):
        arr = np.ascontiguousarray(arr)
        ctype = {np.dtype('float32'): 5126, np.dtype('uint8'): 5121, np.dtype('uint16'): 5123,
                 np.dtype('uint32'): 5125}[arr.dtype]
        acc = dict(bufferView=self._view(arr.tobytes(), target), componentType=ctype,
                   count=int(arr.shape[0]), type=kind)
        if normalized:
            acc['normalized'] = True
        if minmax:
            a2 = arr.reshape(arr.shape[0], -1)
            acc['min'] = [float(x) for x in a2.min(0)]
            acc['max'] = [float(x) for x in a2.max(0)]
        self.j['accessors'].append(acc)
        return len(self.j['accessors']) - 1

    def indices(self, idx):
        idx = np.asarray(idx).reshape(-1)
        dt = np.uint16 if idx.max(initial=0) < 65535 else np.uint32
        return self.accessor(idx.astype(dt), 'SCALAR', target=34963)

    def add_node(self, node, root=True):
        self.j['nodes'].append(node)
        i = len(self.j['nodes']) - 1
        if root:
            self.j['scenes'][0]['nodes'].append(i)
        return i

    def save(self, path):
        base = os.path.splitext(os.path.basename(path))[0]
        while len(self.bin) % 4:
            self.bin += b'\0'
        self.j['buffers'] = [dict(uri=base + '.bin', byteLength=len(self.bin))]
        for k in [k for k, v in self.j.items() if v == [] and k not in ('nodes', 'scenes')]:
            del self.j[k]
        with open(os.path.join(os.path.dirname(path), base + '.bin'), 'wb') as f:
            f.write(self.bin)
        with open(path, 'w') as f:
            json.dump(self.j, f, indent=1)


def _matrix_node(name, M, pos):
    """World-frame 3x3 + position -> glTF column-major 4x4 (C M C, C = diag(1,1,-1)).
    The instance transform is applied as v' = M v + pos (all matrices in the two
    cut courses are identity, so row/column order cannot be confirmed from them)."""
    C = np.diag([1.0, 1.0, -1.0])
    R = C @ np.array(M, np.float64) @ C
    T = world_to_gltf(pos)
    if np.allclose(R, np.eye(3)):
        return dict(name=name, translation=[float(x) for x in T])
    m = np.eye(4); m[:3, :3] = R; m[:3, 3] = T
    return dict(name=name, matrix=[float(x) for x in m.T.reshape(-1)])


def uv_scale(w, h):
    """Glide 2 S/T -> normalised UV divisors (longer side spans 256)."""
    big = max(w, h)
    return 256.0 * w / big, 256.0 * h / big


def export_visual(objects, worlds, texinfo, path, title, lod=0):
    """objects/worlds from the parsers; texinfo[i] = dict(png=relative uri or None,
    w, h, clamp_s, clamp_t, alpha_mode).  One mesh per object (LOD `lod`, one
    primitive per texture) and one node per world instance."""
    g = Gltf('rush-2149-rebuild tools/arcade/export_gltf.py')
    g.j['asset']['extras'] = dict(title=title, units='feet (game units)',
                                  frame='glTF (X, Y, Z) = (east, up, south) = arcade world (x, y, -z) = roaddat (y, -z, -x)')
    J = g.j
    J['samplers'] = []
    samp = {}
    for cs in (False, True):
        for ct in (False, True):
            samp[(cs, ct)] = len(J['samplers'])
            J['samplers'].append(dict(magFilter=9729, minFilter=9987,
                                      wrapS=33071 if cs else 10497, wrapT=33071 if ct else 10497))
    J['images'], J['textures'] = [], []
    mat_of_tex = {}
    stats = dict(objects=0, instances=0, triangles=0, vertices=0, primitives=0, missing_texture_tris=0)

    def material(ti):
        if ti in mat_of_tex:
            return mat_of_tex[ti]
        t = texinfo.get(ti)
        m = dict(name=t['name'] if t else 'texindex_%d' % ti, doubleSided=True,
                 pbrMetallicRoughness=dict(metallicFactor=0.0, roughnessFactor=1.0))
        if t and t.get('png'):
            J['images'].append(dict(uri=t['png'], name=t['name']))
            J['textures'].append(dict(source=len(J['images']) - 1, sampler=samp[(t['clamp_s'], t['clamp_t'])]))
            m['pbrMetallicRoughness']['baseColorTexture'] = dict(index=len(J['textures']) - 1)
            if t.get('alpha_mode', 'OPAQUE') != 'OPAQUE':
                m['alphaMode'] = t['alpha_mode']
                if t['alpha_mode'] == 'MASK':
                    m['alphaCutoff'] = 0.5
        else:
            m['pbrMetallicRoughness']['baseColorFactor'] = [1, 0, 1, 1]
        J['materials'].append(m)
        mat_of_tex[ti] = len(J['materials']) - 1
        return mat_of_tex[ti]

    mesh_of_obj = {}
    for ob in objects:
        if not ob['lods'] or len(ob['lods']) <= lod:
            continue
        L = ob['lods'][lod]
        if len(L['tris']) == 0:
            continue
        # one vertex set per texture (UV scale depends on the texture size)
        prims = []
        for ti in sorted(set(L['tex'].tolist())):
            sel = L['tris'][L['tex'] == ti]
            used, inv = np.unique(sel.reshape(-1), return_inverse=True)
            t = texinfo.get(ti)
            su, sv = uv_scale(t['w'], t['h']) if t else (256.0, 256.0)
            if not t:
                stats['missing_texture_tris'] += len(sel)
            pos = world_to_gltf(L['pos'][used]).astype(np.float32)
            uv = np.c_[L['st'][used, 0] / su, L['st'][used, 1] / sv].astype(np.float32)
            col = L['rgba'][used].astype(np.uint8)
            prims.append(dict(attributes=dict(POSITION=g.accessor(pos, 'VEC3', target=34962, minmax=True),
                                              TEXCOORD_0=g.accessor(uv, 'VEC2', target=34962),
                                              COLOR_0=g.accessor(col, 'VEC4', normalized=True, target=34962)),
                              indices=g.indices(inv.reshape(-1, 3)[:, [0, 2, 1]]), material=material(ti)))
            # (winding reversed: world -> glTF is a reflection)
            stats['vertices'] += len(used)
        stats['triangles'] += len(L['tris'])
        stats['primitives'] += len(prims)
        J['meshes'].append(dict(name=ob['name'], primitives=prims,
                                extras=dict(lod=lod, lod_count=ob['lod_count'], lod_alpha=L['alpha'],
                                            bound_radius=ob['bound_radius'])))
        mesh_of_obj[ob['name']] = len(J['meshes']) - 1
        stats['objects'] += 1
    for w in worlds:
        kids = []
        for inst in w['instances']:
            if lod > 0 and inst['name'] not in mesh_of_obj:
                continue                     # lower-LOD files hold only objects that have that LOD
            n = _matrix_node(inst['name'], inst['matrix'], inst['pos'])
            if inst['name'] in mesh_of_obj:
                n['mesh'] = mesh_of_obj[inst['name']]
            n['extras'] = dict(dlflags=inst['dlflags'], sfx1=inst['sfx1'], sfx2=inst['sfx2'])
            kids.append(g.add_node(n, root=False))
            stats['instances'] += 1
        g.add_node(dict(name='world_' + w['name'], children=kids))
    g.save(path)
    return stats


SURF_CLASSES = [  # (name, test(flags), rgba)
    ('wall_collide', lambda f: (f & 0xF) == 5, (200, 60, 60, 255)),
    ('water', lambda f: (f & 0xF0) == 0x20, (40, 90, 220, 255)),
    ('dirt', lambda f: (f & 0xF) == 1, (150, 110, 60, 255)),
    ('boost', lambda f: f & 0x0F00, (240, 200, 0, 255)),
    ('pavement_interp', lambda f: f & 0x1000, (120, 120, 160, 255)),
    ('pavement', lambda f: True, (140, 140, 140, 255)),
]


def surf_class(f):
    for name, test, col in SURF_CLASSES:
        if test(f):
            return name
    return 'pavement'


def export_collision(blocks, path, title):
    """Untextured collision layer: one node per roaddat block, one primitive per
    surface class (polygons fan-triangulated, convex in the data), plus the
    roaddat PATH nodes as a LINE_STRIP."""
    g = Gltf('rush-2149-rebuild tools/arcade/export_gltf.py')
    g.j['asset']['extras'] = dict(title=title + ' (collision layer)', units='feet (game units)',
                                  frame='glTF (X, Y, Z) = (east, up, south) = roaddat (y, -z, -x)')
    J = g.j
    mat = {}
    for name, _, col in SURF_CLASSES + [('path', None, (255, 0, 0, 255))]:
        J['materials'].append(dict(name=name, doubleSided=True,
                                   pbrMetallicRoughness=dict(baseColorFactor=[c / 255 for c in col],
                                                             metallicFactor=0.0, roughnessFactor=1.0)))
        mat[name] = len(J['materials']) - 1
    stats = dict(blocks=[], surfaces=0, triangles=0)
    for b in blocks:
        groups = {}
        for s in b['surfs']:
            groups.setdefault(surf_class(s['flags']), []).append(s)
        prims, ntri = [], 0
        for cname, ss in groups.items():
            P, I = [], []
            for s in ss:
                base = len(P)
                P += list(road_to_gltf(s['pts']))
                for k in range(1, len(s['pts']) - 1):
                    I.append((base, base + k, base + k + 1))
            P = np.array(P, np.float32)
            prims.append(dict(attributes=dict(POSITION=g.accessor(P, 'VEC3', target=34962, minmax=True)),
                              indices=g.indices(np.array(I)), material=mat[cname],
                              extras=dict(surface_class=cname, surfaces=len(ss))))
            ntri += len(I)
        J['meshes'].append(dict(name=b['name'], primitives=prims))
        kids = [g.add_node(dict(name=b['name'] + '_surfaces', mesh=len(J['meshes']) - 1), root=False)]
        if b['paths']:
            P = road_to_gltf(np.array([p['fpos'] for p in b['paths']])).astype(np.float32)
            J['meshes'].append(dict(name=b['name'] + '_path', primitives=[dict(
                attributes=dict(POSITION=g.accessor(P, 'VEC3', target=34962, minmax=True)),
                mode=3, material=mat['path'])]))
            kids.append(g.add_node(dict(name=b['name'] + '_path_nodes', mesh=len(J['meshes']) - 1), root=False))
        g.add_node(dict(name='block_' + b['name'], children=kids,
                        extras=dict(pathstart=b['pathstart'], pathend=b['pathend'], pathloop=b['pathloop'])))
        stats['blocks'].append(dict(name=b['name'], surfaces=b['snum'], vertices=b['vnum'], path_nodes=b['pnum'],
                                    triangles=ntri))
        stats['surfaces'] += b['snum']; stats['triangles'] += ntri
    g.save(path)
    return stats
