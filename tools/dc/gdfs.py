"""Read-only ISO9660 reader for the Rush 2049 Dreamcast GD-ROM images.

Handles both the .gdi + 2352-byte raw .bin layout and the 2048-byte .iso layout.
Absolute LBAs from the filesystem are mapped onto the right track file using the
.gdi table (high-density area starts at LBA 45000; files can live in track 3 or
the last data track).

    python3 gdfs.py <disc dir>                 # list files
    python3 gdfs.py <disc dir> NAME [NAME...]  # print size/sha1
"""
import os, struct, sys, hashlib

class Disc:
    def __init__(self, d):
        self.dir = d
        gdi = [f for f in os.listdir(d) if f.lower().endswith('.gdi')][0]
        lines = open(os.path.join(d, gdi)).read().split('\n')
        self.tracks = []
        for ln in lines[1:]:
            p = ln.split()
            if len(p) < 6: continue
            num, lba, typ, secsz, fn = int(p[0]), int(p[1]), int(p[2]), int(p[3]), p[4]
            if typ != 4: continue
            path = os.path.join(d, fn)
            n = os.path.getsize(path) // secsz
            self.tracks.append((lba, lba + n, secsz, path))
        self.fh = {t[3]: open(t[3], 'rb') for t in self.tracks}
        pvd = self.sector(45016)
        assert pvd[1:6] == b'CD001', 'no PVD'
        root = pvd[156:190]
        self.files = {}
        self._walk(struct.unpack('<I', root[2:6])[0], struct.unpack('<I', root[10:14])[0], '/')

    def sector(self, lba):
        for a, b, ss, path in self.tracks:
            if a <= lba < b:
                f = self.fh[path]
                f.seek((lba - a) * ss + (16 if ss == 2352 else 0))
                return f.read(2048)
        raise ValueError('LBA %d not on any data track' % lba)

    def read(self, lba, size):
        out = bytearray()
        while len(out) < size:
            out += self.sector(lba); lba += 1
        return bytes(out[:size])

    def _walk(self, lba, size, prefix, depth=0):
        data = self.read(lba, size); i = 0
        while i < len(data):
            L = data[i]
            if L == 0:
                i = (i // 2048 + 1) * 2048; continue
            e = data[i:i + L]
            el = struct.unpack('<I', e[2:6])[0]; es = struct.unpack('<I', e[10:14])[0]
            nm = e[33:33 + e[32]].decode('latin1')
            if nm not in ('\x00', '\x01'):
                nm = nm.split(';')[0]
                if e[25] & 2:
                    if depth < 6: self._walk(el, es, prefix + nm + '/', depth + 1)
                else:
                    self.files[(prefix + nm).lstrip('/').upper()] = (el, es)
            i += L

    def get(self, name):
        lba, size = self.files[name.upper()]
        return self.read(lba, size)

if __name__ == '__main__':
    d = Disc(sys.argv[1])
    if len(sys.argv) == 2:
        for k, (l, s) in sorted(d.files.items()): print(s, k)
    for n in sys.argv[2:]:
        b = d.get(n); print(len(b), hashlib.sha1(b).hexdigest(), n)
