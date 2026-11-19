TEMPLATE = {'addr': 0x800AB70C, 'sym': b'scene_node_create_for_views', 'ret': 'i'}
def s16(x): return ((x & 0xFFFF) ^ 0x8000) - 0x8000
def seeds(D):
    out = []
    for parent, model in ((0, 0), (5, 9), (-1, 0x1234)):
        for view in (0, 1, 3, -1, 0x7FFF, 0x12):
            for mask in (0, 1, 0xF, -1, 0x12345, 0x8000):
                for flags in (0, 0xF, 0x100, 0x80000000):
                    ret = (parent * 31 + model + mask + flags) & 0xFFFFFFFF
                    out.append({'args': [parent, model, view, mask, flags], 'words': {},
                                'kids': [D.kid(0x8008E26C, [parent, model, s16(mask), ((s16(view) << 8) ^ 3840) | flags], ret=ret)]})
    return out
