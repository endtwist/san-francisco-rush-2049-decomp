#!/usr/bin/env python3
"""Minimal glTF 2.0 binary writer (one mesh, one primitive per texture).
Conventions follow build_glb_any.py: UV = GBI 10.5 / 32 /
texture dims, NO v flip, NEAREST filtering, vertex COLOR_0, wrap mode from
the texture's own tile (cms/cmt: 0 REPEAT, 1 MIRRORED_REPEAT, 2/3 CLAMP).
"""
import json, struct, zlib

WRAP = {0: 10497, 1: 33648, 2: 33071, 3: 33071}


def png_bytes(rgba, w, h):
    def chunk(t, d):
        c = t + d
        return struct.pack('>I', len(d)) + c + struct.pack('>I', zlib.crc32(c) & 0xffffffff)
    raw = b''.join(b'\x00' + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) +
            chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def material_alpha(m):
    """glTF alphaMode for a references/display-lists-and-textures.md material record: translucent blend -> BLEND,
    alpha-compare / coverage cut-out -> MASK (cutoff), else OPAQUE."""
    if m is None:
        return None, None
    if m.get('translucent'):
        return 'BLEND', None
    if m.get('alpha_cutoff') is not None:
        return 'MASK', m['alpha_cutoff']
    return 'OPAQUE', None


