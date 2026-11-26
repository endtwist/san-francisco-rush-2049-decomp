"""Seeds for target_overlap_none (0x8010C7CC), the shape test of ObjectModel kind 3, which no recorded session reaches (no object of kind 3 is
placed on the recorded tracks). It ignores its four arguments and returns 0: cases with the argument forms of both shape-test call sites
(race_car_object_hit_test: 0, 0, 0, 0; the table form: object, player slot, position, flag) and words of the game state around the shape
table held at distinct values (no word may change). Entry only; the reference records the result (seed_cases.py).

Regenerate (the cases derive from the ROM and stay out of git). REF is the reference export that `tools/native/diffcheck --perturb`
makes (<DC_BUILD>/ref-<rev>/game); DC_CASES the recorded sessions (default /tmp/native-merge3/cases); DC_SESSION_IMAGES the session
reference images (default /private/tmp/native-run-model/dumps, model_pointer_check.py --make-images).
    DC_CASES=... DC_BUILD=... GC_BUILD_DIR=... RUSH_RESOURCES=Rush2049-Mac/Resources python3 tools/native/targeted/seed_cases.py \
        --cases OUT --ref-tree REF --dc-tree game --tree game --fn target_overlap_none --spec tools/native/targeted/s2x2a_target_overlap_none.py --build BUILD
writes OUT/targeted/8010C7CC.dcc; diffcheck reads it once OUT/targeted is linked into DC_CASES."""

TEMPLATE = {'addr': 0x8010C7CC, 'sym': b'game/objects/target_overlap_none.c', 'ret': 'i', 'sp': 0x8081A000}


def seeds(D):
    guard = {0x80117524 + 4 * i: (0x11111111 * (i + 3)) & 0xFFFFFFFF for i in range(-2, 3)}
    out = [{'args': [0, 0, 0, 0], 'words': dict(guard)}]
    for a in ([0x80152818, 0x8081A010, 0x80152820, 0], [0x8015F000, 0x8081A010, 0x80160000, 1], [0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]):
        out.append({'args': a, 'words': dict(guard)})
    return out
