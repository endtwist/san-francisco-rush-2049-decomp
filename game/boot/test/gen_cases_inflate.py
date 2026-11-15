#!/usr/bin/env python3
"""gen_cases_inflate.py OUTDIR [CASES]  (final pass lane A, docs/119)

Designed DEFLATE inputs for the oracle_boot targets of gamecore/boot/boot_inflate.c (the ROM's inflate, 0x80004D50..
0x800069FC). Writes the input streams to OUTDIR (generated at test time, never committed) and, with CASES, the case
lines (committed as test/cases_inflate.txt; regenerating them gives the same lines).

Inputs are made by a small DEFLATE encoder below (stored / fixed / dynamic blocks with chosen code lengths, so edge
cases are exact: empty and 65535-byte stored blocks, nlen mismatch, block type 3, lengths 3 / 258, distances 1..32768,
distance codes 30 / 31, a single distance code, incomplete and over-subscribed codes, repeat codes 16 / 17 / 18 at the
limits and past them, nl 286 / 287 / nd 30 / 31, truncated input that reaches the refill) plus Python zlib streams of
varied data (every level / strategy, full flushes for multi-block streams). The decoder state the ROM reaches inside
these runs is used as the entry state of the inner functions (oracle `pre=ENTRY:ADDR:N`), and the real RAM-path call
of the ghost2 session (dumps/fA/caps, emulator entry capture of 0x8000697C) is a base state.

Base dumps (both must be present, else the oracle SKIPs the line): ${DUMPS}/fA/caps/fA_ghost2_f8000697C_0.bin.gz (real
entry: results screen, heap live) and ${DUMPS}/m64ctl/c1.bin. Layout: src 0x80700000, dst 0x80740000.
"""
import os, random, sys, zlib

SRC, DST = 0x80700000, 0x80740000
CAP = '${DUMPS}/fA/caps/fA_ghost2_f8000697C_0.bin.gz'
C1 = '${DUMPS}/m64ctl/c1.bin'
DUMPS = (CAP, C1)
# the callees mipsi cannot run on these states, stubbed the same on both sides when the input runs out (refill):
# osRecvMesg 0x80007270 (a message is there: 0), osInvalDCache 0x800084E0, osPiStartDma 0x80008630 (all 6 logged arguments: a0..a3, sp+16, sp+20)
REFILL = 'stub=80007270:0/3,800084E0/2,80008630/6'

# ---------------------------------------------------------------------------------------------------- encoder
CPLENS = [3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258]
CPLEXT = [0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0]
CPDIST = [1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073,
          4097, 6145, 8193, 12289, 16385, 24577]
CPDEXT = [0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13]
BORDER = [16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15]


class Bits:
    def __init__(self):
        self.out, self.acc, self.n = bytearray(), 0, 0

    def put(self, v, n):
        self.acc |= (v & ((1 << n) - 1)) << self.n
        self.n += n
        while self.n >= 8:
            self.out.append(self.acc & 0xFF); self.acc >>= 8; self.n -= 8

    def huff(self, code, n):          # Huffman codes go MSB first
        self.put(int(format(code, '0%db' % n)[::-1], 2) if n else 0, n)

    def align(self):
        if self.n:
            self.put(0, 8 - self.n)

    def data(self, pad=b''):
        self.align()
        return bytes(self.out) + pad


def canon(lengths):
    """canonical codes for a length list (any lengths: over-subscribed / incomplete codes get some code anyway)"""
    mx = max(lengths + [0])
    cnt = [0] * (mx + 2)
    for l in lengths:
        if l: cnt[l] += 1
    code, nxt = 0, [0] * (mx + 2)
    for b in range(1, mx + 1):
        code = (code + cnt[b - 1]) << 1 if b > 1 else 0
        nxt[b] = code
    out = []
    for l in lengths:
        if l:
            out.append(nxt[l] & ((1 << l) - 1)); nxt[l] += 1
        else:
            out.append(0)
    return out


