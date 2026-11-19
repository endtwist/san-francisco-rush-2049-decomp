"""Seeds for gfx_fill_screen (0x800F7448), which no recorded session calls: five commands appended at the display-list cursor (gfxp,
0x801497C8): frame buffer = taskrec[frameidx].next_framebuffer (0x80156C5C, stride 128), screen size = video.width / video.height
(0x8002AFC0 / 0x8002AFC4), the colour argument in both halves of the fill word. The cursor points into dl_buffers (0x80124FE8, 8-byte
commands), the part of the display-list memory the native state maps, so the written words are compared. Entry only; the reference
records the result (seed_cases.py). The one call is osVirtualToPhysical of the frame buffer (KSEG0 / KSEG1 words, as the game's
buffers are)."""
TEMPLATE = {'addr': 0x800F7448, 'sym': b'', 'ret': 'v'}

CURSOR = 0x801497C8
WIDTH, HEIGHT = 0x8002AFC0, 0x8002AFC4
FRAMEIDX_WORD = 0x8015F72C          # frameidx is the byte at +1 of this word
FB = (0x80156C5C, 0x80156CDC)       # taskrec[0 / 1].next_framebuffer
BUF = 0x80124FE8


def seeds(D):
    out = []
    for color in (0x0000, 0x0001, 0xFFFF, 0x8000, 0x1234, 0xF801):
        for idx in (0, 1):
            for (w, h) in ((320, 240), (640, 480), (1, 1), (1024, 1024), (4096, 600), (0, 0)):
                for fb in (0x80300000, 0x8039C000, 0xA0123456, 0x80000000):
                    cur = BUF + 8 * ((color + w) % 40)
                    out.append({'args': [color],
                                'words': {CURSOR: cur, WIDTH: w, HEIGHT: h, FRAMEIDX_WORD: idx << 16, FB[idx]: fb},
                                'kids': [D.kid(0x8000D5C0, [fb], fb & 0x1FFFFFFF)]})
    return out
