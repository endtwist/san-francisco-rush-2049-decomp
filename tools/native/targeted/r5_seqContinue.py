"""Seeds for seqContinue (0x80018FEC), which no recorded session calls: the eight sequence contexts (identifier, active, inactive bytes, request.flags byte) with the argument identifier naming a context (bit 31 clear: the active byte becomes 1; bit 31 set: bit 3 of the request flags is cleared) or none (nothing changes).
Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u11_lib as L

TEMPLATE = {'addr': 0x80018FEC, 'sym': b'game/audio/musyx/seqContinue.c', 'ret': 'v', 'sp': 0x8081A000}

SC, ES = 0x80043EB8, 0xFF8       # seq_contexts: 8 contexts of 0xFF8 bytes; identifier at +0, activeFC0 / inactiveFC1 the bytes at +0xFC0 / +0xFC1, request.flags the byte at +0xFEE


def contexts_words(ctxs, with_flags=False):
    w = {}
    for i in range(8):
        ident, active, inactive, rflags = ctxs[i] if i < len(ctxs) else (0x2000 + i, 0, 1, 0xFF)
        w[SC + ES * i] = ident
        L.put(w, SC + ES * i + 0xFC0, 1, active)
        L.put(w, SC + ES * i + 0xFC1, 1, inactive)
        L.put(w, SC + ES * i + 0xFEE, 1, rflags)
    return w


def seeds(D):
    out = []
    n = 0
    for shape in range(6):
        for pick in range(10):
            n += 1
            ctxs = []
            for i in range(8):
                ident = 0x100 + i + (0x40 if shape % 2 else 0)
                inactive = [0, 0, 1, 0, 1, 0, 0, 1][(i + shape) % 8]
                ctxs.append((ident, (i + shape) % 2, inactive, (0xFF, 0x08, 0xF7, 0x00, 0x0F)[(i + n) % 5]))
            w = contexts_words(ctxs)
            base = ctxs[pick % 8][0] if pick < 8 else 0x7FFFFFF0
            arg = base | (0x80000000 if (pick // 2) % 2 else 0)
            if pick == 9:
                arg = 0xFFFFFFFF
            out.append({'args': [arg], 'words': w})
    return out
