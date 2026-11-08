"""tools/audio/rec/tasks.py — reader for rsprec tasks.bin (see rsprec.c)."""
import struct, sys

def read_tasks(path):
    with open(path, 'rb') as f:
        data = f.read()
    off = 0
    while off + 24 <= len(data):
        magic, no, song, dptr, dsize, nch = struct.unpack_from('<6I', data, off)
        assert magic == 0x4B53544D, hex(magic)
        off += 24
        pre, post = {}, {}
        for _ in range(nch):
            a, l, ph = struct.unpack_from('<3I', data, off); off += 12
            (post if ph else pre).setdefault(a, data[off:off + l]); off += l
        yield dict(no=no, song=song, data_ptr=dptr, data_size=dsize, pre=pre, post=post)

if __name__ == '__main__':
    import collections
    n = 0; songs = collections.Counter(); nv = collections.Counter()
    for t in read_tasks(sys.argv[1]):
        n += 1; songs[t['song']] += 1
        for s in range(t['data_size']):
            sfd = t['pre'][t['data_ptr'] + s * 0xA10]
            act = 0
            for v in range(32):
                vb = sfd[0x10 + v * 0x50: 0x60 + v * 0x50]
                if struct.unpack_from('>H', vb, 0x2C)[0]: act += 1
                if struct.unpack_from('>I', vb, 0x44)[0]: break
            nv[act] += 1
    print('tasks', n, 'songs', dict(songs)); print('active voices/SFD', sorted(nv.items()))
