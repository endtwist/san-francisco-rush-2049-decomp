"""Seeds for prompt_box_mode_clear (0x800DD45C), which no recorded session calls (round 3 integration): of the two 44-byte slots of player arg0
(0x80153FD8 + 88 * player) it clears the mode word (+20) of the last one that has a nonzero one. Both modes zero, only slot 0, only slot 1, both,
with other words of the slots set (they must stay). Entry only; the reference records the result (seed_cases.py).

    python3 tools/native/targeted/seed_cases.py --cases CASES --ref-tree REF/game --tree game --fn prompt_box_mode_clear \
        --spec tools/native/targeted/r3_int_prompt_box_mode_clear.py
"""
TEMPLATE = {'addr': 0x800DD45C, 'sym': b'', 'ret': 'v'}

BASE = 0x80153FD8


def seeds(D):
    out = []
    for p in range(4):
        rec = BASE + 88 * p
        for m0 in (0, 1, 5, 0xFFFFFFFF):
            for m1 in (0, 1, 3, 0x80000000):
                for other in (0, 0x01010101):
                    words = {rec + 20: m0, rec + 44 + 20: m1, rec: other, rec + 44: other, rec + 32: other, rec + 44 + 32: other}
                    out.append({'args': [p], 'words': words, 'kids': []})
    return out
