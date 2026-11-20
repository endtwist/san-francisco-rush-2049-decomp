"""Seeds for viewport_setup (0x80001B44): the sessions call it once, at boot, with TV type 1, mode 0, 320 x 220 and no mode buffer yet. These seeds take the 50 Hz
branch (type 0), other types and modes (the table entry the mode picks, with bits above the 10-bit fields), the offset table of each type, and the branch for a
mode buffer that exists (viewport_scale with the width and height over the old size). Entry only (the table words, the old size, the buffer word); the callee
log is vi_mode_build and, in that branch, viewport_scale with the two quotients. The reference records the result (seed_cases.py)."""
import struct

VI_SCALE, VI_BUILD = 0x800A7508, 0x800015F0
TABLE, OFFS, BUF = 0x8002B1B0, 0x8002AFF8, 0x8002B014
FLOAT_C, FLOAT_D = 0x8002D4C8, 0x8002D4CC
SIZE = 0x8002ECAC          # gViewportScale (s16) and gViewportScaleYAlt (s16)


def f32(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def seth(words, addr, v):
    wa = addr & ~3
    sh = 16 - 8 * (addr & 2)
    words[wa] = (words.get(wa, 0) & ~(0xFFFF << sh)) | ((v & 0xFFFF) << sh)


def seeds(D):
    out = []

    def one(tv, mode, w, h, buf, old, hv):
        words = {FLOAT_C: 0x3C23D70A, FLOAT_D: 0x3C888889, BUF: buf}
        words[TABLE + 0x50 * mode + 0x1C] = hv[0]
        words[TABLE + 0x50 * mode + 0x30] = hv[1]
        for k in range(4):
            seth(words, OFFS + 8 * (tv if tv < 0x8000 else 0) + 2 * k, (0x10 * (k + 1) + (tv & 0xF)) & 0xFFFF)
        seth(words, SIZE, old[0])
        seth(words, SIZE + 2, old[1])
        kids = []
        if buf:
            fx = f32(float(w) / float(old[0])) if old[0] else None
            fy = f32(float(h) / float(old[1])) if old[1] else None
            if fx is None or fy is None:
                return
            kids.append(D.kid(VI_SCALE, [('f', fx), ('f', fy)]))
        kids.append(D.kid(VI_BUILD, []))
        out.append({'args': [tv, mode, w & 0xFFFFFFFF, h & 0xFFFFFFFF], 'words': words, 'kids': kids})

    hv0 = (0x006C02EC, 0x002501FF)
    hv1 = (0xFC1F83FF, 0xF7FF05FF)
    for tv in (0, 1, 2, 5):
        one(tv, 0, 320, 220, 0, (0, 0), hv0)
    for mode in (1, 2, 3):
        one(1, mode, 640, 480, 0, (0, 0), hv1)
    one(0, 1, 320, 240, 0, (7, 9), hv1)
    one(0x10001, 0, 320, 220, 0, (320, 220), hv0)
    for buf in (0x8002EC00, 0x8002EC50, 1):
        one(1, 0, 320, 220, buf, (320, 240), hv0)
        one(0, 2, 640, 480, buf, (320, 240), hv1)
        one(1, 0, -1, 5, buf, (3, 7), hv0)
        one(1, 3, 1000, 0, buf, (999, 1), hv1)
        one(0, 0, 0, 0, buf, (1, 1), hv0)
    one(1, 0, 320, 220, 0x8002EC00, (0, 5), hv0)
    one(1, 0, 320, 220, 0x8002EC00, (5, 0), hv0)
    return out
