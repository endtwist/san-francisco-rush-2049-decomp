"""Seeds of round 2 task U6 for units no session calls: callback_init (0x80100D30), struct_callback_init (0x8010B528). Entry only: a blit of
the pool at 0x80146210 (64 bytes each), the one UpdateBlit callee call; the reference records the result (seed_cases.py)."""
BLITS = 0x80146210
# the templates of the functions of this spec (no session records them: seed_cases.py takes the one of --fn)
TEMPLATES = {0x80100D30: {'addr': 0x80100D30, 'sym': b'game/boot/callback_init.c', 'ret': 'i', 'sp': 0x8081A538}}
UPDATE = 0x80094EC8


def blit_callbacks(D):
    out = []
    for k in (0, 1, 7, 199):
        b = BLITS + 64 * k
        for image0, anim0 in ((0, 0), (0x80123456, 0x80999999), (0xFFFFFFFF, 1)):
            out.append({'args': [b], 'words': {b + 4: image0, b + 40: anim0, b: 0xFFFFFFFF, b + 52: 5}, 'kids': [D.kid(UPDATE, [b])]})
    return out


# pos_pull_toward_target_if_blocked (0x800C69C0): the ray hit or not; the normalize callee rewrote the vector or left it (a callee that
# changes nothing), so the vector the function builds is what moves the position.
import struct

RAY = 0x800ADD58
NORM = 0x8008E0B8
SP = 0x8081A620                      # the frame of the recorded calls: vec at SP - 0x40, scratch at SP - 0x30


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def pos_pull(D):
    out = []
    pos0, tgt0 = 0x80152820, 0x80152820 + 952            # game_car[0].pos and game_car[1].pos: two contiguous float triples
    for hit in (0, 1):
        for npos, tgt in (((1.0, 2.0, 3.0), (5.0, -2.0, 11.0)), ((0.0, 0.0, 0.0), (0.0, 0.0, 0.0)), ((-3.5, 8.0, 1.25), (0.5, 9.0, -1.25))):
            for rewrite in (0, 1):
                words = {pos0 + 4 * k: fb(npos[k]) for k in range(3)}
                words.update({tgt0 + 4 * k: fb(tgt[k]) for k in range(3)})
                kids = [D.kid(RAY, [tgt0, pos0, SP - 0x30, 0x3F000000, 1, 6], hit)]
                if hit:
                    chg = []
                    if rewrite:
                        chg = [(SP - 0x40 + 4 * k, fb(0.5 + k)) for k in range(3)]
                    kids.append(D.kid(NORM, [SP - 0x40], 0, chg))
                out.append({'args': [pos0, tgt0], 'words': words, 'kids': kids})
    return out
