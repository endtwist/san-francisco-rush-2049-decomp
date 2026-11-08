#!/usr/bin/env python3
"""Reader for the Atari Games "FSYS" filesystem on San Francisco Rush 2049
arcade hard-disk images (MAME CHD v5).  Reference/comparison use only.

Never decompresses a whole CHD: sectors are pulled on demand with
`chdman extractraw --inputstartbyte/--inputbytes` into a small temp file and
cached in 256 KiB chunks.

Format (reversed from the data, all little-endian, 512-byte sectors):
  Optional MBR at sector 0 (Tournament Edition): FSYS lives in partition type 0x8F
  (starting at sector 1); all FSYS LBAs below are relative to the partition start.
  LBA 1   home block   u32 0xFEEDF00D, u16 minor=5, u16 major=1, u16 hb_size=0x68,
                       ..., u16 fh_ptrs=20 (@0x10), ..., u32 index_lba[3] (@0x44: alt0=2),
                       u32 max_lba (@0x5C)
  file header (1 sector): u32 magic (0xC0EDBABE file, 0xF00DFACE index file),
       u32 size_bytes, u32 sectors_alloc, u8 gen?, u8 type (2=dir, 4=file), u16 0,
       u32 0, u32 0,
       @0x18 alt0 extents: 20 x (u32 lba, u32 nsect)
       @0xB8 alt1 extents, @0x158 alt2 extents  (mirror copies)
  index file (file id 0, header at LBA 2): size/12 entries of u32 hdr_lba[3]
       (one header LBA per mirror); entry n = header of file id n.  0 = unused,
       bit31 set = free slot (low bits chain to the next free slot).
  directory data: packed entries  u24 file_id, u8 generation, u8 namelen
       (incl NUL), name\0 ; includes '.' and '..'.  Root directory = file id 2.
"""
import atexit, os, shutil, struct, subprocess, sys, tempfile

SECT = 512
CHUNK = 256 * 1024
CHDMAN = '/opt/homebrew/bin/chdman'