def huff_lengths(freq, maxlen=15):
    """Huffman code lengths for a frequency list (unused symbols 0), limited to maxlen; a single used symbol gets 1"""
    import heapq
    used = [i for i, f in enumerate(freq) if f]
    L = [0] * len(freq)
    if len(used) == 1:
        L[used[0]] = 1
        return L
    if not used:
        return L
    h = [(freq[i], i, (i,)) for i in used]
    heapq.heapify(h)
    k = len(freq)
    while len(h) > 1:
        a, b = heapq.heappop(h), heapq.heappop(h)
        for s in a[2] + b[2]:
            L[s] += 1
        heapq.heappush(h, (a[0] + b[0], k, a[2] + b[2])); k += 1
    if max(L) > maxlen:                    # limit: clamp, lengthen the shortest until Kraft <= 1, then shorten the
        L = [min(l, maxlen) for l in L]    # longest while the code stays within Kraft (a complete code again)
        K = lambda: sum(1 << (maxlen - l) for l in L if l)
        while K() > 1 << maxlen:
            i = min((l, i) for i, l in enumerate(L) if l and l < maxlen)[1]
            L[i] += 1
        changed = True
        while K() < 1 << maxlen and changed:
            changed = False
            for i in sorted((i for i, l in enumerate(L) if l > 1), key=lambda i: -L[i]):
                if K() + (1 << (maxlen - L[i])) <= 1 << maxlen:
                    L[i] -= 1; changed = True
                    break
    return L


def lz77(data, maxd=32768, maxl=258, minl=3):
    """greedy LZ77 with a hash chain: [('l', byte) | ('m', length, dist)]"""
    out, i, n, heads = [], 0, len(data), {}
    while i < n:
        best_l, best_d = 0, 0
        if i + minl <= n:
            key = data[i:i + 3]
            for j in reversed(heads.get(key, [])[-64:]):
                d = i - j
                if d > maxd:
                    break
                l = 0
                while l < maxl and i + l < n and data[j + l] == data[i + l]:
                    l += 1
                if l > best_l:
                    best_l, best_d = l, d
                    if l == maxl:
                        break
        if best_l >= minl:
            out.append(('m', best_l, best_d))
            for k in range(i, i + best_l):
                heads.setdefault(data[k:k + 3], []).append(k)
            i += best_l
        else:
            out.append(('l', data[i]))
            heads.setdefault(data[i:i + 3], []).append(i)
            i += 1
    return out


def lsym(l):
    for c in range(28, -1, -1):
        if l >= CPLENS[c]:
            return 257 + c, l - CPLENS[c], CPLEXT[c]


def dsym(d):
    for c in range(29, -1, -1):
        if d >= CPDIST[c]:
            return c, d - CPDIST[c], CPDEXT[c]


def put_syms(w, syms, lc, ll, dc, dl):
    for s in syms:
        if s[0] == 'l':
            w.huff(lc[s[1]], ll[s[1]])
        elif s[0] == 'raw':                 # an explicit literal/length symbol number (e.g. 286 / 287)
            w.huff(lc[s[1]], ll[s[1]])
        elif s[0] == 'rawd':                # an explicit distance symbol (e.g. 30 / 31) after a length
            sy, ex, n = lsym(3)
            w.huff(lc[sy], ll[sy])
            w.huff(dc[s[1]], dl[s[1]])
        else:
            sy, ex, n = lsym(s[1])
            w.huff(lc[sy], ll[sy]); w.put(ex, n)
            sy, ex, n = dsym(s[2])
            w.huff(dc[sy], dl[sy]); w.put(ex, n)
    w.huff(lc[256], ll[256])


def fixed_lengths():
    return [8] * 144 + [9] * 112 + [7] * 24 + [8] * 8, [5] * 32


def stored(w, data, final, nlen=None):
    w.put(final, 1); w.put(0, 2); w.align()
    w.put(len(data), 16); w.put((~len(data) & 0xFFFF) if nlen is None else nlen, 16)
    for b in data:
        w.put(b, 8)


def fixed(w, syms, final):
    w.put(final, 1); w.put(1, 2)
    ll, dl = fixed_lengths()
    put_syms(w, syms, canon(ll), ll, canon(dl), dl)


