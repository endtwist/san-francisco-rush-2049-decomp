"""Seeds for voice_slot_hook_noop (0x800BF01C), the empty hook voice_release / voice_is_playing / voice_position_set call with the voice's
slot word under the sound lock. The converted callers leave the call out (it does nothing), so no session records it. Cases with words of
the sound lock queue held at distinct values (no word may change). Entry only; the reference records the result (seed_cases.py).

Regenerate (the cases derive from the ROM and stay out of git). REF is the reference export that `tools/native/diffcheck --perturb`
makes (<DC_BUILD>/ref-<rev>/game); DC_CASES the recorded sessions (default /tmp/native-merge3/cases); DC_SESSION_IMAGES the session
reference images (default /private/tmp/native-run-model/dumps, model_pointer_check.py --make-images).
    DC_CASES=... DC_BUILD=... GC_BUILD_DIR=... RUSH_RESOURCES=Rush2049-Mac/Resources python3 tools/native/targeted/seed_cases.py \
        --cases OUT --ref-tree REF --dc-tree game --tree game --fn voice_slot_hook_noop --spec tools/native/targeted/s2x2a_voice_slot_hook_noop.py --build BUILD
writes OUT/targeted/800BF01C.dcc; diffcheck reads it once OUT/targeted is linked into DC_CASES."""

TEMPLATE = {'addr': 0x800BF01C, 'sym': b'game/audio/voice_slot_hook_noop.c', 'ret': 'v', 'sp': 0x8081A000}


def seeds(D):
    return [{'args': [], 'words': {0x80142728 + 4 * i: (0x01010101 * (i + 1) + n) & 0xFFFFFFFF for i in range(4)}} for n in range(3)] + [{'args': []}]
