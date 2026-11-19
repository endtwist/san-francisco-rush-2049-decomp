import struct


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


TEMPLATE = {'addr': 0x800C0294, 'sym': b'movcoll_translate', 'ret': 'v'}
ITEMS_PTR = 0x801525EC
COUNT = 0x8015267C
VERTS_PTR = 0x8015201C
ITEMS = 0x8019D900
VERTS = 0x8019D500   # inside lang_data, a byte array: the one place a word the function writes is a state member (road data is not in the model)
OFF = 0x80819F00


def vert_words(x, y, z, fx, fy, fz):
    frac = ((fx & 31) << 10) | ((fy & 31) << 5) | (fz & 31)
    return ((x & 0xFFFF) << 16) | (y & 0xFFFF), ((z & 0xFFFF) << 16) | frac


def seeds(D):
    out = []
    verts = [(100, -200, 300, 3, 17, 31), (-1, -1, -1, 0, 0, 0), (32767, 5, -32768, 31, 31, 31), (0, 0, 0, 16, 16, 16), (7, -8, 9, 1, 2, 3)]
    offs = ((0.0, 0.0, 0.0), (1.0, -1.0, 0.5), (-0.015, 0.015, -0.0156), (0.5, 0.5, 0.5), (-3.25, 2.75, -0.01), (0.0156, 0.0, -0.0156))
    for n_items, ids in ((3, (5, 7, 5)), (1, (9,)), (4, (5, 5, 6, 5))):
        for ident in (5, 9, 0, 6):
            for off in offs:
                w = {ITEMS_PTR: ITEMS, VERTS_PTR: VERTS, COUNT: n_items << 16}
                for i in range(n_items):
                    base = ITEMS + 32 * i
                    w[base] = (ids[i] << 16) | 0x1234
                    w[base + 20] = 0xABCD0000 | (i % 5)
                for j, v in enumerate(verts):
                    a, b = vert_words(*v)
                    w[VERTS + 8 * j] = a
                    w[VERTS + 8 * j + 4] = b
                for k in range(3):
                    w[OFF + 4 * k] = fb(off[k])
                out.append({'args': [ident, OFF], 'words': w, 'kids': []})
    return out
