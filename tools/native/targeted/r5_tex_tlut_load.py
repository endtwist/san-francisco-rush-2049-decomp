"""Seeds for tex_tlut_load (0x80099B30), round 5 U10. No session loads a palette through this entry (the renderer's own copy runs). The function appends six display-list
commands for the palette of a 36-byte texture record (first entry +16, last entry +17, table address word +20) at the write pointer whose address is argument 0, and
advances the pointer, unless the remembered table (0x8017A4B0) is the record's table and the forced-reload word (0x80161430) is zero. Entry only: the remembered table
equal to / different from the record's table (one bit apart, zero against zero, high bit set), the forced-reload word zero and non-zero, the entry range over first = 0 / 1 /
127 / 255 with last = first, first + 1, 255, and last below first (the count wraps in the 10-bit field), table words of both signs, the write pointer word in the caller's frame
at two offsets and in the heap, the record at two heap addresses with other bytes around the fields set. The reference records the result (seed_cases.py)."""
import random
import r5_u10_lib as L

TEMPLATE = {'addr': 0x80099B30, 'sym': b'tex_tlut_load', 'ret': 'v', 'sp': 0x8081A000}
SP = 0x8081A000
LAST = 0x8017A4B0
FORCE = 0x80161430
TEXS = (0x80460000, 0x80460F20)
DLS = (0x80470000, 0x80470FF8, 0x80471000)


def seeds(D):
    out = []
    rng = random.Random(0x7A17)
    ranges = [(0, 0), (0, 1), (0, 255), (1, 1), (1, 2), (1, 255), (127, 127), (127, 128), (255, 255), (200, 100), (255, 0), (16, 31), (3, 250)]
    # the table is a pointer of the palette record: addresses inside a mapped block (the model resolves those back to the N64 address; a word that is no object's address is a
    # token and cannot be written into a command), and null
    tables = (0, L.OUTS, L.OUTS + 1, L.OUTS + 0x20, L.OUTS + 0x1000, L.OUTS + 12716)
    for tex in TEXS:
        for first, last in ranges:
            for table in tables:
                for last_loaded in (table, table ^ 1, 0, 0xFFFFFFFF, table + 0x20):
                    for force in (0, 0x80123450, 1):
                        gp_slot = (SP + 0x10, SP + 0x5C)[rng.randrange(2)]
                        dl = DLS[rng.randrange(3)]
                        w = {tex + 16: (first << 24) | (last << 16) | (rng.getrandbits(16)),
                             tex + 12: rng.getrandbits(32), tex + 20: table, tex + 24: rng.getrandbits(32),
                             LAST: last_loaded, FORCE: force, gp_slot: dl}
                        for k in range(12):
                            w[dl + 4 * k] = rng.getrandbits(32)
                        out.append({'args': [gp_slot, tex], 'words': w, 'kids': []})
    return L.thin(out, 330)
