import struct


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


TEMPLATE = {'addr': 0x800AEFE0, 'sym': b'voice_play_3d_checked', 'ret': 'i'}
ENABLE = 0x8010FFC0
KIND_F = 102


def seeds(D):
    out = []
    for enable in (0, 1):
        for index in (-1, 0, 5, 0x7FFF):
            for pos in (0, 0x8014A258, 0x80819F00):
                for second in (0, 7):
                    f = [1.5, -2.0, 0.25, 100.0]
                    ret = (index * 3 + second + 11) & 0xFFFFFFFF
                    kids = []
                    if enable and index != -1:
                        k = D.kid(0x800AED64, [pos, second, 0, 0, 0, 0, index & 0xFFFFFFFF, 2, 9, 3], ret=ret)
                        for i in range(4):
                            k['args'][2 + i] = (KIND_F, fb(f[i]))
                        kids.append(k)
                    out.append({'args': [pos, second, ('f', fb(f[0])), ('f', fb(f[1])), ('f', fb(f[2])), ('f', fb(f[3])), index, 2, 9, 3],
                                'words': {ENABLE: enable << 24}, 'kids': kids})
    return out
