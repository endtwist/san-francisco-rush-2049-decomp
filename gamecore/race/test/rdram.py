"""rdram.py — read an 8 MB RDRAM dump (mupen word-swapped or big-endian) as
big-endian bytes; helpers for the race case generators (docs/066)."""
import array, struct

_c = {}


def load(path):
    if path in _c:
        return _c[path]
    d = open(path, "rb").read()
    if d[0xE6AF8:0xE6AFA] != b"\x27\xbd":
        w = array.array("I", d); w.byteswap(); d = w.tobytes()
    _c[path] = d
    return d


def u8(d, a): return d[a & 0x1FFFFFFF]
def s8(d, a): v = u8(d, a); return v - 256 if v > 127 else v
def u16(d, a): return struct.unpack_from(">H", d, a & 0x1FFFFFFF)[0]
def s16(d, a): return struct.unpack_from(">h", d, a & 0x1FFFFFFF)[0]
def u32(d, a): return struct.unpack_from(">I", d, a & 0x1FFFFFFF)[0]
def s32(d, a): return struct.unpack_from(">i", d, a & 0x1FFFFFFF)[0]
def f32(d, a): return struct.unpack_from(">f", d, a & 0x1FFFFFFF)[0]
