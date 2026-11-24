"""Seeds for audio_frame_callback_clear (0x8010FC70): the audio thread's per-frame callback word cb_frame (0x8011EAA8) is cleared whatever it held and
whatever the (ignored) argument is. The word holds 0, a code address (the callback the installer stores, 0x8010FC60), plain bit patterns and all ones; the
argument takes 0, 1, a pointer-looking value and all ones; the words on both sides of cb_frame are set to junk so a write to a neighbour shows. Entry only; the
reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x8010FC70, 'sym': b'audio_frame_callback_clear', 'ret': 'v', 'sp': 0x8081A000}
CB = 0x8011EAA8


def seeds(_):
    out = []
    for cb in (0, 1, 0x8010FC60, 0x800AAAAA, 0x80000000, 0x7FFFFFFF, 0xDEADBEEF, 0xFFFFFFFF):
        for arg in (0, 1, 0x8081A010, 0xFFFFFFFF):
            for junk in (0, 0xA5A5A5A5):
                out.append({'args': [arg], 'words': {CB - 4: junk, CB: cb, CB + 4: junk ^ 0xFFFFFFFF}})
    return out
