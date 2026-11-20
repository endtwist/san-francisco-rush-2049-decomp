"""Seeds for lang_res_swap (0x800A501C): the boundaries the recorded call does not reach. The sessions call it once (slot of the old id found,
new id absent); a mutant `v >= 0` -> `v > 0` (the old id sits in slot 0) survived. Seeds: the new id's slot lookup returning -2, -1, 0, 1 (loaded
already: nothing else happens unless it is negative), the old id's slot lookup returning -2, -1, 0, 1, 63 (not found: nothing happens), the graphics
task count 0. Entry only; the reference records the result (seed_cases.py); the callee log is declared and checked against what the reference calls."""
TEMPLATE = {'addr': 0x800A501C, 'sym': b'lang_res_swap', 'ret': 'v', 'sp': 0x8081A000}
FIND = 0x80097694
HOOK = 0x80096288
INIT = 0x800972C4
LOAD = 0x80097164
SLOTS = 0x80156D38
TASKS = 0x8002EB70


def seeds(D):
    out = []
    for new_found in (-2, -1, 0, 1):
        for old_found in (-2, -1, 0, 1, 63):
            arg0, arg1 = 0x1F, 0x20
            words = {TASKS: 0}
            for s in (0, 1, 63):
                for k in range(5):
                    words[SLOTS + 20 * s + 4 * k] = 0x01020304 + 0x11111111 * k + s
            kids = [D.kid(FIND, [arg1, 0xFFFFFFFF], new_found & 0xFFFFFFFF)]
            if new_found < 0:
                kids.append(D.kid(FIND, [arg0, 0xFFFFFFFF], old_found & 0xFFFFFFFF))
                if old_found >= 0:
                    kids.append(D.kid(HOOK, [old_found, 1, 1]))
                    kids.append(D.kid(INIT, [old_found]))
                    kids.append(D.kid(LOAD, [old_found]))
            out.append({'args': [arg0, arg1], 'words': words, 'kids': kids})
    return out
