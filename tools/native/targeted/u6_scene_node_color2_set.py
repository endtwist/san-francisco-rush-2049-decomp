"""Seeds for scene_node_color2_set (0x80092BC8), which no recorded session calls: copy the word at *src into offset 0x40 of scene node
`node` (68-byte records at 0x8012E700). Nodes at both ends of the pool and in the middle, words with the sign bit and the low bit set.
Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x80092BC8, 'sym': b'', 'ret': 'v'}

SRC = 0x80140100
SRC_STACK = 0x8081A000 + 0x40


def seeds(D):
    out = []
    for node in (0, 1, 17, 219, 599):     # 599: the last of the 600 records (models, 0x8012E700 .. 0x80138660, where hints_enabled starts)
        for v in (0, 1, 0x12345678, 0x80000000, 0xFFFFFFFF):
            out.append({'args': [node, SRC], 'words': {SRC: v}, 'kids': []})
    out.append({'args': [3, SRC_STACK], 'words': {SRC_STACK: 0xCAFE0001}, 'kids': []})        # a word of the caller's frame
    return out
