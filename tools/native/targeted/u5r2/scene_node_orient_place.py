import struct


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


TEMPLATE = {'addr': 0x8008B640, 'sym': b'scene_node_orient_place', 'ret': 'v'}
MODELS = 0x8012E700
POOL = 0x8015F740
DEFAULT_DIR = 0x801141C8
MINLEN = 0x80123888


def seeds(D):
    out = []
    dirs = ((1.0, 2.0, 3.0), (0.0, 1.0, 0.0), (0.0, 0.0, 0.0), (0.005, 3.0, 0.005), (-4.0, 0.5, 2.0), (0.0, -2.0, 0.0), (1e-5, 7.0, 0.0))
    for idx, k in ((0, 0), (3, 5), (12, 130)):
        for d in dirs:
            for n in ((0.0, 0.0, 0.0), (9.0, -8.0, 7.0)):
                xf = POOL + 48 * k
                w = {MODELS + 68 * idx + 8: xf, DEFAULT_DIR: fb(0.0), DEFAULT_DIR + 4: fb(1.0), DEFAULT_DIR + 8: fb(0.0), MINLEN: fb(1e-8)}
                for i in range(12):
                    w[xf + 4 * i] = fb(0.5 + i)
                out.append({'args': [idx, ('f', fb(d[0])), ('f', fb(d[1])), ('f', fb(d[2])), ('f', fb(n[0])), ('f', fb(n[1])), ('f', fb(n[2]))],
                            'words': w, 'kids': []})
    return out
