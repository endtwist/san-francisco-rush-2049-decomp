"""Seeds for macHandle (0x80023E9C): the two boundaries the sessions do not reach. (1) the slice limit: a macro of 40 commands whose operation is 0x7F
(no handler, no call) runs 32 commands and stops, so the program counter ends 256 bytes on; a mutant `>= 0x21` -> `> 0x21` runs 33. (2) the wait deadline:
the clock after this call's step equals, is one below and one above the deadline (a mutant `<` -> `<=` stays waiting at equality). Entry only; the
reference records the result (seed_cases.py); no callee is called in these seeds."""
TEMPLATE = {'addr': 0x80023E9C, 'sym': b'macHandle', 'ret': 'v', 'sp': 0x8081A000}
VOICES = 0x8004BEB8
STRIDE = 416
TICKS = 0x8004BE90
PROG = 0x80300000


def voice(k):
    return VOICES + STRIDE * k


def seeds(D):
    out = []
    for n_cmds in (31, 32, 33, 40):
        v = voice(2)
        words = {TICKS: 8, v + 0x04: PROG, v + 0x9C: 0, v + 0x20: 0, v + 0x24: 0, v + 0xA4: 100}
        for i in range(n_cmds):
            words[PROG + 8 * i] = 0x7F000000 | i
            words[PROG + 8 * i + 4] = 0x11110000 + i
        out.append({'args': [v], 'words': words, 'kids': []})
    for deadline in (106, 107, 108, 109, 110):
        v = voice(5)
        words = {TICKS: 8, v + 0x9C: deadline, v + 0xA0: 5, v + 0xA4: 100, v + 0x24: 0}
        out.append({'args': [v], 'words': words, 'kids': []})
    return out
