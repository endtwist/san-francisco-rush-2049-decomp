"""Seeds for text_cmd_queue_replay (0x800ED804): the sessions replay three short queues. Here: the queue-active byte at 0x8011474C off (return at once) and on, queues of every
record kind (0 font, 1 line gap, 2 character gap, 3 position with and without the -32768 halves, 4 fade, 5 colour, 6 string of 0 to 5 bytes), the unassigned operation
numbers (7 and above: skipped one byte at a time), a string longer than the rest of the queue, and the length word 0 and 800. The calls are the display lock, text_style_defaults,
text_font_set, text_line_spacing_set, text_char_spacing_set, screen_fade_set (a float argument), set_text_rgba and text_glyphs_emit (registry calls: the declared log). The
queue bytes are at 0x80149DD8, big-endian in their words. Entry only; the reference records the result (seed_cases.py)."""
import itertools

TEMPLATE = {'addr': 0x800ED804, 'sym': b'game/track/text_cmd_queue_replay.c', 'ret': 'v', 'sp': 0x8081A538}

RECV, SEND, FONT, STYLE, LINEGAP, CHARGAP, FADE, RGBA, GLYPHS = (0x80007270, 0x800075E0, 0x800B4200, 0x800B6748, 0x800ED7B4, 0x800ED764, 0x800ED66C, 0x800B7360,
                                                                  0x800B6788)
LOCK, QBUF, QLEN, QON, FLAGS = 0x801461D0, 0x80149DD8, 0x80149DD0, 0x8011474C, 0x80149B88
FONT_T, X_T, Y_T = 0x80149DA0, 0x80149D90, 0x80149D9C
KIND_F = 102


def sext8(v):
    return v - 256 if v & 0x80 else v


SEQS = [
    [],
    [0, 12],
    [1, 0xF0],
    [2, 3],
    [3, 0x00, 0x20, 0x01, 0x30],
    [3, 0x80, 0x00, 0x01, 0x30],
    [3, 0x00, 0x20, 0x80, 0x00],
    [3, 0x80, 0x00, 0x80, 0x00],
    [3, 0xFF, 0xFE, 0xFF, 0x80],
    [4, 0x3F, 0x80, 0x00, 0x00],
    [5, 1, 2, 3, 4],
    [6, 0],
    [6, 3, 0x41, 0x42, 0x43],
    [6, 5, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46],
    [7],
    [0xC8, 0xC9, 0x02, 0x05],
    [0, 11, 1, 2, 2, 1, 3, 0, 10, 0, 20, 4, 0x40, 0, 0, 0, 5, 9, 8, 7, 6, 6, 2, 0x58, 0x59],
    [6, 4, 0x41, 0x42],
    [0],
    [3, 0x00, 0x20],
]


def words_for(data):
    w = {}
    for i, b in enumerate(data):
        a = (QBUF + i) & ~3
        w[a] = w.get(a, 0) | (b << (24 - 8 * ((QBUF + i) & 3)))
    return w


def seeds(D):
    out = []
    for qon, arg, flags, seq in itertools.product((0, 1), (0, 5), (0x1234, 0x8010), SEQS):
        if qon == 0 and (seq != SEQS[1] or arg != 0 or flags != 0x1234):
            continue
        qlen = len(seq)
        w = words_for(seq)
        w.update({QON: ((qon & 0xFF) << 24) | 0x123456, QLEN: qlen, FLAGS: flags, FONT_T: 0x0B000000, X_T: 0x00010000 | 7, Y_T: 0x00020000 | 9})
        kids = []
        if qon:
            kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(STYLE, [0x80149B48, 0x80114748, 0x80149D92, 0x80149D9E, 0x80149DA0, 0x80149B60, 0x80149B70]), D.kid(FONT, [11])]
            i = 0
            while i < qlen:
                op = seq[i]
                p = i + 1
                i += 1
                if op >= 7:
                    continue
                at = lambda k: seq[k] if k < qlen else 0
                if op == 0:
                    i += 1
                    kids.append(D.kid(FONT, [at(p)]))
                elif op == 1:
                    i += 1
                    kids.append(D.kid(LINEGAP, [at(p)]))
                elif op == 2:
                    i += 1
                    kids.append(D.kid(CHARGAP, [at(p)]))
                elif op == 3:
                    i += 4
                elif op == 4:
                    i += 4
                    bits = (at(p) << 24) | (at(p + 1) << 16) | (at(p + 2) << 8) | at(p + 3)
                    k = D.kid(FADE, [])
                    k['args'] = [(KIND_F, bits)]
                    kids.append(k)
                elif op == 5:
                    kids.append(D.kid(RGBA, [at(p), at(p + 1), at(p + 2), at(p + 3)]))
                    i += 4
                elif op == 6:
                    ln = at(p)
                    i += 1
                    kids.append(D.kid(GLYPHS, [QBUF + i, ln]))
                    i += ln
            kids.append(D.kid(SEND, [LOCK, 0, 0]))
        out.append({'args': [arg], 'words': w, 'kids': kids})
    return out
