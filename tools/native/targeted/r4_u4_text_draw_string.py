"""Seeds for text_draw_string (0x800B6BEC): the 22 sessions reach few of its branches. The depth word at 0x80114744 (>= 0 draws at once through text_byte_len and
text_glyphs_emit; below 0 appends to the command queue), the copy flag byte at 0x8011473C (strcpy / strncpy into the frame buffer), the queue-active byte at 0x8011474C
(off: the style defaults are loaded and the queue emptied), the queue length at 0x80149DD0 (empty, mid-queue, a record that just fits, one that overflows the 800 bytes), and every
combination of the six style fields (font, line gap, character gap, position, fade, colour) equal to / different from the shadow style that the queue last recorded. The calls
are the queue lock (osRecvMesg / osSendMesg), text_byte_len, strcpy / strncpy, text_glyphs_emit and memcpy (registry calls: the declared log with the byte count the seed
picks). Entry only; the reference records the result (seed_cases.py)."""
import itertools

TEMPLATE = {'addr': 0x800B6BEC, 'sym': b'game/frontend/text_draw_string.c', 'ret': 'v', 'sp': 0x8081A538}

RECV, SEND, BYTELEN, STRCPY, STRNCPY, GLYPHS, MEMCPY = 0x80007270, 0x800075E0, 0x800B66B0, 0x800A473C, 0x80092DCC, 0x800B6788, 0x80007C68
LOCK, QBUF = 0x801461D0, 0x80149DD8
DEPTH, COPYF, QON, QLEN = 0x80114744, 0x8011473C, 0x8011474C, 0x80149DD0
FADE_T, COLOR_T = 0x80114748, 0x80149B48
FONT_T, GAP_T, CGAP_T, X_T, Y_T = 0x80149DA0, 0x80149B60, 0x80149B70, 0x80149D90, 0x80149D9C
S_COLOR, S_AMOUNT, S_X, S_Y, S_BANK, S_MODE, S_VAR = 0x80153F60, 0x80153F80, 0x80153FD0, 0x80154180, 0x80154184, 0x80154194, 0x8015419C
STR = 0x80155100
FR = 0x8081A400


def top(v):
    return (v & 0xFF) << 24


def s16w(hi, lo):
    return ((hi & 0xFFFF) << 16) | (lo & 0xFFFF)


F1, FM1, F2 = 0x3F800000, 0xBF800000, 0x40000000
# which of the six fields differ from the shadow style: font, line gap, char gap, position (x / y / both), fade, colour
PATTERNS = [(), ('font',), ('gap',), ('cgap',), ('x',), ('y',), ('fade',), ('color',), ('font', 'gap', 'cgap', 'x', 'y', 'fade', 'color'),
            ('font', 'cgap', 'y'), ('gap', 'x', 'color'), ('fade', 'color', 'cgap')]


def seeds(D):
    out = []
    for depth in (F1, 0, FM1):
        for copyf, qon, qlen, n, ln, pat in itertools.product((0, 1), (0, 1), (0, 10, 784, 795), (3, 11), (-1, 7), PATTERNS):
            if depth != FM1 and (copyf, qon, qlen, pat) not in ((0, 1, 0, ()), (1, 0, 10, ('font',))):
                continue
            lnu = ln & 0xFFFFFFFF
            tx, ty, tfont, tgap, tcg, tcolor, tfade = 40, 50, 11, 2, 1, 0x11223344, F2
            sh = {'x': tx, 'y': ty, 'font': tfont, 'gap': tgap, 'cgap': tcg, 'color': tcolor, 'fade': tfade}
            for k in pat:
                sh[k] = {'x': tx + 3, 'y': ty - 7, 'font': tfont + 1, 'gap': tgap - 3, 'cgap': 0xFF, 'color': tcolor ^ 0x80000001, 'fade': F1}[k]
            w = {DEPTH: depth, COPYF: top(copyf), QON: top(qon) | 0x00123456, QLEN: qlen, FONT_T: top(tfont), GAP_T: top(tgap), CGAP_T: top(tcg),
                 X_T: s16w(0x1111, tx), Y_T: s16w(0x2222, ty), COLOR_T: tcolor, FADE_T: tfade,
                 S_COLOR: sh['color'], S_AMOUNT: sh['fade'], S_X: s16w(sh['x'], 0x5555), S_Y: s16w(sh['y'], 0x6666), S_BANK: top(sh['font']),
                 S_MODE: top(sh['gap']), S_VAR: top(sh['cgap'])}
            for i in range(0, 16, 4):
                w[STR + i] = 0x41424344 + i
            if depth < 0x80000000:
                kids = [D.kid(BYTELEN, [STR, lnu], n), D.kid(GLYPHS, [STR, n & 0xFFFF])]
                out.append({'args': [STR, ln], 'words': w, 'kids': kids})
                continue
            kids = []
            if copyf:
                kids.append(D.kid(STRCPY, [FR, STR]) if ln < 0 else D.kid(STRNCPY, [FR, STR, ln]))
            kids.append(D.kid(RECV, [LOCK, 0, 1]))
            if qon == 0:
                at = 0
                sh = {'x': 0, 'y': 0, 'font': 0xFF, 'gap': 0xFF, 'cgap': 0xFF, 'color': 0xE6E6E6FF, 'fade': FM1}
            else:
                at = qlen
            # the style fields differ from the shadow style (re-derived: the defaults after a queue reset)
            diff = {'font': sh['font'] != tfont if qon else True, 'gap': (sh['gap'] & 0xFF) != (tgap & 0xFF) if qon else True,
                    'cgap': (sh['cgap'] & 0xFF) != tcg if qon else True,
                    'pos': (sh['x'] != tx or sh['y'] != ty) if qon else True, 'fade': sh['fade'] != tfade if qon else True,
                    'color': sh['color'] != tcolor if qon else True}
            need = 2 * diff['font'] + 2 * diff['gap'] + 2 * diff['cgap'] + 5 * diff['pos'] + 5 * diff['fade'] + 5 * diff['color']
            kids.append(D.kid(BYTELEN, [STR, lnu], n))
            if at + need + n + 2 >= 800:
                kids.append(D.kid(SEND, [LOCK, 0, 0]))
                out.append({'args': [STR, ln], 'words': w, 'kids': kids})
                continue
            at += 2 * diff['font'] + 2 * diff['gap'] + 2 * diff['cgap'] + 5 * diff['pos'] + 5 * diff['fade']
            if diff['color']:
                kids.append(D.kid(MEMCPY, [QBUF + at + 1, COLOR_T, 4]))
                at += 5
            kids.append(D.kid(MEMCPY, [QBUF + at + 2, STR, n]))
            kids.append(D.kid(SEND, [LOCK, 0, 0]))
            out.append({'args': [STR, ln], 'words': w, 'kids': kids})
    return out
