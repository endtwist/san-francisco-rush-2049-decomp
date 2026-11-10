"""tools/audio/boot/rd.py — load an RDRAM dump (raw / .gz, big- or word-swapped little-endian) as big-endian bytes."""
import gzip, struct, sys

def load(path):
    d = gzip.open(path).read() if path.endswith('.gz') else open(path, 'rb').read()
    w = struct.unpack_from('>I', d, 0x2C3E0)[0]
    if not (0x80000000 <= w < 0x80800000):
        a = bytearray(d)
        for i in range(0, len(a) - 3, 4):
            a[i:i + 4] = a[i:i + 4][::-1]
        d = bytes(a)
    return d

def u32(d, a): return struct.unpack_from('>I', d, a & 0x7FFFFF)[0]
def u16(d, a): return struct.unpack_from('>H', d, a & 0x7FFFFF)[0]
def u8(d, a): return d[a & 0x7FFFFF]

if __name__ == '__main__':
    d = load(sys.argv[1])
    for t in sys.argv[2:]:
        a = int(t, 16)
        print('%08X: %s' % (a, ' '.join('%08X' % u32(d, a + 4 * i) for i in range(8))))
