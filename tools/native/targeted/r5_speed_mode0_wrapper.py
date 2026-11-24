"""Seeds for speed_mode0_wrapper (0x800C92DC): no session calls it. snd_master_volume_queue (0x800C9210) is run with the last two arguments 1 and 0: it takes the
sound lock (osRecvMesg 0x80142728, declared), allocates a command (snd_cmd_alloc, 0x80091B00, declared: the first free slot of the pool, 0x80142DD8, marked used with id -1),
fills it (type byte 10, the blend clamped to 0..1 as a float word, the amount floored at 0, the bytes 1 and 0), gives the lock back and posts the command
(osSendMesg 0x800075E0 to the queue 0x801427A8, declared). The two float arguments take 0, -0.0, tiny and large values, values around the clamp edges (0.0, 1.0 and their
neighbours), negatives, infinities and NaNs; the slot's words hold junk the call must overwrite or keep. Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x800C92DC, 'sym': b'speed_mode0_wrapper', 'ret': 'v', 'sp': 0x8081A000}
RECV, SEND, LOCK, QUEUE, SLOT, ALLOC = 0x80007270, 0x800075E0, 0x80142728, 0x801427A8, 0x80142DD8, 0x80091B00


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def seed(D, blend, amount, junk=0):
    b = blend if isinstance(blend, int) else fb(blend)
    a = amount if isinstance(amount, int) else fb(amount)
    # word 0 of the slot: id (s16), kind byte, used byte (0 = free); the allocator sets id -1 and used 1 and leaves the kind byte
    w = {SLOT: (junk & 0xFF) << 8}
    if junk:
        for off in range(4, 16, 4):
            w[SLOT + off] = (junk * (off + 3)) & 0xFFFFFFFF
    kids = [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(ALLOC, [], SLOT, [(SLOT, 0xFFFF0001 | ((junk & 0xFF) << 8))]),
            D.kid(SEND, [LOCK, 0, 0], 0), D.kid(SEND, [QUEUE, SLOT, 0], 0)]
    return {'args': [('f', b), ('f', a)], 'words': w, 'kids': kids}


def seeds(D):
    out = []
    vals = [0.0, -0.0, 1.0e-30, 0.25, 0.5, 0.9999999, 1.0, 1.0000001, 1.5, 3.0, 100.0, 3.4e38, -1.0e-30, -0.5, -1.0, -100.0, -3.4e38]
    for blend in vals:
        for amount in (0.0, 0.5, 3.0, -0.25):
            out.append(seed(D, blend, amount))
    for amount in vals:
        out.append(seed(D, 0.75, amount))
        out.append(seed(D, 0.75, amount, junk=0x01010101))
    for bits in (0x7F800000, 0xFF800000, 0x7FC00000, 0xFFC00000, 0x00000001, 0x80000001):
        out.append(seed(D, bits, 2.0))
        out.append(seed(D, 0.5, bits))
        out.append(seed(D, bits, bits, junk=0x7F7F7F7F))
    return out
