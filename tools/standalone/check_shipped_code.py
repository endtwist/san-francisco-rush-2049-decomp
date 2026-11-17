#!/usr/bin/env python3
"""tools/standalone/check_shipped_code.py RESOURCES_DIR — no code in shipped data files (docs/077 sec. 11).

Every shipped manifest entry that lands in a code image (kinds data / ipl3 with a vram) is checked
against the project's function inventory, NOT against file names:
  * tools/plan/inventory/functions.csv   addr .. end of every inventoried function
  * tools/port/data/fninfo.tsv           addr + size
  * every port entry point registered in game/ (PPPortInfo rows `{ "name", 0xADDRu, ...` and
    wave-2 override files func_XXXXXXXX.c): at least the entry instruction (4 bytes), the full
    extent when one of the two tables above has it
A shipped byte inside any of these ranges is a FAIL (the batch-9 folder shipped dcache_create_dirty_range, 28
bytes inside boot_data_1, which no table listed by name). Exit 1 on any overlap."""
import glob, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


OVL_LO = 0x8038A400        # the overlay window: ovl_a (inventory "ovl1") or ovl_b ("ovl2")
IMG = {'ovl1': 'ovl_a', 'ovl2': 'ovl_b'}


def inventory():
    """[(lo, hi, image or None)]; image is set for the overlay window (two images share it)"""
    rs = {}
    ov = []
    for l in open(os.path.join(ROOT, 'tools/plan/inventory/functions.csv')):
        c = l.split(',')
        if len(c) > 3 and c[1].startswith('0x'):
            if c[0] in IMG:
                ov.append((int(c[1], 16), int(c[2], 16), IMG[c[0]])); continue
            rs[int(c[1], 16)] = max(rs.get(int(c[1], 16), 0), int(c[2], 16))
    for l in open(os.path.join(ROOT, 'tools/port/data/fninfo.tsv')):
        if l.startswith('#'):
            continue
        c = l.split('\t')
        if len(c) > 2:
            a = int(c[0], 16); rs[a] = max(rs.get(a, 0), a + int(c[1]))
    pat = re.compile(r'\{\s*"\w+",\s*0x([89][0-9A-Fa-f]{7})u?,')
    for f in glob.glob(os.path.join(ROOT, 'game', '**', '*.c'), recursive=True):
        try:
            t = open(f, errors='replace').read()
        except OSError:
            continue
        for m in pat.finditer(t):
            a = int(m.group(1), 16)
            if a < OVL_LO:     # overlay-window entries are image-ambiguous: the inventory has them per image
                rs[a] = max(rs.get(a, 0), a + 4)
        m = re.match(r'func_([0-9A-Fa-f]{8})\.c$', os.path.basename(f))
        if m:
            a = int(m.group(1), 16)
            if a < OVL_LO:
                rs[a] = max(rs.get(a, 0), a + 4)
    return sorted((a, e, None) for a, e in rs.items()) + ov


def main():
    res = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'Rush2049-Mac/Resources')
    man = os.path.join(res, 'data', 'MANIFEST.txt')
    inv = inventory()
    bad = n = 0
    for l in open(man):
        if l.startswith('#'):
            continue
        c = l.rstrip('\n').split('\t')
        if len(c) < 8 or c[0] == '-' or c[3] not in ('data', 'ipl3') or c[6] == '-':
            continue
        lo = int(c[6], 16); hi = lo + int(c[4], 16); n += 1
        for a, e, img in inv:
            if a < hi and e > lo and (img is None or img == c[7]):
                print('FAIL %s [0x%08X, 0x%08X) holds code of the function at 0x%08X..0x%08X' % (c[0], lo, hi, a, e))
                bad += 1
    print('%s check_shipped_code: %d shipped code-image data files vs %d inventoried functions, %d overlaps'
          % ('FAIL' if bad else 'PASS', n, len(inv), bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
