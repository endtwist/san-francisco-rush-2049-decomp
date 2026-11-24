"""Seeds for input_and_ctrl_configs_reset (0x800EE820), which no recorded session calls. The function runs input_init, builds the default controls (profile_controls_default,
into the 10 bytes at 0x8013C228) and copies them into the four controller configurations (0x8013C068, 10 bytes each). The seeds state the words those read: the controller
state of input_init (init_done 0x80111954 set; made-mutex flag 0x80111968 at 0, 1, 5 and with only lower bytes set; the bit pattern 0x80111950 at values other than 0x80
(the original waits for another thread while it is 0x80: not seedable); the stick calibration words 0x80149AF8 / +4), the default controls and the four configurations held
before the call (zero, ones, a counting pattern, bytes at 0x7F / 0x80 / 0xFF) with guard words around the configurations. The callees input_init, controller_poll,
pad_stick_scale and profile_controls_default are `dc-direct` (dc_headers.tsv): both sides run them. init_done 0 is not seeded: the reference's input_init
does not set the player enable bytes in that case (its callees are not decompiled: GC_STUB).
Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800EE820, 'sym': b'game/objects/input_and_ctrl_configs_reset.c', 'ret': 'v', 'sp': 0x8081A000}

BITPATTERN, INIT_DONE, MUTEX = 0x80111950, 0x80111954, 0x80111968
CALIB = 0x80149AF8
DEFAULTS, CONFIGS = 0x8013C228, 0x8013C068
CREATE_Q, SEND, RECV, MEMCPY = 0x80006A00, 0x800075E0, 0x80007270, 0x80007C68
QUEUE, QBUF, LOCKQ = 0x801497A8, 0x80152730, 0x801497A8
STRIDE = 10
DEFAULT_BYTES = bytes([1, 2, 19, 9, 15, 16, 14, 8, 13, 7])


def seeds(D):
    out = []
    pats = [[0] * 12, [0xFFFFFFFF] * 12, [0x01010101 * (i + 1) & 0xFFFFFFFF for i in range(12)], [0x7F80FF00 ^ i for i in range(12)],
            [0xDEADBEEF + i for i in range(12)]]
    n = 0
    for pi, p in enumerate(pats):
        for mutex in (0x00000000, 0x01000000, 0x05000000, 0x00FFFFFF):
            for bit in (0x00000000, 0x7F000000, 0x81000000, 0xFF000000, 0x01000000):
                n += 1
                if (pi + (mutex >> 24) + (bit >> 24)) % 2 and n % 3:
                    continue                      # thin the product
                words = {INIT_DONE: (0x01000000, 0x7F000000, 0xFF000000)[n % 3], MUTEX: mutex, BITPATTERN: bit,
                         CALIB: 0x10203040 ^ (n * 0x01010101 & 0xFFFFFFFF), CALIB + 4: 0x50607080 ^ (n * 0x00010001 & 0xFFFFFFFF)}
                for k in range(3):
                    words[DEFAULTS + 4 * k] = p[k]
                for k in range(12):
                    words[CONFIGS + 4 * k] = p[(k + n) % 12]
                words[CONFIGS - 4] = 0xA5A5A5A5
                words[CONFIGS + 48] = 0x5A5A5A5A
                kids = []
                if (mutex >> 24) == 0:
                    kids += [D.kid(CREATE_Q, [QUEUE, QBUF, 1]), D.kid(SEND, [QUEUE, 0, 0])]
                kids += [D.kid(RECV, [QUEUE, 0, 1]), D.kid(SEND, [QUEUE, 0, 0])]
                mem = dict(words)
                for i in range(4):          # memcpy(config i, default_controls, 10): the words it changes (a byte range inside the words)
                    dst = CONFIGS + STRIDE * i
                    chg = []
                    for off in range(10):
                        a = (dst + off) & ~3
                        w = mem.get(a, 0)
                        sh = 24 - 8 * ((dst + off) & 3)
                        w = (w & ~(0xFF << sh)) | (DEFAULT_BYTES[off] << sh)
                        mem[a] = w
                    for a in sorted({(dst + off) & ~3 for off in range(10)}):
                        chg.append((a, mem[a]))
                    kids.append(D.kid(MEMCPY, [dst, DEFAULTS, 10], dst, chg))
                out.append({'args': [], 'words': words, 'kids': kids})
    return out
