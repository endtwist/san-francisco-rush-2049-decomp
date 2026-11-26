"""Seeds for voice_slot_hook_noop (0x800BF01C), the empty hook voice_release / voice_is_playing / voice_position_set call with the voice's
slot word under the sound lock. The converted callers leave the call out (it does nothing), so no session records it. Cases with words of
the sound lock queue held at distinct values (no word may change). Entry only; the reference records the result (seed_cases.py)."""

TEMPLATE = {'addr': 0x800BF01C, 'sym': b'game/audio/voice_slot_hook_noop.c', 'ret': 'v', 'sp': 0x8081A000}


def seeds(D):
    return [{'args': [], 'words': {0x80142728 + 4 * i: (0x01010101 * (i + 1) + n) & 0xFFFFFFFF for i in range(4)}} for n in range(3)] + [{'args': []}]
