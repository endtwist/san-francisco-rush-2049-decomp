"""tools/audio/rec/slice.py IN.bin OUT.bin FIRST COUNT — copy recorded tasks [FIRST, FIRST+COUNT)
(rsprec format, unchanged) into a smaller file, e.g. a test fixture."""
import struct, sys
src, dst, first, count = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
data = open(src, 'rb').read(); off = 0; out = bytearray()
while off + 24 <= len(data):
    hdr = struct.unpack_from('<6I', data, off); start = off; off += 24
    for _ in range(hdr[5]):
        l = struct.unpack_from('<3I', data, off)[1]; off += 12 + l
    if first <= hdr[1] < first + count: out += data[start:off]
    if hdr[1] >= first + count: break
open(dst, 'wb').write(out); print(dst, len(out), 'bytes')
