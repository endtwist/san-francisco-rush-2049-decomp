#!/usr/bin/env python3
"""make_resources.py RESDIR — write the cartridge-derived game data the native
boot (gamecore/boot, docs/072) loads into the RDRAM mirror, into the single
resources folder RESDIR/data/ (docs/056 sec. 9: one resources folder, no ROM
step at run time; this is the one-time extraction, like the texture export).

Files (all decoded with the ROM's own formats; tools/census/restable.py +
romimg.py, read-only):
  data/boot.bin          cartridge 0x1000..0x101000: the 1 MB the IPL3 copies to
                         0x80000400 at power-on (observed DMA, docs/052)
  data/code_XXXXXX.bin   code images inflate_rom (0x80006814) writes, keyed by
                         their ROM offset: game code 0xB0CB10 -> 0x80086A50,
                         overlays *(0x8002B020) / *(0x8002B024) -> 0x8038A400
  data/NNN.bin           resource id NNN (decimal, 3 digits) as the loader
                         0x80097164 leaves it in RDRAM (raw / LZSS / DEFLATE
                         decoded), for every id of the ROM's 183-entry tables
  data/MANIFEST.txt      provenance: id, ROM offset, method, decoded size, sha1,
                         compressed bytes the ROM decoder reads (the LZSS
                         endpoint's double-buffered window state depends on it)

Nothing here is compiled into gamecore; the boot layer resolves a request by
the game's own tables in the mirror (id -> ROM offset 0x8011B5BC, method
0x80123564) and opens the matching file.
usage: python3 tools/playable/make_resources.py RESDIR   (ROM: $GC_ROM or the repo's .z64)
"""
import hashlib, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '../census'))
import restable, romimg  # noqa: E402


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    out = os.path.join(sys.argv[1], 'data')
    os.makedirs(out, exist_ok=True)
    r = romimg.rom()
    img, res = restable.load(romimg.Image(r))
    man = ['# tools/playable/make_resources.py (docs/072); ROM sha1 %s' % hashlib.sha1(r).hexdigest(),
           '# file\tid\trom\tmethod\tsize\tsha1\tconsumed']

    def put(name, data, meta, used=None):
        open(os.path.join(out, name), 'wb').write(data)
        man.append('%s\t%s\t%s\t%s' % (name, meta, hashlib.sha1(data).hexdigest(), '-' if used is None else '0x%X' % used))

    put('boot.bin', r[0x1000:0x101000], '-\t0x001000\tipl3\t0x100000')
    for off in (romimg.GAME_ROM, img.ovl_rom['a'], img.ovl_rom['b']):
        d, _ = romimg.inflate_at(r, off)
        put('code_%06X.bin' % off, d, '-\t0x%06X\tdeflate\t0x%X' % (off, len(d)))
    for e in res:
        try:
            d, used = restable.decode(r, e)
        except Exception as ex:      # an id whose stream does not decode is reported, not invented
            man.append('# id %d: not decodable (%s)' % (e['id'], ex))
            continue
        if e['method'] != 0 and len(d) != e['size']:
            man.append('# id %d: decoded %d bytes, table size %d' % (e['id'], len(d), e['size']))
        put('%03d.bin' % e['id'], d, '%d\t0x%06X\t%s\t0x%X' % (e['id'], e['rom'], restable.METHODS.get(e['method'], '?'), len(d)), used)
    open(os.path.join(out, 'MANIFEST.txt'), 'w').write('\n'.join(man) + '\n')
    print('wrote %d files to %s' % (len(man) - 2, out))
    return 0


if __name__ == '__main__':
    sys.exit(main())
