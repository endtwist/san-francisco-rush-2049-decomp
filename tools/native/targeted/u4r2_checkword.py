"""Seeds for checkword (0x800F0674): the word / string pairs that take the filler skip at the boundaries of its letter and digit test ('A' 65, 'Z' 90, '0' 48,
'9' 57 and the characters next to them), spaces in the word, repeated letters in the word and in the string, a match that is blanked out with '!' and a second
match after the first fails. No callee. Entry only; the reference records the result (seed_cases.py). Both strings are in lang_data (0x8019D500, 12896 bytes of the
model), so the blanking shows in the exit words."""
OP = 0x8019E000
WP = 0x8019E200


def put(words, addr, data):
    data = bytes(data) + b'\0' * 8
    base = addr & ~3
    buf = bytearray(b'\0' * (addr - base)) + bytearray(data)
    while len(buf) % 4:
        buf.append(0)
    for i in range(0, len(buf), 4):
        words[base + i] = int.from_bytes(buf[i:i + 4], 'big')


def seeds(D):
    out = []
    ops = [b'BAD', b'B AD', b'BBAD', b'A0', b'Z9', b'AZ', b'A Z', b'A  Z', b'AA', b'A', b'0', b'9Z', b'BA D', b'ABAB']
    wps = [b'xxBADxx', b'B.A.D', b'BB AAD', b'B/A/D', b'B@A', b'A0', b'A/0', b'A:0', b'Z9', b'Z:9', b'Z/9', b'B[A', b'BXXXAD', b'AZ', b'A@Z', b'A[Z', b'A Z',
           b'AAAZ', b'xBAxBAD', b'BADBAD', b'B1A2D', b'B--A--D', b'B-AD', b'bad', b'BA', b'', b'A9Z0', b'A0Z9', b'9Z', b'ABABAB', b'A B A B']
    for o in ops:
        for w in wps:
            words = {}
            put(words, OP, o)
            put(words, WP, w)
            out.append({'args': [OP, WP], 'words': words, 'kids': []})
    return out
