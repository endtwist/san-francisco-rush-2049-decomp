#!/usr/bin/env python3
"""tools/standalone/closure.py [RESDIR] — static closure of references/rom-and-resources.md the
resources folder alone (no ROM): every cartridge request the game CAN make resolves to a
manifest entry, including paths no scripted run reaches (venue loads, other languages).

The requests are bounded by the game's own data, read from the SHIPPED data sections:
  * the resource loader 0x80097164 / request API 0x80097798 only take ids of the game's
    table: ROM offset 0x8011B5BC[id], method 0x80123564[id] (both game .data), decoded
    size 0x8002E580[id] (boot data) for id 0..182 (the table's length, loader bound);
    method 0 = raw PI DMA, 1 = LZSS, 2 = DEFLATE;
  * inflate_rom of code images: the game image 0xB0CB10 (immediate in main 0x80002238) and
    the overlays *(0x8002B020) / *(0x8002B024) (boot data, overlay loader 0x800A11E4);
  * PI DMA outside the loader: MusyX sample streaming (dma_list_next) reads inside the raw
    sample bank (id 9); boot_main's osPiReadIo of 0x00FFB000.. is past the 12 MB
    cartridge (open bus, no data).
Exit 0 iff every id / image has a manifest entry of the right kind and size.
"""
import os, struct, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
N_RES = 183
KIND = {0: 'raw', 1: 'lzss', 2: 'deflate'}


def main(argv):
    res = argv[1] if len(argv) > 1 else os.path.join(ROOT, 'Rush2049-Mac', 'Resources')
    d = os.path.join(res, 'data')
    ents = []
    for ln in open(os.path.join(d, 'MANIFEST.txt')):
        if ln.startswith('#'):
            continue
        c = ln.rstrip('\n').split('\t')
        if len(c) >= 10:
            ents.append(dict(file=c[0], id=c[1], rom=int(c[2], 16), kind=c[3], size=int(c[4], 16),
                             vram=int(c[6], 16) if c[6] != '-' else 0, image=c[7]))
    mem = {}
    for e in ents:
        if e['kind'] in ('data', 'ipl3') and e['image'] in ('boot', 'gamecode'):
            mem[e['vram']] = open(os.path.join(d, e['file']), 'rb').read()

    def w(a, n=4):
        for base, b in mem.items():
            if base <= a and a + n <= base + len(b):
                return int.from_bytes(b[a - base:a - base + n], 'big')
        raise KeyError('0x%08X not in a shipped data section' % a)

    bad = []
    for i in range(N_RES):
        rom, meth, size = w(0x8011B5BC + 4 * i), w(0x80123564 + 4 * i), w(0x8002E580 + 4 * i)
        k = KIND.get(meth)
        hit = [e for e in ents if e['rom'] == rom and e['kind'] == k]
        if not hit:
            bad.append('id %d: rom 0x%06X method %d: no manifest entry' % (i, rom, meth))
        elif hit[0]['size'] != size:
            bad.append('id %d: manifest %s size 0x%X, table size 0x%X' % (i, hit[0]['file'], hit[0]['size'], size))
    for name, rom in (('gamecode', 0xB0CB10), ('ovl_a', w(0x8002B020)), ('ovl_b', w(0x8002B024))):
        if not any(e['rom'] == rom and e['kind'] == 'image' and e['image'] == name for e in ents):
            bad.append('code image %s rom 0x%06X: no manifest entry' % (name, rom))
    raw = [e for e in ents if e['kind'] == 'raw']
    print('closure: %d table ids, 3 code images, %d raw (PI-addressable) resources: %s' %
          (N_RES, len(raw), ', '.join('%s [0x%06X, 0x%06X)' % (e['file'], e['rom'], e['rom'] + e['size']) for e in raw)))
    for b in bad:
        print('MISSING', b)
    print('closure: %s' % ('every loader request resolves by name' if not bad else '%d unresolved' % len(bad)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
