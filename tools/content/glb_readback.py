#!/opt/homebrew/bin/python3.13
"""Validate a GLB by decoding it back (positions, UVs, colours, embedded PNG
textures, samplers) and rendering it with the same rasterizer as the JSON
mesh (right-handed, so no mirror). usage: glb_readback.py <glb> <out.png> --cam ex ey ez tx ty tz [--fov F]"""
import sys, os, io, json, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
import glb, render

INV_WRAP = {10497: 0, 33648: 1, 33071: 2}


def load(path):
    j, b = glb.read_glb(path)
    def acc(i):
        a = j['accessors'][i]
        v = j['bufferViews'][a['bufferView']]
        n = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]
        dt = {5126: np.float32, 5123: np.uint16, 5125: np.uint32}[a['componentType']]
        return np.frombuffer(b, dt, a['count'] * n, v['byteOffset']).reshape(a['count'], n)
    tris, tex = [], {}
    for p in j['meshes'][0]['primitives']:
        mat = j['materials'][p['material']]
        P, C, UV, I = acc(p['attributes']['POSITION']), acc(p['attributes']['COLOR_0']), acc(p['attributes']['TEXCOORD_0']), acc(p['indices'])[:, 0]
        key = None
        w = h = 1
        if 'baseColorTexture' in mat['pbrMetallicRoughness']:
            t = j['textures'][mat['pbrMetallicRoughness']['baseColorTexture']['index']]
            img = j['images'][t['source']]
            bv = j['bufferViews'][img['bufferView']]
            im = Image.open(io.BytesIO(b[bv['byteOffset']:bv['byteOffset'] + bv['byteLength']])).convert('RGBA')
            w, h = im.size
            s = j['samplers'][t['sampler']]
            key = mat['name']
            tex[key] = (np.asarray(im, np.float32) / 255.0, INV_WRAP[s['wrapS']], INV_WRAP[s['wrapT']])
        for k in range(0, len(I), 3):
            ids = I[k:k + 3]
            tris.append({'p': P[ids].tolist(), 'c': (C[ids] * 255).tolist(),
                         'uv': (UV[ids] * np.array([w * 32, h * 32])).tolist(), 'tex': key})
    return {'triangles': tris}, tex


if __name__ == '__main__':
    a = sys.argv
    mesh, tex = load(a[1])
    i = a.index('--cam')
    v = list(map(float, a[i + 1:i + 7]))
    fov = float(a[a.index('--fov') + 1]) if '--fov' in a else 60.0
    render.render(mesh, None, tex, 640, 480, cam=(v[:3], v[3:]), fov=fov, mirror_z=False).save(a[2])
