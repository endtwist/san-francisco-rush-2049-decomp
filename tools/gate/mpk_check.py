#!/usr/bin/env python3
"""mpk_check.py IMAGE... [--expect-notes N] — an independent check of 32 KB Controller Pak images (docs/111).

Written from the libultra file-system layout (os_pfs.h; the checks osPfsInitPak / __osCheckPackId /
__osPfsRWInode / osPfsChecker make), not from gamecore/boot, so it can judge what boot_pak.c formats and
what the game's own library (boot_pfs.c) writes:
  * pack ID: blocks 1, 3, 4, 6; at least one copy with a good checksum (14 big-endian halfwords: sum and sum
    of complements at +0x1C / +0x1E), the formatted bit (deviceid bit 0), one bank on a 32 KB pak;
  * inode table (page 1) and its mirror (page 2): byte 1 = low byte of the byte sum of entries 5..127, the two
    copies equal; entries are 1 (end of chain), 3 (free) or a page 5..127 of bank 0;
  * directory (pages 3-4, 16 x 32 bytes): every used entry (company and game code nonzero) starts a chain of
    in-range pages that ends with 1, no page used twice, no used page left marked free;
  * the free count = pages marked 3.
Prints one line per note; exit 1 on any violation (or a note count other than --expect-notes)."""
import sys


def u16(b, o):
    return b[o] << 8 | b[o + 1]


def check(path, expect_notes=None):
    b = open(path, 'rb').read()
    errs = []
    if len(b) != 0x8000:
        return ['%s: %d bytes, not 32768' % (path, len(b))], []
    good = []
    for blk in (1, 3, 4, 6):
        idb = b[blk * 32:blk * 32 + 32]
        cs = sum(u16(idb, j) for j in range(0, 28, 2)) & 0xFFFF
        ics = sum((~u16(idb, j)) & 0xFFFF for j in range(0, 28, 2)) & 0xFFFF
        if u16(idb, 0x1C) == cs and u16(idb, 0x1E) == ics:
            good.append(idb)
    if not good:
        errs.append('no pack ID copy with a good checksum')
    else:
        idb = good[0]
        if not (u16(idb, 0x18) & 1):
            errs.append('pack ID: formatted bit (deviceid bit 0) clear')
        if idb[0x1A] != 1:
            errs.append('pack ID: %d banks on a 32 KB pak' % idb[0x1A])
    ino = [u16(b, 0x100 + 2 * j) for j in range(128)]
    mino = [u16(b, 0x200 + 2 * j) for j in range(128)]
    s = sum(b[0x100 + 10:0x200]) & 0xFF
    if b[0x101] != s:
        errs.append('inode table checksum %02X, entries 5..127 sum to %02X' % (b[0x101], s))
    if ino[5:] != mino[5:] or b[0x101] != b[0x201]:
        errs.append('inode table and its mirror differ')
    for j in range(5, 128):
        v = ino[j]
        if v not in (1, 3) and not (v >> 8 == 0 and 5 <= (v & 0xFF) < 128):
            errs.append('inode %d = 0x%04X' % (j, v))
    used = {}
    notes = []
    for e in range(16):
        d = b[0x300 + 32 * e:0x320 + 32 * e]
        gc, cc, start = d[0] << 24 | d[1] << 16 | d[2] << 8 | d[3], u16(d, 4), u16(d, 6)
        if gc == 0 and cc == 0:
            if any(d):
                errs.append('directory %d: codes zero but bytes left' % e)
            continue
        if gc == 0 or cc == 0:
            errs.append('directory %d: half-empty entry' % e)
            continue
        pages, p = [], start
        while 5 <= p < 128:
            if p in used:
                errs.append('page %d used by notes %d and %d' % (p, used[p], e))
                break
            used[p] = e
            pages.append(p)
            p = ino[p]
            if p >> 8:
                errs.append('directory %d: chain leaves bank 0 (0x%04X)' % (e, p))
                break
        if p != 1:
            errs.append('directory %d: chain ends with 0x%04X, not 1' % (e, p))
        name = bytes(d[16:32]).rstrip(b'\0')
        notes.append('note %2d: company %04X game %08X status %02X ext %s name %s pages %d' %
                     (e, cc, gc, d[8], bytes(d[12:16]).hex(), name.hex(), len(pages)))
    for p, e in used.items():
        if ino[p] == 3:
            errs.append('page %d of note %d marked free' % (p, e))
    free = sum(1 for j in range(5, 128) if ino[j] == 3)
    notes.append('free pages %d' % free)
    if expect_notes is not None and len(notes) - 1 != expect_notes:
        errs.append('%d notes, expected %d' % (len(notes) - 1, expect_notes))
    return errs, notes


def main():
    args = sys.argv[1:]
    exp = None
    if '--expect-notes' in args:
        i = args.index('--expect-notes')
        exp = int(args[i + 1])
        del args[i:i + 2]
    bad = 0
    for p in args:
        errs, notes = check(p, exp)
        for n in notes:
            print('  %s: %s' % (p, n))
        for e in errs:
            print('FAIL  %s: %s' % (p, e))
        if errs:
            bad += 1
        else:
            print('PASS  %s: valid Controller Pak file system' % p)
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
