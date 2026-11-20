"""Seed helpers for the units that run whole trees (gen_bitlen, build_tree, _tr_flush_block, deflate_slow): descriptors, static trees and a
Huffman heap as build_tree leaves it. Layered on dfl.py."""
import dfl
from dfl import S, OFF, put, fld

SDESC = 0x8011E9D4
STATIC_LTREE = 0x801249F0
STATIC_DTREE = 0x80124E70
ROWS = ((STATIC_LTREE, dfl.EXTRA_L, 257, 286, 15), (STATIC_DTREE, dfl.EXTRA_D, 0, 30, 15), (0, dfl.EXTRA_BL, 0, 19, 7))
TREE_AT = (S + OFF['dyn_ltree'], S + OFF['dyn_dtree'], S + OFF['bl_tree'])
DESC_AT = (S + OFF['l_desc'], S + OFF['d_desc'], S + OFF['bl_desc'])


def descriptors(w, max_len=None):
    """the three static descriptors (ROM data) and the state's tree_desc_s records; max_len: override the max_length of each"""
    for d, (tree, extra, base, elems, mx) in enumerate(ROWS):
        if max_len and max_len[d]:
            mx = max_len[d]
        for i, v in enumerate((tree, extra, base, elems, mx)):
            w[SDESC + 20 * d + 4 * i] = v
        w[DESC_AT[d]] = TREE_AT[d]
        w[DESC_AT[d] + 8] = SDESC + 20 * d


def static_trees(w):
    for n in range(288):
        put(w, STATIC_LTREE + 4 * n + 2, 8 if n <= 143 else 9 if n <= 255 else 7 if n <= 279 else 8, 2)
    for n in range(30):
        put(w, STATIC_DTREE + 4 * n + 2, 5, 2)


def _pq(heap, hl, depth, freq, k):
    def smaller(n, m):
        return freq[n] < freq[m] or (freq[n] == freq[m] and depth[n] <= depth[m])
    v = heap[k]
    j = k << 1
    while j <= hl:
        if j < hl and smaller(heap[j + 1], heap[j]):
            j += 1
        if smaller(v, heap[j]):
            break
        heap[k] = heap[j]
        k = j
        j <<= 1
    heap[k] = v


