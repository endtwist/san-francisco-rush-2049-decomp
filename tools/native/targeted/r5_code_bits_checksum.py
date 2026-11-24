"""Seeds for code_bits_checksum (0x800DC120): no session calls it. The circuit-code bit stream: data bit count (u16 at 0x801170EC), checksum width (u16
at 0x801170F0), the 32-byte buffer at 0x8012E618. Widths 0 (returns 0 at once, with bits set), 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31 and 33 (the shift
count is taken modulo 32: 33 acts as 1), 0x8002 (as 2); width 32 only on a zero buffer (shift count 0 never ends for a set bit). Data bit counts 0, 1,
7, 8, 9, 15, 16, 17, 31, 32, 33, 100, 255 and 256 (the whole buffer), over buffers with all bits set, none, one bit, alternating bits, a pattern and
a bit set just past the counted ones (it must not be summed). Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800DC120, 'sym': b'code_bits_checksum', 'ret': 'i', 'sp': 0x8081A000}
LEN, CHK, BUF = 0x801170EC, 0x801170F0, 0x8012E618


def buf_words(data):
    return {BUF + 4 * i: int.from_bytes(bytes(data[4 * i:4 * i + 4]), 'big') for i in range(8)}


def seed(n, width, data):
    w = {LEN: (n & 0xFFFF) << 16, CHK: (width & 0xFFFF) << 16}
    w.update(buf_words(data))
    return {'args': [], 'words': w}


def seeds(_):
    out = []
    full = [0xFF] * 32
    zero = [0] * 32
    pattern = [(0x9E * (i + 1) + 0x37 * i * i) & 0xFF for i in range(32)]
    alt_a = [0x55] * 32
    alt_b = [0xAA] * 32
    for width in (0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 33, 0x8002):
        for n in (0, 1, 7, 8, 9, 15, 16, 17, 31, 32, 33, 100, 255, 256):
            for data in (full, pattern, alt_a, alt_b):
                out.append(seed(n, width, data))
        for n in (1, 256):
            out.append(seed(n, width, zero))
    for n in (0, 1, 8, 33, 256):
        out.append(seed(n, 32, zero))
    # a single bit set, at every position of a few bytes, and a bit just beyond the counted length
    for bit in (0, 1, 2, 3, 4, 5, 6, 7, 8, 15, 63, 127, 128, 255):
        d = [0] * 32
        d[bit >> 3] = 1 << (bit & 7)
        for width in (1, 3, 8):
            for n in (bit, bit + 1, bit + 2):
                if n <= 256:
                    out.append(seed(n, width, d))
    return out
