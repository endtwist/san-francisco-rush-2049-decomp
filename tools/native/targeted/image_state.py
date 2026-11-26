"""tools/native/targeted/image_state.py -- the entry words of a seed taken from a reference image of a recorded session.

A seed (seed_cases.py) states the words its call reads. For a function whose real callees walk the game's own structures (the sound command pool, the
voice tables, the heap, the profile records), the words are not invented: the seed takes the whole memory of the game at one field of a recorded session
(the reference images of model_pointer_check.py --make-images, one per state change of the session), and states the call's arguments only. The
reference then runs the call on that memory with its callees running for real, and the record it writes holds the words the call touched.

    words = image_words('menu_audio', 0x800)       # the image of session menu_audio at its first field in game state 0x800

Every nonzero word of the image is stated, and every word of the low page (0x80000000..0x800003FF: the harness drops a record that touches a low-page
word the seed does not hold). A word the image holds as 0 elsewhere is read as 0 by the harness, as the image holds it.
"""
import array
import glob
import gzip
import os
import sys

IMAGES = os.environ.get('SEED_IMAGES', '/private/tmp/native-run-model/dumps')
_CACHE = {}


def image_path(session, state):
    """the image of `session` at its first field in game state `state` (f_<field>_<state>.rdram.gz)"""
    fs = sorted(glob.glob(os.path.join(IMAGES, session, 'f_*_%08X.rdram.gz' % state)))
    if not fs:
        sys.exit('image_state: no image of session %s in state 0x%08X under %s' % (session, state, IMAGES))
    return fs[0]


def image_words(session, state, overrides=None):
    """{KSEG0 word address: value} of the image (big-endian words), nonzero words and the whole low page, with `overrides` applied"""
    p = image_path(session, state)
    if p not in _CACHE:
        raw = gzip.open(p).read()
        a = array.array('I', raw[:len(raw) & ~3])
        if sys.byteorder == 'little':
            a.byteswap()
        w = {0x80000000 | (4 * i): v for i, v in enumerate(a) if v or i < 0x100}
        _CACHE[p] = w
    w = dict(_CACHE[p])
    for k, v in (overrides or {}).items():
        w[0x80000000 | (k & 0x1FFFFFFF)] = v & 0xFFFFFFFF
    return w
