"""Helpers of the round 5 U11 seed specs (frontend and audio units): big-endian words with a byte, halfword or word of the game state set inside the word
the N64 address names, the surrounding bytes held at distinct fill values (so that a write to the wrong byte shows), and the usual value lists."""
import struct

FILL = (0xA5, 0x5A, 0xC3, 0x3C)


def put(words, addr, width, value, fill=True):
    """set `value` (width 1, 2 or 4 bytes) at `addr` (aligned to its width) inside the big-endian word of `words` that holds it"""
    base = addr & ~3
    w = words.get(base)
    if w is None:
        w = (FILL[0] << 24 | FILL[1] << 16 | FILL[2] << 8 | FILL[3]) if fill else 0
    sh = 32 - 8 * ((addr & 3) + width)
    mask = ((1 << (8 * width)) - 1) << sh
    words[base] = (w & ~mask & 0xFFFFFFFF) | ((value << sh) & mask)
    return words


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


BYTES = (0, 1, 2, 3, 0x7E, 0x7F, 0x80, 0x81, 0xFE, 0xFF)
HALVES = (0, 1, 2, 0x7FFF, 0x8000, 0x8001, 0xFFFE, 0xFFFF, 0x3FFF, 0x4000, 0x1234)
WORDS = (0, 1, 2, 0x7F, 0x80, 0xFF, 0x3FFF, 0x4000, 0x7FFFFFFF, 0x80000000, 0x80000001, 0xFFFFFFFE, 0xFFFFFFFF, 0x12345678, 0x00010000)
