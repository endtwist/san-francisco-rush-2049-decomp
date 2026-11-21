"""Seeds for pak_is_disabled (0x8008A6A4): the byte +1 of the 772-byte port record at 0x80144030 (enabled flag) for the ports 0 to 3 with the
flag 0, 1, 0x80 and 0xFF, the other bytes of the word set so a wrong byte would show, ports just outside the table (4, 5, -1, 0x40000000,
0x7FFFFFFF, 0x80000000, 0x3FFFFFFF; the original reads the word after the table, zero here, and the native code answers 1 for every port
outside 0 to 3). Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x8008A6A4, 'sym': b'pak_is_disabled', 'ret': 'i', 'sp': 0x8081A000}
PAKS, STRIDE = 0x80144030, 772


def seeds(_):
    out = []
    for port in range(4):
        for en in (0, 1, 0x80, 0xFF):
            for other in (0, 0xA5):
                w = {PAKS + STRIDE * q: (other << 24) | ((en if q == port else 1 - (en & 1)) << 16) | (other << 8) | other for q in range(4)}
                out.append({'args': [port], 'words': w})
    for port in (4, 5, 0xFFFFFFFF, 0x40000000, 0x7FFFFFFF, 0x80000000, 0x3FFFFFFF):
        out.append({'args': [port], 'words': {PAKS + STRIDE * 4: 0}})
    return out
