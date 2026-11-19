"""Seeds for audio_options_exit (0x800D6698): no session calls it. Targeted: the page closed (only the sound command is sent) and open; the sound
command pool with 0 and 3 busy blocks (so the command sent is not the first block); the twelve scene-node handles of the page's records as none (-1),
all set, alternating, only rows 0 to 7 and only rows 8 to 11 (rows 8, 9 and 11 are split in the model between two members); the game state inside
and outside the front-end mask (0x7C03FFFE); the page's blit absent, one block, or a chain of two. The queue operations (osRecvMesg, osSendMesg) are
registry calls with a declared answer, and so is scene_node_free (it makes registry calls of its own: the node is marked free, no shrink of the count); every other callee is direct (the reference runs them for real on the words given here)."""
import r3_b4_lib as L

TEMPLATE = {'addr': 0x800D6698, 'sym': b'audio_options_exit', 'ret': 'v'}
ROWS = 0x801102B4
POOL = 0x80142DD8
OPEN = 0x8011062C
BLIT = 0x80110630
GSTATE = 0x801174B4
NODES = 0x8012E700
BLIT_X = 0x80250000
BLIT_Y = 0x80250080
PATTERNS = [
    [None] * 12,
    list(range(12)),
    [k if k % 2 == 0 else None for k in range(12)],
    [k if k < 8 else None for k in range(12)],
    [k if k >= 8 else None for k in range(12)],
]


def seeds(D):
    out = []
    cases = [(0, 0, 0, 0, 0)]
    for pi in range(len(PATTERNS)):
        for gs in (1, 2, 0x40000):
            for blit in (0, 1, 2):
                cases.append((1, pi, gs, blit, 0 if (pi + blit) % 2 == 0 else 3))
    for op, pi, gs, blit, busy in cases:
        w = {}
        L.put8(w, OPEN, op)
        w[GSTATE] = gs
        for j in range(128):
            L.put8(w, POOL + 24 * j + 3, 1 if j < busy else 0)
        for k in range(12):
            h = PATTERNS[pi][k]
            w[ROWS + 64 * k + 4] = 0xFFFFFFFF if h is None else h + 2
        w[0x80156990] = 30                                          # scene_node_count
        for n in range(20):
            L.put16(w, NODES + 68 * n + 0x14, 7)                    # node ids (not free)
            L.put16(w, NODES + 68 * n + 0x16, 0xFFFF)               # child, sibling: none
            L.put16(w, NODES + 68 * n + 0x18, 0xFFFF)
        if blit:
            w[BLIT] = BLIT_X
            L.put16(w, BLIT_X + 0x34, 5)
            w[BLIT_X + 0x3C] = BLIT_Y if blit == 2 else 0
            L.put16(w, BLIT_Y + 0x34, 6)
            w[BLIT_Y + 0x3C] = 0
            w[0x80149788] = 3                                       # hud.blit_active_count
            w[0x80149450] = 0x80250100
            w[0x80149454] = BLIT_X
            w[0x80149458] = BLIT_Y
        cmd = POOL + 24 * busy
        kids = [D.kid(0x80007270, [0x80142728, 0, 1]), D.kid(0x800075E0, [0x80142728, 0, 0]), D.kid(0x800075E0, [0x801427A8, cmd, 0])]
        if op:
            for k in range(12):
                h = PATTERNS[pi][k]
                if h is not None:
                    node = NODES + 68 * (h + 2)
                    kids.append(D.kid(0x80090088, [h + 2, 0, 0], 0, [(node + 0x14, 0xFFFFFFFF)]))
        if op and blit:
            # RemoveBlit(X) (a registry call: the page's blit is a record the harness holds as a token): the pool is [P0, X, Y] with 3 active
            if blit == 1:
                chg = [(0x80149788, 2), (0x80149454, BLIT_Y), (0x80149458, BLIT_X), (0x80140C74 + 0x30, 0x200)]
            else:
                chg = [(0x80149788, 1), (0x80149454, BLIT_Y), (0x80149458, BLIT_X), (0x80140C74 + 0x30, 0x200), (0x80140C94 + 0x30, 0x200)]
            kids.append(D.kid(0x800B358C, [BLIT_X], 0, chg))
        out.append({'args': [], 'words': w, 'kids': kids})
    return out
