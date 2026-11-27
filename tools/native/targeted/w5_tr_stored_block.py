"""Seeds for _tr_stored_block (0x800A8D9C), which no recorded session calls: the deflate of a ghost save (coverage session ghost_save) flushes its one
block with no window to copy (_tr_flush_block's buf is NULL), so the stored path is never taken. Each seed is the state of that recorded _tr_flush_block
call (read from $DC_CASES/*/800A99C8.dcc; nothing of it is copied into the repository): the deflate state at its address, its pending buffer, with
the block to store at 0x803B0000 + 0, 1 or 3 in the default heap, below the state (the recording reads neither the window pointer nor its bytes:
fixed pseudo-random bytes), and for every boundary of send_bits and bi_windup: bi_valid 0, 1, 8, 13, 14, 15 and 16 (the 3-bit header fits, fills or spills
the 16-bit buffer; the windup writes no byte, one or two) with bi_buf's low bits set, eof 0 and 1, stored lengths 0, 1, 2, 7, 64, 255, 256 and 1000
(the length and its complement over a byte boundary), and the pending count at the recording's value and at 0 (the copy stays inside the pending
buffer: pending + 5 + len below 4 * lit_bufsize, the buffer zlib's deflateInit2 allocates; lit_bufsize is d_buf - pending_buf, 1024 in the recording,
where l_buf = pending_buf + 3 * lit_bufsize). The call made is bi_windup (0x800A8174). Entry only; the
reference records the result (seed_cases.py)."""
import glob
import os
import random

TEMPLATE = {'addr': 0x800A8D9C, 'sym': b'_tr_stored_block', 'ret': 'v', 'sp': 0x8081A000}
BI_WINDUP = 0x800A8174
FLUSH = 0x800A99C8
OFF_PENDING_BUF, OFF_PENDING, OFF_D_BUF = 4, 12, 5768
BLOCK = 0x803B0000
OFF_BI_BUF, OFF_BI_VALID = 5792, 5796


def phys(a):
    return a & 0x1FFFFFFF


def word(w, addr):
    return w.get(phys(addr) & ~3, 0)


def put8(w, addr, v):
    k = phys(addr) & ~3
    sh = (3 - (addr & 3)) * 8
    w[k] = (w.get(k, 0) & ~(0xFF << sh) | (v & 0xFF) << sh) & 0xFFFFFFFF


def seeds(D):
    cases = os.environ.get('DC_CASES', '/tmp/native-cases')
    rng = random.Random(2049)
    out = []
    for f in sorted(glob.glob(os.path.join(cases, '*', '%08X.dcc' % FLUSH))):
        for c in D.read(f):
            s = c['args'][0][1]
            base = {phys(a): e for a, e, x in c['w']}
            lit = word(base, s + OFF_D_BUF) - word(base, s + OFF_PENDING_BUF)
            pend0 = word(base, s + OFF_PENDING)
            if not 0 < lit < 0x10000:
                continue
            for length in (0, 1, 2, 7, 64, 255, 256, 1000):
                for pend in sorted({pend0, 0}):
                    if pend + 5 + length >= 4 * lit:
                        continue
                    for valid in (0, 1, 8, 13, 14, 15, 16):
                        for eof in (0, 1):
                            for skew in ((0, 1, 3) if valid in (0, 13) else (0,)):
                                w = dict(base)
                                buf = BLOCK + skew
                                for i in range(length):
                                    a = buf + i
                                    if phys(a) & ~3 not in base:
                                        put8(w, a, rng.randrange(256))
                                w[phys(s + OFF_PENDING)] = pend
                                w[phys(s + OFF_BI_VALID)] = valid
                                bits = rng.randrange(1 << valid) if valid else 0
                                w[phys(s + OFF_BI_BUF)] = (bits << 16) | (word(base, s + OFF_BI_BUF) & 0xFFFF)
                                out.append({'args': [s, buf, length, eof], 'words': w, 'kids': [D.kid(BI_WINDUP, [s], 0)]})
    return out
