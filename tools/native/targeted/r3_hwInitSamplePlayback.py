"""Seeds for hwInitSamplePlayback (0x800146B4): the boundary of the tail length (length - loop length - loop start: 8, 9, 10, 11 and a sample that does
not loop), the two sources (resident word 0x80xxxxxx, cartridge word 0xB0xxxxxx) and both values of the reset flag. The sessions never put the tail at
exactly 10, so a mutant `stop_loop < 10` -> `<= 10` survived. Entry only; the reference records the result (seed_cases.py); the callee log declares
hw_voice_reset(index, 0) and the words it changes (active 0, held 1, flags 0, rate 0x1000, the eight gain halfwords)."""
TEMPLATE = {'addr': 0x800146B4, 'sym': b'hwInitSamplePlayback', 'ret': 'v', 'sp': 0x8081A000}
SAMPLE = 0x80056208
BLOCK = 0x801A8540
SLOTS = 0x80038294
RESET = 0x80011C1C


def seeds(D):
    out = []
    for tail, loop_len in ((8, 100), (9, 100), (10, 100), (11, 100), (0, 0)):
        for data in (0x80300000, 0xB0040000):
            for reset in (0, 1):
                index = 3
                v = BLOCK + 104 * index
                length = 4000
                loop_start = length - loop_len - tail if loop_len else 0
                words = {SLOTS: BLOCK,
                         SAMPLE: 22050, SAMPLE + 4: data, SAMPLE + 8: 17, SAMPLE + 12: length,
                         SAMPLE + 16: loop_start, SAMPLE + 20: loop_len, SAMPLE + 24: 3 << 24,
                         v + 8: 0x40000000, v + 12: 0x12345678, v + 16: 5, v + 20: 6, v + 32: 0xAAAA5555,
                         v + 36: 0x3F000000, v + 40: 0x00070000, v + 44: 0x11112222, v + 48: 1, v + 52: 2, v + 56: 3, v + 60: 99,
                         v + 92: 0x01020304}
                kids = [D.kid(RESET, [index, 0], 0, [(v + 0, 0x00010000), (v + 4, 0x10000000), (v + 24, 0), (v + 28, 0), (v + 64, 0), (v + 68, 0)])]
                out.append({'args': [index, SAMPLE, reset], 'words': words, 'kids': kids})
    return out
