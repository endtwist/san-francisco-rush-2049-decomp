"""Seeds of round 2 batch B7 for stunt_award (0x800C1B60) and stunt_abort (0x800C3578).

The 22 sessions award a handful of tricks; the combo settlement (code 11) is taken with few trick sets and the wing-time limits, the
best-score update and the multiplier gate at 2 are hit at one side only. The seeds state the score records that take both sides of every
comparison: every trick type, a combo of 0 .. 10 different tricks, the wing time at 0, 0.5, 1, 1.5, 3 and 3.5, the multiplier at 1, 2 and
more, the current score above and below the best, the no-bonus flag. The memset of the detector record is the callee the function calls;
its effect (the record cleared) is declared on the words of the record. Entry only: the reference records the result (seed_cases.py).
"""
import struct

SCORES = 0x80152038
TRICKS = 0x801569B8
CLOCK = 0x801543CC
MEMSET = 0x80002790


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def score_words(idx, active=0, no_bonus=0, time=0.0, best=0, cur=0, last=0, key=0, count=0, lastcode=-1, cnt=(0,) * 10, prev=(1,) * 10,
                hist=(0,) * 10, wing=0.0, msgs=(0, 0, 0, 0), mult=1, prevm=1, new_types=0, flag=0):
    b = SCORES + 120 * idx
    w = {b: ((active & 0xFFFF) << 16) | (no_bonus & 0xFFFF), b + 4: fb(time), b + 8: best & 0xFFFFFFFF, b + 12: cur & 0xFFFFFFFF,
         b + 16: last & 0xFFFFFFFF, b + 20: key & 0xFFFFFFFF, b + 24: count & 0xFFFFFFFF, b + 28: lastcode & 0xFFFFFFFF}
    for k in range(5):
        w[b + 32 + 4 * k] = ((cnt[2 * k] & 0xFFFF) << 16) | (cnt[2 * k + 1] & 0xFFFF)
        w[b + 52 + 4 * k] = ((prev[2 * k] & 0xFFFF) << 16) | (prev[2 * k + 1] & 0xFFFF)
        w[b + 72 + 4 * k] = ((hist[2 * k] & 0xFFFF) << 16) | (hist[2 * k + 1] & 0xFFFF)
    w[b + 96] = fb(wing)
    w[b + 100] = ((msgs[0] & 0xFF) << 24) | ((msgs[1] & 0xFF) << 16) | ((msgs[2] & 0xFF) << 8) | (msgs[3] & 0xFF)
    w[b + 104] = mult & 0xFFFFFFFF
    w[b + 108] = prevm & 0xFFFFFFFF
    w[b + 112] = new_types & 0xFFFFFFFF
    w[b + 116] = flag & 0xFFFFFFFF
    return w


def trick_words(idx):
    b = TRICKS + 124 * idx
    return {b: 0x00AB1234, b + 4: 0x3F800000, b + 8: 0x11111111, b + 120: 0x22222222}


def clear(idx):
    b = TRICKS + 124 * idx
    return {b + 4 * k: 0 for k in range(31)}


def combos():
    """sets of trick types of a combo, with the cases of the comparisons"""
    return [(), (0,), (1,), (4,), (9,), (5,), (0, 9), (4, 9), (1, 9), (5, 6), (0, 4), (0, 1, 2), (0, 1, 2, 3), (0, 1, 2, 3, 4), (0, 1, 2, 3, 4, 5),
            (0, 1, 2, 3, 4, 5, 6), (0, 1, 2, 3, 4, 5, 6, 7), (0, 1, 2, 3, 4, 5, 6, 7, 8), (0, 1, 2, 3, 4, 5, 6, 7, 8, 9), (2, 3), (6,), (7, 8), (5, 9), (9, 5, 6)]


def award(D):
    out = []
    clock = 7.25
    for idx in (0, 3):
        # a trick of every type
        for code in (0, 1, 2, 3, 4, 5, 6, 7, 8, 9):
            for cnt_c, count, lastcode in ((0, 0, -1), (0, 2, code), (0, 2, 5), (3, 1, code), (1, 1, 7), (0, 1, 7)):
                cnt = [0] * 10
                cnt[code] = cnt_c
                words = score_words(idx, active=0, time=1.0, best=40, cur=10, count=count, lastcode=lastcode, cnt=cnt, mult=3, prevm=2, new_types=4, flag=5)
                words[CLOCK] = fb(clock)
                words.update(trick_words(idx))
                out.append({'args': [idx, code, 0], 'words': words, 'kids': []})
        # the end of a combo
        for combo in (combos() if idx == 0 else combos()[::4]):
            for wing in (0.0, 0.5, 1.0, 1.5, 3.0, 3.5):
                for mult, cur, best in ((1, 10, 5), (2, 4, 100), (5, 30, 30), (1, 0, 0), (3, 12, 11)):
                    for no_bonus in (0, 1):
                        if no_bonus == 1 and (wing not in (0.0, 1.5) or mult not in (1, 5)):
                            continue
                        cnt = [0] * 10
                        for k in combo:
                            cnt[k] = 1 + (k % 3)
                        words = score_words(idx, active=1, no_bonus=no_bonus, time=2.0, best=best, cur=cur, last=3, key=100, count=len(combo), lastcode=1, cnt=cnt,
                                            hist=(1, 2, 3, 4, 5, 6, 7, 8, 9, 10), wing=wing, msgs=(1, 2, 3, 4), mult=mult, prevm=2, new_types=len(combo), flag=0)
                        words[CLOCK] = fb(clock)
                        words.update(trick_words(idx))
                        kids = [D.kid(MEMSET, [TRICKS + 124 * idx, 0, 124], TRICKS + 124 * idx, sorted(clear(idx).items()))]
                        out.append({'args': [idx, 11, 0], 'words': words, 'kids': kids})
    return out


def abort(D):
    out = []
    for idx in (0, 1, 3):
        for count in (0, 1, 4):
            for combo in ((), (4,), (0, 9), (0, 1, 2, 3)):
                cnt = [0] * 10
                for k in combo:
                    cnt[k] = 1
                words = score_words(idx, active=1, no_bonus=0, time=2.0, best=20, cur=6, count=count, lastcode=2, cnt=cnt, wing=0.5, mult=2)
                words[CLOCK] = fb(3.5)
                words.update(trick_words(idx))
                kids = []
                if count != 0:
                    kids.append(D.kid(MEMSET, [TRICKS + 124 * idx, 0, 124], TRICKS + 124 * idx, sorted(clear(idx).items())))
                kids.append(D.kid(MEMSET, [TRICKS + 124 * idx, 0, 124], TRICKS + 124 * idx, sorted(clear(idx).items())))
                out.append({'args': [idx], 'words': words, 'kids': kids})
    return out


def seeds_award(D):
    return award(D)


def seeds_abort(D):
    return abort(D)