class Disk:
    def __init__(self, chd):
        self.chd = chd
        self.base = 0          # partition start (sectors); FSYS LBAs are relative to it
        self.cache = {}
        self.tmpdir = tempfile.mkdtemp(prefix='fsys_')
        atexit.register(shutil.rmtree, self.tmpdir, True)

    def _chunk(self, n):
        if n not in self.cache:
            out = os.path.join(self.tmpdir, 'c.bin')
            subprocess.run([CHDMAN, 'extractraw', '-i', self.chd, '-o', out,
                            '--inputstartbyte', str(n * CHUNK), '--inputbytes', str(CHUNK), '-f'],
                           check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            with open(out, 'rb') as f:
                self.cache[n] = f.read()
            os.remove(out)
            if len(self.cache) > 256:          # keep memory bounded (~64 MiB)
                self.cache.pop(next(iter(self.cache)))
        return self.cache[n]

    def read(self, off, n):
        buf = bytearray()
        while n > 0:
            c, o = divmod(off, CHUNK)
            take = min(n, CHUNK - o)
            buf += self._chunk(c)[o:o + take]
            off += take; n -= take
        return bytes(buf)

    def read_big(self, off, n, out_path):
        """Stream a large range straight to a file (no caching)."""
        subprocess.run([CHDMAN, 'extractraw', '-i', self.chd, '-o', out_path,
                        '--inputstartbyte', str(off), '--inputbytes', str(n), '-f'],
                       check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

    def sectors(self, lba, cnt=1):
        return self.read((self.base + lba) * SECT, cnt * SECT)


class Header:
    def __init__(self, raw, lba):
        self.lba = lba
        self.magic, self.size, self.alloc = struct.unpack_from('<III', raw, 0)
        self.gen, self.type = raw[12], raw[13]
        self.extents = []
        for i in range(20):
            l, c = struct.unpack_from('<II', raw, 0x18 + 8 * i)
            if c == 0:
                break
            self.extents.append((l, c))
        self.raw = raw

    @property
    def is_dir(self):
        return self.type == 2


class Fsys:
    def __init__(self, chd):
        self.disk = Disk(chd)
        self.partitions = []
        mbr = self.disk.read(0, SECT)
        if mbr[510:512] == b'\x55\xaa':
            for i in range(4):
                e = mbr[0x1BE + 16 * i:0x1CE + 16 * i]
                typ, start, cnt = e[4], *struct.unpack_from('<II', e, 8)
                if cnt:
                    self.partitions.append((i + 1, typ, start, cnt))
                if typ == 0x8F:                 # Atari FSYS partition
                    self.disk.base = start
        hb = self.disk.sectors(1)
        assert struct.unpack_from('<I', hb, 0)[0] == 0xFEEDF00D, 'no FSYS home block'
        self.max_lba = struct.unpack_from('<I', hb, 0x5C)[0]
        idx_lba = struct.unpack_from('<I', hb, 0x44)[0]
        ih = Header(self.disk.sectors(idx_lba), idx_lba)
        data = self.read_header_data(ih)
        self.index = [struct.unpack_from('<III', data, 12 * i) for i in range(len(data) // 12)]

    def header(self, fid):
        lba = self.index[fid][0]
        if lba == 0 or lba >= self.max_lba:
            return None
        h = Header(self.disk.sectors(lba), lba)
        if h.magic not in (0xC0EDBABE, 0xF00DFACE):
            return None
        return h

    def read_header_data(self, h, limit=None):
        want = h.size if limit is None else min(h.size, limit)
        buf = bytearray()
        for l, c in h.extents:
            if len(buf) >= want:
                break
            buf += self.disk.sectors(l, min(c, (want - len(buf) + SECT - 1) // SECT))
        if len(buf) < want:
            raise IOError('extents short: have %d want %d (extension headers?)' % (len(buf), want))
        return bytes(buf[:want])

    def extract(self, h, out_path):
        """Write a file's contents to out_path, streaming each extent."""
        with open(out_path, 'wb') as out:
            left = h.size
            for l, c in h.extents:
                n = min(c * SECT, left)
                if n <= 0:
                    break
                if n > 4 * CHUNK:
                    tmp = out_path + '.part'
                    self.disk.read_big((self.disk.base + l) * SECT, n, tmp)
                    with open(tmp, 'rb') as t:
                        out.write(t.read())
                    os.remove(tmp)
                else:
                    out.write(self.disk.sectors(l, (n + SECT - 1) // SECT)[:n])
                left -= n

    def listdir(self, fid):
        h = self.header(fid)
        data = self.read_header_data(h)
        p, out = 0, []
        while p + 5 <= len(data):
            fid2 = data[p] | data[p + 1] << 8 | data[p + 2] << 16
            gen, ln = data[p + 3], data[p + 4]
            if ln == 0:
                break
            name = data[p + 5:p + 5 + ln].split(b'\0')[0].decode('latin-1')
            out.append((name, fid2, gen))
            p += 5 + ln
        return out

    def walk(self, fid=2, path=''):
        for name, cid, gen in sorted(self.listdir(fid)):
            if name in ('.', '..'):
                continue
            h = self.header(cid)
            full = path + '/' + name
            yield full, cid, h
            if h is not None and h.is_dir:
                yield from self.walk(cid, full)

    def lookup(self, path):
        fid = 2
        for part in [p for p in path.split('/') if p]:
            m = {n.upper(): c for n, c, g in self.listdir(fid)}
            fid = m[part.upper()]
        return fid, self.header(fid)


def main():
    import argparse
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('chd')
    ap.add_argument('--extract', nargs=2, metavar=('PATH', 'OUT'))
    a = ap.parse_args()
    fs = Fsys(a.chd)
    if a.extract:
        fid, h = fs.lookup(a.extract[0])
        fs.extract(h, a.extract[1])
        return
    tot = 0
    print('# %s  index entries=%d  fs max_lba=%d' % (os.path.basename(a.chd), len(fs.index), fs.max_lba))
    for p in fs.partitions:
        print('# MBR partition %d: type 0x%02X start %d count %d' % p)
    print('# FSYS base sector %d' % fs.disk.base)
    print('# %-6s %-4s %12s %5s  %s' % ('fid', 'type', 'bytes', 'ext', 'path'))
    for full, cid, h in fs.walk():
        if h is None:
            print('  %-6d %-4s %12s %5s  %s' % (cid, '??', '-', '-', full)); continue
        t = 'DIR' if h.is_dir else 'file'
        if not h.is_dir:
            tot += h.size
        print('  %-6d %-4s %12d %5d  %s%s' % (cid, t, h.size, len(h.extents), full, '/' if h.is_dir else ''))
    print('# total file bytes: %d' % tot)
    seen = {0, 1, 2} | {cid for _, cid, _ in fs.walk()}
    free = [i for i, e in enumerate(fs.index) if e[0] & 0x80000000]   # free-slot chain
    print('# free index slots (bit31 set = free-list link): %d' % len(free))
    orphans = [i for i, e in enumerate(fs.index) if e[0] and not e[0] & 0x80000000 and i not in seen]
    print('# index entries in use but not reachable from / : %d' % len(orphans))
    for i in orphans:
        h = fs.header(i)
        if h is None:
            print('#   orphan fid %d: header LBA %d invalid' % (i, fs.index[i][0])); continue
        head = fs.read_header_data(h, 64) if h.size else b''
        print('#   orphan fid %d: %s size=%d head=%r' % (i, 'DIR' if h.is_dir else 'file', h.size, head[:48]))


if __name__ == '__main__':
    main()
