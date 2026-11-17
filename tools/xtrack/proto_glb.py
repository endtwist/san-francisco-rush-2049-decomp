#!/opt/homebrew/bin/python3.13
"""DEV-ONLY (RUSH_XTRACK prototype, not original): pack assets/arcade_cut/track8_sf/track8_sf.gltf
into one GLB for the app's GLB reader (RHLEModelLibrary.loadGLB), with the glTF -> N64 world
frame change baked in as a root node matrix: glTF (east, up, south) -> N64 (east, up, north) =
z mirror, feet both (references/arcade-and-dreamcast-editions.md phase 4, tools/xtrack/frames.py). Textures stay as
sibling files: a `textures` symlink is made next to the output.
    proto_glb.py [OUT.glb]      (default /tmp/xtrack-proto/track8_sf.glb)
"""
import json, os, struct, sys
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, 'assets/arcade_cut/track8_sf/track8_sf.gltf')
out = sys.argv[1] if len(sys.argv) > 1 else '/tmp/xtrack-proto/track8_sf.glb'
g = json.load(open(SRC))
binp = os.path.join(os.path.dirname(SRC), g['buffers'][0]['uri'])
blob = open(binp, 'rb').read()
g['buffers'] = [{'byteLength': len(blob)}]
sc = g['scenes'][g.get('scene', 0)]
g['nodes'].append({'name': 'XTRACK_ZMIRROR', 'matrix': [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1, 0, 0, 0, 0, 1], 'children': sc['nodes']})
sc['nodes'] = [len(g['nodes']) - 1]
js = json.dumps(g, separators=(',', ':')).encode()
js += b' ' * ((4 - len(js) % 4) % 4)
blob += b'\0' * ((4 - len(blob) % 4) % 4)
os.makedirs(os.path.dirname(out), exist_ok=True)
with open(out, 'wb') as f:
    f.write(struct.pack('<III', 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(blob)))
    f.write(struct.pack('<II', len(js), 0x4E4F534A)); f.write(js)
    f.write(struct.pack('<II', len(blob), 0x004E4942)); f.write(blob)
tl = os.path.join(os.path.dirname(out), 'textures')
if not os.path.exists(tl):
    os.symlink(os.path.join(os.path.dirname(SRC), 'textures'), tl)
print(out, os.path.getsize(out))