def dynamic(w, syms, final, ll=None, dl=None, rle=True, nl=None, nd=None, cl_override=None, clcodes=None, nb=None, tail=None):
    """a dynamic block: code lengths from the symbols unless given; the code-length sequence RLE-coded (16 / 17 /
    18) when rle; nl / nd / nb override the header counts (the sequence is still written for the real ones)"""
    if ll is None or dl is None:
        lf, df = [0] * 288, [0] * 30
        lf[256] = 1
        for s in syms:
            if s[0] == 'l':
                lf[s[1]] += 1
            elif s[0] == 'm':
                lf[lsym(s[1])[0]] += 1; df[dsym(s[2])[0]] += 1
        ll = ll or huff_lengths(lf[:286])
        dl = dl or (huff_lengths(df) if any(df) else [1] + [0] * 29)
    hl = max(257, max(i for i, l in enumerate(ll) if l) + 1) if nl is None else nl
    hd = max(1, max([i for i, l in enumerate(dl) if l] + [0]) + 1) if nd is None else nd
    seq = list(ll[:hl]) + [0] * max(0, hl - len(ll)) + list(dl[:hd]) + [0] * max(0, hd - len(dl))
    if clcodes is None:
        clcodes = []
        i = 0
        while i < len(seq):
            v = seq[i]; r = 1
            while i + r < len(seq) and seq[i + r] == v:
                r += 1
            if rle and v == 0 and r >= 11:
                k = min(r, 138); clcodes.append((18, k - 11, 7)); i += k
            elif rle and v == 0 and r >= 3:
                k = min(r, 10); clcodes.append((17, k - 3, 3)); i += k
            elif rle and r >= 4:
                clcodes.append((v, 0, 0)); k = min(r - 1, 6); clcodes.append((16, k - 3, 2)); i += 1 + k
            else:
                clcodes.append((v, 0, 0)); i += 1
    cf = [0] * 19
    for c, _, _ in clcodes:
        cf[c] += 1
    cll = cl_override or huff_lengths(cf, 7)
    ncl = max(4, max(i for i, s in enumerate(BORDER) if cll[s]) + 1) if nb is None else nb
    w.put(final, 1); w.put(2, 2)
    w.put(hl - 257, 5); w.put(hd - 1, 5); w.put(ncl - 4, 4)
    for i in range(ncl):
        w.put(cll[BORDER[i]], 3)
    clc = canon(cll)
    for c, ex, n in clcodes:
        w.huff(clc[c], cll[c]); w.put(ex, n)
    if tail is not None:                    # raw body bits instead of the symbols (invalid-code tests)
        for b in tail:
            w.put(b, 1)
        return
    put_syms(w, syms, canon(ll), ll, canon(dl), dl)


# ---------------------------------------------------------------------------------------------------- inputs
def corpus(rnd):
    text = (b'SAN FRANCISCO RUSH 2049 ' * 3 + b'the quick brown fox jumps over the lazy dog 0123456789\n') * 12
    return {
        'text': text,
        'zeros': bytes(4000),
        'rand': bytes(rnd.randrange(256) for _ in range(1500)),
        'ramp': bytes(i & 0xFF for i in range(3000)),
        'words': bytes(rnd.choice(b'ab') for _ in range(2500)),
        'mixed': bytes(rnd.choice([0, 0, 0, 1, 2, 0xFF, rnd.randrange(256)]) for _ in range(3000)),
    }


