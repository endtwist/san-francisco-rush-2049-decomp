"""Seeds for text_strcat (0x800BE4F0): no session calls it. Entry only; the reference records the result (seed_cases.py).
Arguments: destination, source (N64 addresses in lang_data, a mapped byte block). Every pairing of one-byte and two-byte
(0xFF prefixed) strings, empty and non-empty, the 255 / 256 character edge of the widening buffer, overlapping buffers."""
TEMPLATE = {'addr': 0x800BE4F0, 'sym': b'text_strcat', 'ret': 'i', 'sp': 0x8081A000}
DST = 0x8019D600
SRC = 0x8019D900


def put(words, addr, data):
    data = bytes(data) + b'\0' * 8
    base = addr & ~3
    buf = bytearray(b'\0' * (addr - base)) + bytearray(data)
    while len(buf) % 4:
        buf.append(0)
    for i in range(0, len(buf), 4):
        words[base + i] = int.from_bytes(buf[i:i + 4], 'big')


def one(txt):
    return list(txt)


def two(txt):
    out = [0xFF]
    for c in txt:
        out += [0, c]
    return out


def seeds(D):
    out = []
    strs = {'e1': one(b''), 'a1': one(b'AB'), 'b1': one(b'xyz12'), 'e2': [0xFF], 'a2': two(b'AB'), 'b2': two(b'hello world'),
            'w2': [0xFF, 0x12, 0x34, 0x56, 0x78]}
    for dn, d in strs.items():
        for sn, s in strs.items():
            w = {}
            put(w, DST, d)
            put(w, SRC, s)
            out.append({'args': [DST, SRC], 'words': w, 'kids': []})
    for n in (254, 255, 256, 257):
        w = {}
        put(w, DST, [65 + i % 26 for i in range(n)])
        put(w, SRC, two(b'Q'))
        out.append({'args': [DST, SRC], 'words': w, 'kids': []})
    w = {}
    put(w, DST, one(b'abcdef'))
    put(w, DST + 3, one(b'xy'))
    out.append({'args': [DST, DST + 3], 'words': w, 'kids': []})
    w = {}
    put(w, DST, one(b'abc'))
    put(w, DST + 1, two(b'z'))
    out.append({'args': [DST, DST + 1], 'words': w, 'kids': []})
    return out
