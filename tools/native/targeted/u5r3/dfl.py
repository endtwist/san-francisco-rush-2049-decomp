"""Seed helpers for the deflate units (game/inflate), round 3 U5.

The state is the 5800-byte internal_state at S; words are physical-address -> big-endian value as the game reads a u32 (the keys of
`words` in seed_cases specs). Offsets are the ones of tools/native/heap_types.spec (`internal_state`).
"""
import random

S = 0x80420000          # internal_state
STRM = 0x80422000       # z_stream (7 words: next_in, avail_in, total_in, next_out, avail_out, total_out, state)
WIN = 0x80430000        # window
PREV = 0x80438000
HEAD = 0x80440000
PEND = 0x80448000       # pending_buf (overlay)
OUTB = 0x80450000       # strm.next_out buffer
INB = 0x80458000        # strm.next_in buffer
TBL = 0x80460000        # scratch tables

OFF = dict(strm=0, pending_buf=4, pending_out=8, pending=12, w_size=20, w_bits=24, w_mask=28, window=32, window_size=36, prev=40,
           head=44, ins_h=48, hash_size=52, hash_bits=56, hash_mask=60, hash_shift=64, block_start=68, match_length=72, prev_match=76,
           match_available=80, strstart=84, match_start=88, lookahead=92, prev_length=96, max_chain_length=100, max_lazy_match=104,
           level=108, good_match=112, nice_match=116, dyn_ltree=120, dyn_dtree=2412, bl_tree=2656, l_desc=2812, d_desc=2824,
           bl_desc=2836, bl_count=2848, heap=2880, heap_len=5172, heap_max=5176, depth=5180, l_buf=5756, lit_bufsize=5760,
           last_lit=5764, d_buf=5768, opt_len=5772, static_len=5776, compressed_len=5780, matches=5784, last_eob_len=5788,
           bi_buf=5792, bi_valid=5796)


def put(w, addr, v, width=4):
    """store a value of `width` bytes at addr in the word dict (big-endian as the game reads it)"""
    v &= (1 << (8 * width)) - 1
    for i in range(width):
        a = addr + i
        b = (v >> (8 * (width - 1 - i))) & 0xFF
        wa = a & ~3
        sh = 24 - 8 * (a & 3)
        cur = w.get(wa, 0)
        w[wa] = (cur & ~(0xFF << sh) & 0xFFFFFFFF) | (b << sh)


def get(w, addr, width=4):
    v = 0
    for i in range(width):
        a = addr + i
        v = (v << 8) | ((w.get(a & ~3, 0) >> (24 - 8 * (a & 3))) & 0xFF)
    return v


def fld(w, name, v, width=4):
    put(w, S + OFF[name], v, width)


def rand_words(w, base, nbytes, rng, lo=0, hi=0xFFFFFFFF):
    for a in range(base, base + nbytes, 4):
        w[a] = rng.randint(lo, hi)


def state(rng, trees='rand'):
    """a state with every word random (the unit sets what it reads), pointers null"""
    w = {}
    rand_words(w, S, 5800, rng)
    for n in ('strm', 'pending_buf', 'pending_out', 'window', 'prev', 'head', 'l_buf', 'd_buf'):
        fld(w, n, 0)
    for n in ('l_desc', 'd_desc', 'bl_desc'):
        for k in (0, 8):
            put(w, S + OFF[n] + k, 0)
    return w
