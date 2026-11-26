"""Seeds for snd_pre_nmi (0x800205E4), which the recorded sessions never reach (it runs on the reset button's pre-NMI message: frame_event_dispatch,
audio_thread_main). Its one callee hw_ai_halt sets the AI pause flag hw.ai_paused (the byte at 0x80038291). The entry state of each seed is the word
that holds the flag as one session reference image holds it (every distinct word over the frames of $SESSION_IMAGES, default the model images of
/private/tmp/native-run-model/dumps): the reset can come in any frame. Each image word is also seeded with the flag byte already 1: the pre-NMI
message reaches both callers in the same reset, so the second call finds the flag the first one set. The seed log names the one call (hw_ai_halt)
with the flag byte it stores. Entry only; the reference records the result (seed_cases.py, real callees)."""
import glob
import gzip
import os

TEMPLATE = {'addr': 0x800205E4, 'sym': b'game/audio/musyx/snd_pre_nmi.c', 'ret': 'v', 'sp': 0x8081A000}

AI_PAUSED_WORD = 0x80038290     # the word of hw.ai_paused (byte 1 of it)
HW_AI_HALT = 0x80014D1C


def image_words():
    root = os.environ.get('SESSION_IMAGES', '/private/tmp/native-run-model/dumps')
    off = AI_PAUSED_WORD & 0x1FFFFFFF
    words = set()
    for f in sorted(glob.glob(os.path.join(root, '*', '*.rdram.gz'))):
        with gzip.open(f) as g:
            g.seek(off)
            b = g.read(4)
        if len(b) == 4:
            words.add(int.from_bytes(b, 'big'))
    if not words:
        raise SystemExit('s2x1_snd_pre_nmi: no session image in %s' % root)
    return sorted(words)


def with_flag_set(word):
    return (word & ~0x00FF0000) | 0x00010000


def seeds(D):
    out = []
    for w in image_words():
        for entry in sorted({w, with_flag_set(w)}):
            out.append({'args': [], 'words': {AI_PAUSED_WORD: entry},
                        'kids': [D.kid(HW_AI_HALT, (), 0, [(AI_PAUSED_WORD, with_flag_set(entry))])]})
    return out
