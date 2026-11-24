"""Seeds for view_fog_get (0x800A7428): no session calls it. The fog range (u16 at +0x40 and +0x42) and the colour (bytes +0x44 to +0x47) of
view_projections[view] (0x8017A510, 72 bytes each) copied to six output pointers in the caller's frame (0x8081A100 on): near and far clip in one word
(halfwords 0 and 2) or in two, the colour bytes in one word (bytes 0 to 3, in order and in other orders) or spread over words; the destination words
hold junk the call must leave except for the stored bytes. Views 0 to 3 (a view outside the table is a fault) with distinct values per view and
neighbouring fields of the record set to junk; fog values 0, 1, 0x7FFF, 0x8000 and 0xFFFF, colour bytes 0, 1, 0x7F, 0x80, 0xFF. Entry only; the reference
records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800A7428, 'sym': b'view_fog_get', 'ret': 'v', 'sp': 0x8081A000}
VIEWS, STRIDE = 0x8017A510, 72
OUT = 0x8081A100


def view_words(v, near, far, rgba):
    b = VIEWS + STRIDE * v
    return {b + 0x3C: 0x40000000 + v, b + 0x40: (near << 16) | far, b + 0x44: int.from_bytes(bytes(rgba), 'big'),
            b + 0x38: 0x11111111 * (v + 1)}


def seed(view, vals, ptrs, junk=0xA5A5A5A5):
    """vals: near, far, rgba per view (list of 4); ptrs: the six output addresses"""
    w = {}
    for v in range(4):
        n, f, c = vals[v]
        w.update(view_words(v, n, f, c))
    for a in set(p & ~3 for p in ptrs):
        w[a] = junk
    return {'args': list(ptrs) + [view], 'words': w}


def seeds(_):
    out = []
    vals = [(100 + 1000 * v, 200 + 1000 * v, (v * 16 + 1, v * 16 + 2, v * 16 + 3, v * 16 + 4)) for v in range(4)]
    layouts = {
        'packed': (OUT, OUT + 2, OUT + 4, OUT + 5, OUT + 6, OUT + 7),
        'split': (OUT, OUT + 0x10, OUT + 0x20, OUT + 0x30, OUT + 0x40, OUT + 0x50),
        'swapped': (OUT + 2, OUT, OUT + 7, OUT + 6, OUT + 5, OUT + 4),
        'odd': (OUT + 0x12, OUT + 0x10, OUT + 0x21, OUT + 0x22, OUT + 0x23, OUT + 0x20),
    }
    for view in range(4):
        for name, p in layouts.items():
            out.append(seed(view, vals, p))
    edge = [0, 1, 0x7FFF, 0x8000, 0xFFFF]
    cb = [0, 1, 0x7F, 0x80, 0xFF]
    for i, n in enumerate(edge):
        for j, f in enumerate(edge):
            c = (cb[i], cb[j], cb[(i + j) % 5], cb[(i + 2 * j) % 5])
            vv = [(n, f, c)] * 4
            vv[(i + j) % 4] = (n ^ 0xFFFF, f ^ 0xFFFF, tuple(x ^ 0xFF for x in c))
            out.append(seed((i + j) % 4, vv, layouts['packed'], junk=0x5A5A5A5A))
            out.append(seed((i * 3 + j) % 4, vv, layouts['split'], junk=0))
    return out