def streams():
    rnd = random.Random(2049)
    C = corpus(rnd)
    S = []                                     # (name, bytes, note, expected-ok)
    # stored
    for nm, d in (('st0', b''), ('st1', b'\x5a'), ('st_odd', bytes(range(77))), ('st_big', bytes(rnd.randrange(256) for _ in range(5000)))):
        w = Bits(); stored(w, d, 1); S.append((nm, w.data(), 'stored %d bytes' % len(d)))
    w = Bits(); stored(w, bytes(range(256)) * 255 + bytes(255), 1); S.append(('st_max', w.data(), 'stored 65535 bytes'))
    w = Bits(); stored(w, b'abc', 1, nlen=0x1234); S.append(('st_badnlen', w.data(), 'stored nlen != ~len: return 1'))
    w = Bits(); w.put(0, 1); w.put(0, 2); w.align(); w.put(3, 16); w.put(0xFFFC, 16); [w.put(b, 8) for b in b'xyz']
    stored(w, b'second', 1); S.append(('st_two', w.data(), 'two stored blocks'))
    # bad block type 3
    w = Bits(); w.put(1, 1); w.put(3, 2); S.append(('bt3', w.data(b'\0\0'), 'block type 3: return 1'))
    # fixed
    syms = lz77(C['text'])
    w = Bits(); fixed(w, syms, 1); S.append(('fx_text', w.data(), 'fixed, text'))
    w = Bits(); fixed(w, [('l', 65), ('m', 258, 1), ('m', 3, 1), ('m', 4, 2), ('m', 9, 8), ('m', 10, 9), ('l', 66), ('m', 30, 3)], 1)
    S.append(('fx_short', w.data(), 'fixed: dist 1 / 2 / 8 (byte loop), 9 (memcpy), len 3 / 258'))
    long = bytes(rnd.randrange(256) for _ in range(300)) * 3
    pre = bytes(rnd.randrange(256) for _ in range(32768))
    w = Bits(); fixed(w, [('l', b) for b in pre[:200]] + [('m', 200, 200), ('m', 258, 100)], 1)
    S.append(('fx_mid', w.data(), 'fixed: medium distances'))
    w = Bits(); fixed(w, [('l', b) for b in pre] + [('m', 258, 32768), ('m', 100, 24577), ('m', 3, 16385)], 1)
    S.append(('fx_far', w.data(), 'fixed: distance 32768, 13 extra bits'))
    w = Bits(); fixed(w, [('l', 1), ('raw', 286)], 1); S.append(('fx_286', w.data(b'\0\0\0\0'), 'fixed: symbol 286 (e 99): return 1'))
    w = Bits(); fixed(w, [('l', 1), ('rawd', 30)], 1); S.append(('fx_d30', w.data(b'\0\0\0\0'), 'fixed: distance 30 (e 99): return 1'))
    w = Bits(); fixed(w, [('l', 7)] * 3, 0); fixed(w, syms[:40], 0); stored(w, b'mid', 0); fixed(w, [('l', 9)], 1)
    S.append(('fx_multi', w.data(), 'fixed, fixed, stored, fixed'))
    # dynamic
    for nm in ('text', 'rand', 'ramp', 'words', 'mixed', 'zeros'):
        w = Bits(); dynamic(w, lz77(C[nm]), 1); S.append(('dy_' + nm, w.data(), 'dynamic, %s' % nm))
    w = Bits(); dynamic(w, lz77(C['text']), 1, rle=False); S.append(('dy_norle', w.data(), 'dynamic, lengths without 16/17/18'))
    one = [('l', 65)] * 20
    w = Bits(); dynamic(w, one, 1); S.append(('dy_onelit', w.data(), 'dynamic: one literal + EOB, one distance code'))
    w = Bits(); dynamic(w, [('l', 1), ('m', 5, 1)], 1, dl=[1] + [0] * 29); S.append(('dy_onedist', w.data(), 'single distance code (g == 1 incomplete: allowed)'))
    w = Bits(); dynamic(w, [('l', 1), ('m', 5, 1)], 1, dl=[2, 0, 2] + [0] * 27); S.append(('dy_incdist', w.data(), 'incomplete distance code: return 1'))
    w = Bits(); dynamic(w, [('l', 1), ('m', 5, 1)], 1, dl=[1, 1, 1] + [0] * 27); S.append(('dy_overdist', w.data(), 'over-subscribed distance code: return 2'))
    ll = huff_lengths([1] * 257); ll[0] = 1
    w = Bits(); dynamic(w, [('l', 1)], 1, ll=ll + [0] * 29, dl=[1] + [0] * 29); S.append(('dy_overlit', w.data(b'\0' * 8), 'over-subscribed literal code: return 2'))
    ll = [0] * 286; ll[65] = 1; ll[256] = 2
    w = Bits(); dynamic(w, [('l', 65)], 1, ll=ll, dl=[1] + [0] * 29); S.append(('dy_inclit', w.data(b'\0' * 8), 'incomplete literal code: return 1'))
    w = Bits(); dynamic(w, [('l', 1)], 1, nl=287); S.append(('dy_nl287', w.data(b'\0' * 8), 'nl 287: return 1'))
    w = Bits(); dynamic(w, [('l', 1)], 1, nd=31); S.append(('dy_nd31', w.data(b'\0' * 8), 'nd 31: return 1'))
    lf = [0] * 286; lf[256] = 1; lf[285] = 1; [lf.__setitem__(i, 3) for i in range(0, 256, 5)]
    ll2 = huff_lengths(lf); dl2 = huff_lengths([1] * 30)
    w = Bits(); dynamic(w, [('l', i) for i in range(0, 256, 5)] + [('m', 258, 5), ('m', 3, 1)] * 3, 1, ll=ll2, dl=dl2)
    S.append(('dy_full', w.data(), 'nl 286, nd 30, every distance code'))
    w = Bits(); dynamic(w, [('l', 1)], 1, nb=19); S.append(('dy_nb19', w.data(), '19 code-length codes'))
    # repeat codes at the limits / past them
    w = Bits(); ll3 = [0] * 286; ll3[1] = 1; ll3[256] = 1
    dynamic(w, [('l', 1)], 1, ll=ll3, dl=[1] + [0] * 29, clcodes=[(18, 0, 7), (0, 0, 0), (1, 0, 0)] + [(18, 127, 7), (18, 127, 7)] + [(18, 0, 7)])
    S.append(('dy_rep_over', w.data(b'\0' * 8), 'repeat 18 past nl+nd: return 1'))
    w = Bits(); dynamic(w, [('l', 1)], 1, ll=ll3, dl=[1] + [0] * 29, clcodes=[(0, 0, 0), (1, 0, 0)] + [(16, 3, 2)] * 70)
    S.append(('dy_rep16_over', w.data(b'\0' * 8), 'repeat 16 past the end: return 1'))
    w = Bits(); dynamic(w, [('l', 1)], 1, ll=ll3, dl=[1] + [0] * 29, clcodes=[(0, 0, 0), (1, 0, 0)] + [(17, 7, 3)] * 30)
    S.append(('dy_rep17_over', w.data(b'\0' * 8), 'repeat 17 past the end: return 1'))
    w = Bits(); dynamic(w, [('l', 1)], 1, cl_override=[3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3])
    S.append(('dy_clover', w.data(b'\0' * 8), 'over-subscribed code-length code: return 2'))
    w = Bits(); dynamic(w, [('l', 1)], 1, cl_override=[0] * 19, nb=4)
    S.append(('dy_clempty', w.data(b'\0' * 8), 'no code-length codes (c[0] == n)'))
    # single-code tables (g == 1 allowed incomplete): the unused slot is e 99 -> inflate_codes returns 1
    ll4 = [0] * 286; ll4[256] = 1
    w = Bits(); dynamic(w, [], 1, ll=ll4, dl=[1] + [0] * 29, tail=[1, 1, 1, 1]); S.append(('dy_lit99', w.data(b'\0' * 8), 'single literal code, unused slot: return 1'))
    ll5 = [0] * 286; ll5[256] = 2; ll5[257] = 2; ll5[65] = 1
    w = Bits(); dynamic(w, [], 1, ll=ll5, dl=[1] + [0] * 29, tail=[1, 1, 1, 1, 1, 1]); S.append(('dy_dist99', w.data(b'\0' * 8), 'single distance code, unused slot: return 1'))
    # skewed distance code (lengths to 15: 3-level tables, the double sub-table step and the back-up loop)
    dfq = [1 << min(i, 20) for i in range(30)]
    dls = huff_lengths(dfq)
    syms = [('l', (i * 7) & 0xFF) for i in range(64)] + [('m', 3 + (c % 20), CPDIST[c]) for c in range(30)] + [('m', 5, 1)] * 4
    w = Bits(); dynamic(w, syms, 1, dl=dls); S.append(('dy_skew', w.data(), 'distance code lengths up to %d' % max(dls)))
    llf = [1 << min(i // 10, 20) for i in range(286)]
    lls = huff_lengths(llf)
    syms2 = [('l', i) for i in range(0, 256, 3)] + [('m', 258, 1), ('m', 3, 1)]
    w = Bits(); dynamic(w, syms2, 1, ll=lls, dl=dls); S.append(('dy_skew2', w.data(), 'literal code lengths up to %d' % max(lls)))
    ll6 = [0] * 286; ll6[256] = 12; ll6[65] = 12; ll6[66] = 11
    w = Bits(); dynamic(w, [('l', 65)], 1, ll=ll6, dl=[1] + [0] * 29); S.append(('dy_inc12', w.data(b'\0' * 8), 'incomplete literal code, shortest 11 > lbits: return 1'))
    # dynamic multi-block mixes
    w = Bits(); dynamic(w, lz77(C['words']), 0); stored(w, b'S' * 10, 0); fixed(w, lz77(C['ramp'][:600]), 0); dynamic(w, lz77(C['mixed']), 1)
    S.append(('mix', w.data(), 'dynamic, stored, fixed, dynamic'))
    # zlib, raw deflate
    for nm, d in sorted(C.items()):
        for lvl, strat in ((9, zlib.Z_DEFAULT_STRATEGY), (1, zlib.Z_DEFAULT_STRATEGY), (6, zlib.Z_FIXED), (6, zlib.Z_HUFFMAN_ONLY), (6, zlib.Z_RLE)):
            co = zlib.compressobj(lvl, zlib.DEFLATED, -15, 9, strat)
            S.append(('z_%s_%d_%d' % (nm, lvl, strat), co.compress(d) + co.flush(), 'zlib level %d strategy %d, %s' % (lvl, strat, nm)))
    co = zlib.compressobj(6, zlib.DEFLATED, -15, 9)
    z = b''
    for k in range(4):
        z += co.compress(C['text'][k * 200:(k + 1) * 200]) + co.flush(zlib.Z_FULL_FLUSH)
    S.append(('z_flush', z + co.flush(), 'zlib with full flushes (empty stored blocks between)'))
    # truncated: the input ends inside a block, the decoder reads past the end -> refill (stubbed DMA)
    z = zlib.compress(C['text'], 9)[2:-4]
    S.append(('trunc', z[:len(z) // 2], 'truncated dynamic stream (refill)'))
    return S


def residues():
    """the bit count at a block's entry: a fixed block of j 9-bit literals (j = 0..15) before a dynamic / stored /
    fixed block moves the end of the header through every residue mod 16"""
    rnd = random.Random(7)
    t = bytes(rnd.choice(b'abcdef ') for _ in range(300))
    R = []
    for j in range(16):
        for kind in ('dy', 'st', 'fx'):
            w = Bits()
            fixed(w, [('l', 200)] * j, 0)
            if kind == 'dy':
                dynamic(w, lz77(t), 1)
            elif kind == 'st':
                stored(w, b'abc', 1)
            else:
                fixed(w, lz77(t)[:30], 1)
            R.append(('rs_%s_%02d' % (kind, j), w.data(), 'k residue %d before a %s block' % (j, kind)))
    # the same after a dynamic block whose EOB code is 1 bit and whose longest code is 9 bits (lbits): NEEDBITS(9)
    # before the EOB leaves up to 23 bits, so the bit count at the next block's entry reaches 16..20 (a stored block
    # then skips its first NEEDBITS); j literals 207 (9 bits each) move the residue
    ll = [0] * 286
    for sym, ln in ((256, 1), (200, 2), (201, 3), (202, 4), (203, 5), (204, 6), (205, 7), (206, 8), (207, 9), (208, 9)):
        ll[sym] = ln
    for j in range(16):
        for kind in ('dy', 'st', 'fx'):
            w = Bits()
            dynamic(w, [('l', 207)] * j, 0, ll=ll, dl=[1] + [0] * 29)
            if kind == 'dy':
                dynamic(w, lz77(t), 1)
            elif kind == 'st':
                stored(w, b'abc', 1)
            else:
                fixed(w, lz77(t)[:30], 1)
            R.append(('rd_%s_%02d' % (kind, j), w.data(), 'k residue %d (1-bit EOB, 9-bit lbits) before a %s block' % (j, kind)))
    return R


SPLIT = ('dy_text', 'dy_words', 'mix', 'fx_text', 'st_big', 'dy_skew', 'dy_skew2', 'z_mixed_9_0', 'st_two', 'fx_short')


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    S = streams() + residues()
    for nm, data, note in S:
        open(os.path.join(out, 'inf_%s.bin' % nm), 'wb').write(data)
    if len(sys.argv) < 3:
        return
    Lines = []
    L = ['# GENERATED by gamecore/boot/test/gen_cases_inflate.py (docs/119): the DEFLATE decoder, gamecore/boot/boot_inflate.c.',
         '# load= files are written by the generator into $BOOT_LOAD_DIR at test time (gamecore/boot/test.sh).',
         '# src 0x80700000, dst 0x80740000; ${DUMPS}/fA/caps: the ghost2 emulator entry capture of 0x8000697C.']
    L.append('inf_ram %s args=80218A78,654,8028FEA0  # the real call (results screen, 0x800CBE08)' % CAP)
    for d in DUMPS:
        for nm, data, note in S:
            n = len(data)
            ld = 'load=%08X:inf_%s.bin' % (SRC, nm)
            ra = 'args=%08X,%X,%08X' % (SRC, n, DST)
            stub = REFILL
            L.append('inf_ram %s %s %s %s  # %s' % (d, ld, ra, stub, note))
    # inner functions from ROM-made entry states (pre=), a subset of streams x both dumps x arrivals
    inner = [('inf_loop', '80006678', (1,)), ('inf_block', '800064D4', (1, 2, 3)), ('inf_stored', '8000595C', (1, 2)),
             ('inf_fixed', '80005B7C', (1, 2)), ('inf_dynamic', '80005D44', (1, 2)), ('inf_codes', '80005464', (1, 2, 3)),
             ('inf_build', '80004D98', (1, 2, 3, 4, 5)), ('inf_alloc', '80004D6C', (1, 2, 7)), ('inf_pool', '80004D50', (1,)),
             ('inf_refill', '800066D4', (1, 2))]
    for d in DUMPS:
        for nm, data, note in S:
            ld = 'load=%08X:inf_%s.bin' % (SRC, nm)
            ra = 'args=%08X,%X,%08X' % (SRC, len(data), DST)
            for tg, ad, ns in inner:
                for k in ns:
                    L.append('%s %s %s %s %s pre=8000697C:%s:%d  # %s, arrival %d' % (tg, d, ld, ra, REFILL, ad, k, note, k))
    # split streams: the first L bytes at src (len L), the rest in input buffer A (toggle 1): the decoder runs out of
    # input at every even offset of the head and continues through the refill exactly as on the cartridge path
    SD = dict((nm, data) for nm, data, note in S)
    for d in DUMPS:
        for nm in SPLIT:
            data = SD[nm]
            for cut in list(range(2, min(len(data) - 1, 72), 2)) + [x for x in (100, 160, 400, 1000, 1500) if x < len(data) - 1]:
                open(os.path.join(out, 'inf_%s_h%d.bin' % (nm, cut)), 'wb').write(data[:cut])
                open(os.path.join(out, 'inf_%s_t%d.bin' % (nm, cut)), 'wb').write(data[cut:cut + 0x1000])
                ld = 'load=%08X:inf_%s_h%d.bin;80084A50:inf_%s_t%d.bin' % (SRC, nm, cut, nm, cut)
                ra = 'args=%08X,%X,%08X' % (SRC, cut, DST)
                pk = 'poke=800354D4:4:1'
                tg = ['inf_ram'] + (['inf_block'] if cut <= 8 else [])
                pre = {'dy': ['inf_dynamic:80005D44:1', 'inf_codes:80005464:1'], 'mi': ['inf_dynamic:80005D44:1', 'inf_stored:8000595C:1', 'inf_fixed:80005B7C:1', 'inf_codes:80005464:1', 'inf_codes:80005464:3'],
                       'fx': ['inf_codes:80005464:1', 'inf_fixed:80005B7C:1'], 'st': ['inf_stored:8000595C:1', 'inf_stored:8000595C:2'], 'z_': ['inf_dynamic:80005D44:1', 'inf_codes:80005464:1']}[nm[:2]]
                Lines.append('inf_ram %s %s %s %s %s  # split %s at %d' % (d, ld, ra, pk, REFILL, nm, cut))
                for p in pre:
                    t2, ad, k = p.split(':')
                    Lines.append('%s %s %s %s %s %s pre=8000697C:%s:%s  # split %s at %d' % (t2, d, ld, ra, pk, REFILL, ad, k, nm, cut))
                for t2, k in (('inf_block', 1), ('inf_block', 2)) if cut <= 12 else ():
                    Lines.append('%s %s %s %s %s %s pre=8000697C:800064D4:%d  # split %s at %d' % (t2, d, ld, ra, pk, REFILL, k, nm, cut))
    # residue streams split inside the second block's header: the refill inside each NEEDBITS of block / dynamic /
    # stored (bit count small or large at the split)
    for d in DUMPS:
        for nm, data, note in S:
            if not nm.startswith(('rs_dy', 'rd_dy', 'rd_st', 'rs_st')):
                continue
            for cut in range(2, min(len(data) - 1, 40), 2):
                open(os.path.join(out, 'inf_%s_h%d.bin' % (nm, cut)), 'wb').write(data[:cut])
                open(os.path.join(out, 'inf_%s_t%d.bin' % (nm, cut)), 'wb').write(data[cut:cut + 0x1000])
                ld = 'load=%08X:inf_%s_h%d.bin;80084A50:inf_%s_t%d.bin' % (SRC, nm, cut, nm, cut)
                ra = 'args=%08X,%X,%08X' % (SRC, cut, DST)
                for t2, ad, k in (('inf_block', '800064D4', 2), (('inf_dynamic', '80005D44', 1) if '_dy' in nm else ('inf_stored', '8000595C', 1))):
                    Lines.append('%s %s %s %s poke=800354D4:4:1 %s pre=8000697C:%s:%d  # %s, split at %d' % (t2, d, ld, ra, REFILL, ad, k, note, cut))
    # residue family: every inner target at its first arrivals
    for d in DUMPS:
        for nm, data, note in S:
            if not nm.startswith(('rs_', 'rd_')):
                continue
            ld = 'load=%08X:inf_%s.bin' % (SRC, nm)
            ra = 'args=%08X,%X,%08X' % (SRC, len(data), DST)
            for t2, ad, k in (('inf_block', '800064D4', 2), ('inf_dynamic', '80005D44', 1), ('inf_stored', '8000595C', 1),
                              ('inf_fixed', '80005B7C', 2), ('inf_codes', '80005464', 2), ('inf_codes', '80005464', 1)):
                Lines.append('%s %s %s %s %s pre=8000697C:%s:%d  # %s' % (t2, d, ld, ra, REFILL, ad, k, note))
    # the pool directly
    for d in DUMPS:
        for base, size in ((0x80780000, 0x2EE0), (0, 0), (0x80123450, 0xFFFFFFFF)):
            Lines.append('inf_pool %s args=%08X,%X  # pool init' % (d, base, size))
        for used, n in ((0, 0x480), (0x4F0, 0x40), (0x123, 8), (0x2E00, 0x480)):
            Lines.append('inf_alloc %s poke=800354C4:4:80780000,800354C8:4:%X args=%X  # alloc %X at used %X' % (d, used, n, n, used))
    # designed globals at the loop's entry (applied before the pre-run, which does not touch them until the loop):
    # a stale bit buffer / count (the loop clears both), and a nonzero word just above the loop's frame (its e slot
    # must be read at sp+0x24 exactly)
    for d in DUMPS:
        for nm in ('fx_multi', 'mix', 'st_two', 'dy_text'):
            data = SD[nm]
            ld = 'load=%08X:inf_%s.bin' % (SRC, nm)
            ra = 'args=%08X,%X,%08X' % (SRC, len(data), DST)
            for pk in ('800354BC:4:DEADBEEF,800354C0:4:7', '800354BC:4:FFFFFFFF,800354C0:4:1F', '8083F6E0:4:FFFFFFFF'):
                Lines.append('inf_loop %s %s %s poke=%s %s pre=8000697C:80006678:1  # %s, designed loop entry' % (d, ld, ra, pk, REFILL, nm))
        for used in (0x1234, 0xFFFFFFFF):
            Lines.append('inf_pool %s poke=800354C8:4:%X args=80780000,2EE0  # pool init with a stale used count' % (d, used))
    # the refill's spin: the message arrives after 1 / 3 polls (osRecvMesg -1, -1, 0), both toggles
    for d in DUMPS:
        for tog in (0, 1):
            for seq in ('0', 'FFFFFFFF|0', 'FFFFFFFF|FFFFFFFF|FFFFFFFF|0'):
                L.append('inf_refill %s poke=800354D4:4:%X,800354D0:4:%X stub=80007270:%s/3,800084E0/2,80008630/6  # toggle %d, osRecvMesg %s'
                         % (d, tog, 0x00B0CB10, seq, tog, seq.replace('|', ' ')))
    open(sys.argv[2], 'w').write('\n'.join(L + Lines) + '\n')


if __name__ == '__main__':
    main()
