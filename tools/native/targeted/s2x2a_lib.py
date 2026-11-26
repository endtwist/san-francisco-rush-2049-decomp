"""s2x2a_lib.py -- state helpers of the lane X2a seeds: the game state of a screen taken from the recorded calls of another function of that
screen (the words it and its callees read at entry), and words of the program's data segment from a session reference image."""
import glob
import gzip
import os

CASES = os.environ.get('DC_CASES', '/tmp/native-S2-X2a/cases')
IMAGES = os.environ.get('DC_SESSION_IMAGES', '/private/tmp/native-run-model/dumps')


def case_states(D, addr, session_glob='*'):
    """one dict per recorded call of `addr` (sessions matching session_glob): N64 address -> the value at the call's entry, of every word the call
    read or wrote and every word its callees read before the call changed it"""
    out = []
    for f in sorted(glob.glob(os.path.join(CASES, session_glob, '%08X.dcc' % addr))):
        if '/perturbed/' in f:
            continue
        for r in D.read(f):
            words = {0x80000000 | a: e for a, e, x in r['w'] if (0x80000000 | a) < 0x80800000}
            changed = set()
            for k in r['kids']:
                for a, v in k.get('in', []):
                    a |= 0x80000000
                    if a < 0x80800000 and a not in words and a not in changed:
                        words[a] = v
                for a, v in k.get('chg', []):
                    changed.add(a | 0x80000000)
            out.append(words)
    return out


def image_words(session, lo, hi):
    """the words lo..hi (N64 addresses) of the first reference image of a session"""
    f = sorted(glob.glob(os.path.join(IMAGES, session, '*.rdram.gz')))[0]
    data = gzip.open(f).read()
    return {a: int.from_bytes(data[(a & 0x1FFFFFFF):(a & 0x1FFFFFFF) + 4], 'big') for a in range(lo & ~3, hi, 4)}


def setb(words, addr, v):
    wa = addr & ~3
    sh = 24 - 8 * (addr & 3)
    words[wa] = (words.get(wa, 0) & ~(0xFF << sh)) | ((v & 0xFF) << sh)


def seth(words, addr, v):
    wa = addr & ~3
    sh = 16 - 8 * (addr & 2)
    words[wa] = (words.get(wa, 0) & ~(0xFFFF << sh)) | ((v & 0xFFFF) << sh)


def getb(words, addr):
    wa = addr & ~3
    return (words.get(wa, 0) >> (24 - 8 * (addr & 3))) & 0xFF