def write_glb(path, tris, textures, scale, name='mesh', flat_color=None, mirror=(1, 1, -1), materials=None):
    """tris: list of dict(p=[[x,y,z]*3], uv=[[u,v]*3] (GBI 10.5), c=[[r,g,b,a]*3], tex=key|None)
    textures: key -> dict(w,h,rgba,cms,cmt)
    materials: optional references/display-lists-and-textures.md material records (tris carry 'm'): one
      primitive per (texture, material); alphaMode from the blend state, the
      full record in material.extras.rush2049
    scale: multiply positions (e.g. 0.3048 for ft->m).
    mirror: per-axis sign. Game coordinates are left-handed (references/tracks-and-roads.md: raw
    (x,y,z) renders as a mirror image of the emulator), glTF is right-handed,
    so one axis is negated (default z) and the winding is reversed to keep
    front faces front."""
    buckets = {}
    for t in tris:
        k = t['tex'] if t['tex'] in textures else None
        buckets.setdefault((k, t.get('m')) if materials is not None else k, []).append(t)
    bin_parts, views, accs = [], [], []
    off = [0]

    def addview(data, target=None):
        v = {'buffer': 0, 'byteOffset': off[0], 'byteLength': len(data)}
        if target:
            v['target'] = target
        views.append(v)
        bin_parts.append(data)
        off[0] += len(data)
        pad = (-off[0]) % 4
        if pad:
            bin_parts.append(b'\0' * pad)
            off[0] += pad
        return len(views) - 1

    gl = {'asset': {'version': '2.0', 'generator': 'rush2049 tools/content/glb.py'},
          'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0, 'name': name}],
          'meshes': [{'name': name, 'primitives': []}], 'materials': [], 'images': [],
          'textures': [], 'samplers': []}
    samplers = {}
    for bk in sorted(buckets, key=lambda k: (k[0] is None, k[0] or '', k[1] if k[1] is not None else -1)
                     if materials is not None else (k is None, k or '')):
        ts = buckets[bk]
        key, mi = bk if materials is not None else (bk, None)
        info = textures.get(key) if key else None
        tw, th = (info['w'], info['h']) if info else (1, 1)
        pos, col, uv = [], [], []
        for t in ts:
            for k in (0, 2, 1):                       # reversed winding (mirror)
                x, y, z = t['p'][k]
                pos += [x * scale * mirror[0], y * scale * mirror[1], z * scale * mirror[2]]
                col += [c / 255.0 for c in t['c'][k]]
                uv += [t['uv'][k][0] / 32.0 / tw, t['uv'][k][1] / 32.0 / th]
        n = len(pos) // 3
        idx = list(range(n))
        pv = addview(struct.pack('<%df' % len(pos), *pos), 34962)
        cv = addview(struct.pack('<%df' % len(col), *col), 34962)
        uvv = addview(struct.pack('<%df' % len(uv), *uv), 34962)
        it = 5125 if n > 65535 else 5123
        iv = addview(struct.pack('<%d%s' % (n, 'I' if it == 5125 else 'H'), *idx), 34963)
        accs.append({'bufferView': pv, 'componentType': 5126, 'count': n, 'type': 'VEC3',
                     'min': [min(pos[i::3]) for i in range(3)], 'max': [max(pos[i::3]) for i in range(3)]})
        pa = len(accs) - 1
        accs.append({'bufferView': cv, 'componentType': 5126, 'count': n, 'type': 'VEC4'})
        ca = len(accs) - 1
        accs.append({'bufferView': uvv, 'componentType': 5126, 'count': n, 'type': 'VEC2'})
        ua = len(accs) - 1
        accs.append({'bufferView': iv, 'componentType': it, 'count': n, 'type': 'SCALAR'})
        ia = len(accs) - 1
        mat = {'name': key or 'untextured', 'doubleSided': True,
               'pbrMetallicRoughness': {'baseColorFactor': [1, 1, 1, 1], 'metallicFactor': 0.0,
                                        'roughnessFactor': 1.0}}
        if info:
            sk = (WRAP[info.get('cms', 0)], WRAP[info.get('cmt', 0)])
            if sk not in samplers:
                samplers[sk] = len(gl['samplers'])
                gl['samplers'].append({'magFilter': 9728, 'minFilter': 9728, 'wrapS': sk[0], 'wrapT': sk[1]})
            bv = addview(png_bytes(info['rgba'], tw, th))
            gl['images'].append({'bufferView': bv, 'mimeType': 'image/png', 'name': key})
            gl['textures'].append({'source': len(gl['images']) - 1, 'sampler': samplers[sk]})
            mat['pbrMetallicRoughness']['baseColorTexture'] = {'index': len(gl['textures']) - 1}
            if materials is None and any(info['rgba'][i] < 255 for i in range(3, len(info['rgba']), 4)):
                mat['alphaMode'] = 'MASK'
                mat['alphaCutoff'] = 0.5
        if materials is not None and mi is not None:
            mode, cut = material_alpha(materials[mi])
            mat['alphaMode'] = mode
            if cut is not None:
                mat['alphaCutoff'] = cut
            mat['extras'] = {'rush2049': dict(materials[mi], m=mi)}
        gl['materials'].append(mat)
        gl['meshes'][0]['primitives'].append({'attributes': {'POSITION': pa, 'COLOR_0': ca, 'TEXCOORD_0': ua},
                                              'indices': ia, 'material': len(gl['materials']) - 1, 'mode': 4})
    for k in ('images', 'textures', 'samplers'):
        if not gl[k]:
            del gl[k]
    gl['accessors'] = accs
    gl['bufferViews'] = views
    blob = b''.join(bin_parts)
    gl['buffers'] = [{'byteLength': len(blob)}]
    j = json.dumps(gl, separators=(',', ':')).encode()
    j += b' ' * ((-len(j)) % 4)
    blob += b'\0' * ((-len(blob)) % 4)
    out = b'glTF' + struct.pack('<II', 2, 12 + 8 + len(j) + 8 + len(blob))
    out += struct.pack('<I', len(j)) + b'JSON' + j + struct.pack('<I', len(blob)) + b'BIN\0' + blob
    open(path, 'wb').write(out)
    return len(out)


def read_glb(path):
    """Parse back (for tests): -> (json, bin)."""
    b = open(path, 'rb').read()
    magic, ver, ln = struct.unpack_from('<4sII', b, 0)
    assert magic == b'glTF' and ver == 2 and ln == len(b), 'bad GLB header'
    jl, jt = struct.unpack_from('<I4s', b, 12)
    assert jt == b'JSON'
    j = json.loads(b[20:20 + jl])
    bl, bt = struct.unpack_from('<I4s', b, 20 + jl)
    assert bt == b'BIN\0'
    return j, b[28 + jl:28 + jl + bl]