def huffman(freqs, elems):
    """build_tree up to gen_bitlen: dict(freq, dad, depth, heap, heap_len, heap_max, max_code, forced)"""
    freq = dict(enumerate(freqs[:elems]))
    dad = {}
    depth = {}
    heap = [0] * 600
    hl = 0
    hm = 573
    max_code = -1
    for n in range(elems):
        if freq[n] != 0:
            hl += 1
            heap[hl] = max_code = n
            depth[n] = 0
        else:
            dad[n] = 0
    forced = []
    while hl < 2:
        hl += 1
        if max_code < 2:
            max_code += 1
            node = max_code
        else:
            node = 0
        heap[hl] = node
        freq[node] = 1
        depth[node] = 0
        forced.append(node)
    for n in range(hl // 2, 0, -1):
        _pq(heap, hl, depth, freq, n)
    node = elems
    while True:
        n = heap[1]
        heap[1] = heap[hl]
        hl -= 1
        _pq(heap, hl, depth, freq, 1)
        m = heap[1]
        hm -= 1
        heap[hm] = n
        hm -= 1
        heap[hm] = m
        freq[node] = (freq[n] + freq[m]) & 0xFFFF
        depth[node] = max(depth[n], depth[m]) + 1
        dad[n] = dad[m] = node
        heap[1] = node
        node += 1
        _pq(heap, hl, depth, freq, 1)
        if hl < 2:
            break
    hm -= 1
    heap[hm] = heap[1]
    return dict(freq=freq, dad=dad, depth=depth, heap=heap, heap_len=hl, heap_max=hm, max_code=max_code, forced=forced)


def put_heap_state(w, h, tree):
    """the tree words (freq, dad), depth, heap and counters of a huffman() result"""
    for n, f in h['freq'].items():
        put(w, tree + 4 * n, f, 2)
    for n, d in h['dad'].items():
        put(w, tree + 4 * n + 2, d, 2)
    for n, d in h['depth'].items():
        put(w, S + OFF['depth'] + n, d, 1)
    for i in range(h['heap_max'], 573):
        put(w, S + OFF['heap'] + 4 * i, h['heap'][i])
    fld(w, 'heap_len', h['heap_len'])
    fld(w, 'heap_max', h['heap_max'])


def random_freqs(rng, elems, mode):
    """frequency patterns: sparse (0, 1, 2 symbols force nodes), dense, skewed, flat"""
    if mode == 'none':
        return [0] * elems
    if mode == 'one':
        f = [0] * elems
        f[rng.randrange(elems)] = rng.randint(1, 9)
        return f
    if mode == 'two':
        f = [0] * elems
        for i in rng.sample(range(elems), 2):
            f[i] = rng.randint(1, 9)
        return f
    if mode == 'sparse':
        return [rng.randint(1, 50) if rng.random() < 0.15 else 0 for _ in range(elems)]
    if mode == 'dense':
        return [rng.randint(1, 30) for _ in range(elems)]
    if mode == 'skew':
        return [max(0, int(rng.expovariate(0.04))) for _ in range(elems)]
    if mode == 'flat':
        return [3] * elems
    if mode == 'fib':
        a, b = 1, 1
        f = []
        for i in range(elems):
            f.append(min(a, 0xFFFF) if i < 22 else 0)
            a, b = b, a + b
        rng.shuffle(f)
        return f
    return [rng.randint(0, 5000) for _ in range(elems)]


def static_trees_full(w):
    """static_ltree / static_dtree as tr_static_init leaves them: lengths and the canonical reversed codes"""
    lens = [8 if n <= 143 else 9 if n <= 255 else 7 if n <= 279 else 8 for n in range(288)]
    bl_count = [0] * 16
    for ln in lens:
        bl_count[ln] += 1
    nxt = [0] * 16
    code = 0
    for bits in range(1, 16):
        code = (code + bl_count[bits - 1]) << 1 & 0xFFFF
        nxt[bits] = code
    for n in range(288):
        ln = lens[n]
        c = nxt[ln]
        nxt[ln] += 1
        r = 0
        for _ in range(ln):
            r = (r << 1) | (c & 1)
            c >>= 1
        put(w, STATIC_LTREE + 4 * n, r, 2)
        put(w, STATIC_LTREE + 4 * n + 2, ln, 2)
    for n in range(30):
        r = int(format(n, '05b')[::-1], 2)
        put(w, STATIC_DTREE + 4 * n, r, 2)
        put(w, STATIC_DTREE + 4 * n + 2, 5, 2)


CONFIG = {4: (4, 4, 16, 16), 5: (8, 16, 32, 32), 6: (8, 16, 128, 128), 7: (8, 32, 128, 256), 8: (32, 128, 258, 1024), 9: (32, 258, 258, 4096)}
CONFIG_AT = 0x8011E838


def deflate_state(w, rng, data, level, avail_out, mem_level=4, wbits=10):
    """the state deflate_mem leaves for deflate_slow (after _tr_init and lm_init) with `data` as the input"""
    wsize = 1 << wbits
    hbits = mem_level + 7
    hsize = 1 << hbits
    lit = 1 << (mem_level + 6)
    for lvl, row in CONFIG.items():
        for k, v in enumerate(row):
            put(w, CONFIG_AT + 8 * lvl + 2 * k, v, 2)
    good, lazy, nice, chain = CONFIG[level]
    for name, v in (('strm', dfl.STRM), ('pending_buf', dfl.PEND), ('pending_out', dfl.PEND), ('pending', 0), ('w_size', wsize), ('w_bits', wbits),
                    ('w_mask', wsize - 1), ('window', dfl.WIN), ('window_size', 2 * wsize), ('prev', dfl.PREV), ('head', dfl.HEAD), ('ins_h', 0),
                    ('hash_size', hsize), ('hash_bits', hbits), ('hash_mask', hsize - 1), ('hash_shift', (hbits + 2) // 3), ('block_start', 0),
                    ('match_length', 2), ('prev_match', 0), ('match_available', 0), ('strstart', 0), ('match_start', 0), ('lookahead', 0),
                    ('prev_length', 2), ('max_chain_length', chain), ('max_lazy_match', lazy), ('level', level), ('good_match', good),
                    ('nice_match', nice), ('l_buf', dfl.PEND + 3 * lit), ('lit_bufsize', lit), ('last_lit', 0), ('d_buf', dfl.PEND + lit),
                    ('opt_len', 0), ('static_len', 0), ('compressed_len', 0), ('matches', 0), ('last_eob_len', 8), ('bi_valid', 0)):
        fld(w, name, v)
    fld(w, 'bi_buf', 0, 2)
    for n in range(573):
        put(w, S + OFF['dyn_ltree'] + 4 * n, 0, 4)
    for n in range(61):
        put(w, S + OFF['dyn_dtree'] + 4 * n, 0, 4)
    for n in range(39):
        put(w, S + OFF['bl_tree'] + 4 * n, 0, 4)
    put(w, S + OFF['dyn_ltree'] + 4 * 256, 1, 2)
    descriptors(w)
    static_trees_full(w)
    dfl.zlib_tables(w)
    for i in range(hsize):
        put(w, dfl.HEAD + 2 * i, 0, 2)
    for i in range(wsize):
        put(w, dfl.PREV + 2 * i, 0, 2)
    for a in range(dfl.WIN, dfl.WIN + 2 * wsize, 4):
        w[a] = rng.randint(0, 0xFFFFFFFF)
    for i, v in enumerate((dfl.INB, len(data), 0, dfl.OUTB, avail_out, 0, S)):
        w[dfl.STRM + 4 * i] = v
    for i, b in enumerate(data):
        put(w, dfl.INB + i, b, 1)
    for a in range(dfl.OUTB, dfl.OUTB + min(avail_out, 8192) + 4, 4):
        w[a] = rng.randint(0, 0xFFFFFFFF)


def input_data(rng, mode, n):
    if mode == 'zeros':
        return [0] * n
    if mode == 'random':
        return [rng.randint(0, 255) for _ in range(n)]
    if mode == 'periodic':
        pat = [rng.randint(0, 255) for _ in range(rng.randint(2, 12))]
        return [pat[i % len(pat)] for i in range(n)]
    words = [[rng.randint(97, 122) for _ in range(rng.randint(2, 9))] for _ in range(12)]
    out = []
    while len(out) < n:
        out += rng.choice(words) + [32]
    return out[:n]
