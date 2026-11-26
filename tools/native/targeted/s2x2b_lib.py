"""Seeds from the reference images of the recorded sessions (lane S2-X2b), for functions no session records a call of because the original port calls
them directly (race.c, race_frame.c, the battle and front-end callbacks).

The entry state of a seed is a whole game state: every nonzero word of one reference image (tools/native/model_pointer_check.py --make-images: the
original port, c6757b7a, 30 fields after a game-state change of one of the 22 sessions) above the exception vector page. A word the image holds as 0 is
0 in the seed too (the harness rebuilds the image from the seed's words, zero elsewhere), so the seed is the image. The reference runs the function on
it with its callees running for real (seed_cases.py) and keeps the words the call touched; the arguments are the ones a caller passes in that state
(read from the same image by the spec). Nothing in a seed is an expectation.

  images(sessions, states)    the image files of those sessions whose game state (the file name: f_<field>_<gstate>) has one of the bits of `states`
  words(path)                 {N64 address: value} of every nonzero word of the image at 0x80000400..0x807FFFFF
  word(img, addr) / half(img, addr) / byte(img, addr) / f32(img, addr)   one value of an image (the words dict)
"""
import glob
import gzip
import os
import struct

DUMPS = os.environ.get('RUN_MODEL_DUMPS', '/private/tmp/native-run-model/dumps')
RACE_SESSIONS = ('attract', 'race', 'stunt', 'obstacle', 'battle', 'pak_ghost', 'pak_hotplug', 'pak_rumble', 'pt_battle2p', 'pt_circuit', 'pt_ghost',
                 'pt_race_end', 'pt_stunt')
PRE_GO, RACING, FINISHED, ATTRACT = 0x00200000, 0x00400000, 0x00800000, 0x00000008

_cache = {}


def images(sessions=RACE_SESSIONS, states=PRE_GO | RACING | FINISHED | ATTRACT, first_per_state=False):
    """first_per_state: of each session, only the first image of each game state (the long sessions also have an image every 3000 fields of one
    state: a function that takes minutes per seed, with every callee real, runs on one of them)"""
    out = []
    for s in sessions:
        seen = set()
        for f in sorted(glob.glob(os.path.join(DUMPS, s, 'f_*.rdram.gz'))):
            st = int(os.path.basename(f).split('_')[2].split('.')[0], 16)
            if st & states and not (first_per_state and st in seen):
                seen.add(st)
                out.append(f)
    return out


def words(path):
    if path not in _cache:
        im = gzip.open(path).read()
        w = {}
        for p in range(0x400, min(len(im), 0x800000), 4):
            v = struct.unpack_from('>I', im, p)[0]
            if v:
                w[0x80000000 | p] = v
        _cache.clear()          # one image at a time: a seed's words are copied into its record
        _cache[path] = w
    return _cache[path]


def word(w, addr):
    return w.get(addr & ~3, 0)


def half(w, addr):
    return (word(w, addr) >> (16 - 8 * (addr & 2))) & 0xFFFF


def shalf(w, addr):
    v = half(w, addr)
    return v - 0x10000 if v & 0x8000 else v


def byte(w, addr):
    return (word(w, addr) >> (24 - 8 * (addr & 3))) & 0xFF


def sbyte(w, addr):
    v = byte(w, addr)
    return v - 0x100 if v & 0x80 else v


def fbits(w, addr):
    return word(w, addr)


def selected(paths):
    """the images of this run: S2X2B_IMAGE=<k> keeps the k-th only (a driver runs seed_cases.py once per image with --merge: one image's words at a time)"""
    k = os.environ.get('S2X2B_IMAGE')
    return paths if k is None else paths[int(k):int(k) + 1]


def tag(path):
    return '%s/%s' % (os.path.basename(os.path.dirname(path)), os.path.basename(path).split('.')[0])
