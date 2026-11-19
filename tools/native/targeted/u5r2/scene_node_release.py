TEMPLATE = {'addr': 0x80090228, 'sym': b'scene_node_release', 'ret': 'v'}
def seeds(D):
    out = []
    for node in (0, 1, -1, 7, 255, 32767, -32768, 0x12345):
        for fc in (0, 1, -1, 2, 0x10000):
            sn = ((node & 0xFFFF) ^ 0x8000) - 0x8000
            out.append({'args': [node, fc], 'words': {}, 'kids': [D.kid(0x80090088, [sn, fc, 0])]})
    return out
