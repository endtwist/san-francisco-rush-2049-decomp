"""Seeds for inflate_io_wait (0x80004A10), which no session calls: the buffer selector 0 and 1 (fill buffer 0x80084A50 / 0x80085A50, the
other one is returned), a queue wait that fails once or twice (-1) before it succeeds, selectors other than 0 and 1 (not 1: the
first buffer), and a selector word with high bits (the xor 1 keeps them). Entry only; the
reference records the result (seed_cases.py); the callee log is declared (the wait's message slot is the stack word of the original's
frame: seed sp 0x8081A5F8 makes it 0x8081A5F0) and checked against what the reference calls.
The reference runs osRecvMesg for real, so the wait's queue (the inflate DMA completion queue boot_pi_queue, 8 slots, at 0x80035428) is stated as the game
holds it (the session images: both thread queues the null queue 0x8002C3D0, message buffer 0x8002F160) with the completion message of the previous window
DMA in it (validCount 1): the call the game makes after a DMA was started. A wait that fails first (an empty queue) is not a seed: no-block receives on an
empty queue fail until the PI interrupt posts the message, which the harness does not raise, so such a call never ends. Run without --base-images: its queue
overlay (the images' empty queue) would replace the stated one."""
TEMPLATE = {'addr': 0x80004A10, 'sym': b'inflate_io_wait', 'ret': 'i', 'sp': 0x8081A5F8}
RECV, INVAL, DMA = 0x80007270, 0x800084E0, 0x80008630
Q, MSG = 0x80035428, 0x8081A5F0
NULLQ, QBUF = 0x8002C3D0, 0x8002F160
TOGGLE, SRC = 0x80035480, 0x800354A0
A, B = 0x80085A50, 0x80084A50


def seed(D, toggle, src, fails=0, first=0):
    fill = A if toggle == 1 else B
    kids = [D.kid(RECV, [Q, MSG, 0], 0xFFFFFFFF) for _ in range(fails)] + [D.kid(RECV, [Q, MSG, 0], 0)]
    kids += [D.kid(INVAL, [fill, 4096]), D.kid(DMA, [0x80035488, 0, 0, src, fill, 4096, Q], 0)]
    words = {TOGGLE: toggle, SRC: src, Q: NULLQ, Q + 4: NULLQ, Q + 8: 1, Q + 12: first, Q + 16: 8, Q + 20: QBUF, QBUF + 4 * first: 0}
    return {'args': [], 'words': words, 'kids': kids}


def seeds(D):
    out = []
    # the source offsets are those of the game's LZSS streams (the resources of tools/standalone/extract.py's manifest: the native read is served from
    # the resources folder, which ships no code and no unused ROM): 0x3A120, the window the recorded sessions read last (gLzssSrc 0x3B120 after it),
    # 0x379C0 the start of res 006 (musyx bank a) and 0x38660 the start of res 007
    for toggle in (0, 1, 2, 0x80000001, 0xFFFFFFFF):
        out.append(seed(D, toggle, 0x3A120))
    out.append(seed(D, 0, 0x379C0, first=7))     # the message in the last slot: the queue's first index wraps to 0
    out.append(seed(D, 1, 0x38660, first=3))
    return out
