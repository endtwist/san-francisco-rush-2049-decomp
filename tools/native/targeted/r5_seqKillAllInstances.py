"""Seeds for seqKillAllInstances (0x80018E6C), which no recorded session calls: the eight sequence contexts with the (active, inactive) bytes in the states that need no callee: (0, 0) and (0, 1) and (1, 1) (the context is marked inactive; a context that is active and not inactive would run seq_notes_kill and seq_notes_release, which carry the note tables: not seeded) with identifiers that repeat, so the lookup of a later context meets an earlier inactive one, and the request result word (0xFF0) held at non-zero values.
Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u11_lib as L

TEMPLATE = {'addr': 0x80018E6C, 'sym': b'game/audio/musyx/seqKillAllInstances.c', 'ret': 'v', 'sp': 0x8081A000}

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
    for shape in range(40):
        ctxs = []
        for i in range(8):
            ident = 0x100 + ((i + shape) // 2 if shape % 3 else i)
            act, inact = [(0, 0), (0, 1), (1, 1), (0, 0), (1, 1), (0, 1), (0, 0), (1, 1)][(i * 3 + shape) % 8]
            ctxs.append((ident, act, inact, 0xFF))
        w = contexts_words(ctxs)
        for i in range(8):
            w[SC + ES * i + 0xFF0] = 0
        out.append({'args': [], 'words': w})
    return out
