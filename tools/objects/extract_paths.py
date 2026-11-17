#!/usr/bin/env python3
"""Extract animated-object paths (PTHD + PATH sections) straight from the ROM.

Track resources are raw-DEFLATE streams in the cart ROM. Each
inflates to a container whose tail is a section table of 12-byte entries
(tag[4], u32 offset, u32 count|size): IMAG TXLD OBHD PLHD TXHD OBJS PATH PTHD.
On load the game places the container at a base (Track 1: 0x80222200) and
relocates pointer fields by +base.

  PathPt  (0x44): pos[3] dir[3] scale[3] quat[4] len time speed flags
  PthdRec (0x24): name[16] flags npts sfx link path anim

Usage:
  extract_paths.py scan                       # list ROM streams with PTHD
  extract_paths.py dump <romoff> <out.json> [--base 0x80222200]
                       [--verify <rdram dump>]  # compare vs live RDRAM
"""
import sys, zlib, struct, json, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROM = os.environ.get('GC_ROM', '/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64')

def inflate_at(rom, off):
    d = zlib.decompressobj(-15)
    out = d.decompress(rom[off:off + 0x400000], 0x800000)
    return out, 0x400000 - len(d.unused_data)

def sections(buf):
    i = buf.rfind(b'PTHD')
    if i < 0: return None
    # walk back over 12-byte entries while tags are 4 uppercase letters
    j = i
    while j - 12 >= 0 and all(65 <= c <= 90 for c in buf[j-12:j-8]): j -= 12
    secs = {}
    for k in range(j, i + 12, 12):
        tag = buf[k:k+4].decode()
        off, cnt = struct.unpack('>II', buf[k+4:k+12])
        secs[tag] = (off, cnt)
    return secs

def f32s(b, o, n): return list(struct.unpack('>%df' % n, b[o:o+4*n]))

def parse(buf, base):
    secs = sections(buf)
    poff, pcount = secs['PTHD']
    paoff, pasize = secs['PATH']
    recs = []
    for k in range(pcount):
        o = poff + k * 0x24
        name = buf[o:o+16].split(b'\0')[0].decode('ascii', 'replace')
        flags, npts, sfx, link, path, anim = struct.unpack('>IhhIIi', buf[o+16:o+36])
        keys = []
        for i in range(npts):
            q = path + i * 0x44
            keys.append(dict(pos=f32s(buf, q, 3), dir=f32s(buf, q+12, 3), scale=f32s(buf, q+24, 3),
                             quat=f32s(buf, q+36, 4), len=f32s(buf, q+52, 1)[0],
                             time=f32s(buf, q+56, 1)[0], speed=f32s(buf, q+60, 1)[0],
                             flags=struct.unpack('>I', buf[q+64:q+68])[0]))
        recs.append(dict(index=k, name=name, flags=flags, npts=npts, sfx=sfx,
                         link=(link + base) if link else base, link_off=link,
                         path_addr=path + base, path_off=path, anim_field=anim, keys=keys))
    return secs, recs

def main():
    rom = open(ROM, 'rb').read()
    if sys.argv[1] == 'scan':
        for off in range(0, len(rom) - 16):
            d = zlib.decompressobj(-15)
            try: head = d.decompress(rom[off:off+0x800])
            except zlib.error: continue
            if len(head) < 0x400: continue
            try: buf, used = inflate_at(rom, off)
            except zlib.error: continue
            s = sections(buf)
            if s and 'PATH' in s:
                print('ROM %06X inflated %X used %X PTHD %d recs' % (off, len(buf), used, s['PTHD'][1]), flush=True)
        return
    off = int(sys.argv[2], 16); outp = sys.argv[3]
    base = 0x80222200
    if '--base' in sys.argv: base = int(sys.argv[sys.argv.index('--base') + 1], 16)
    buf, used = inflate_at(rom, off)
    secs, recs = parse(buf, base)
    res = dict(meta=dict(source='ROM raw-deflate stream', rom_offset=off, rom_bytes=used,
                         inflated=len(buf), load_base=base,
                         sections={k: dict(off=v[0], n=v[1]) for k, v in secs.items()},
                         units='ft, s, ft/s', key_layout='PathPt 0x44, references/tracks-and-roads.md'),
               paths=recs)
    if '--verify' in sys.argv:
        from rdram import Ram
        r = Ram(sys.argv[sys.argv.index('--verify') + 1])
        pa, psz = secs['PATH']
        a0 = base + pa
        live = r.rd(a0, psz); romb = buf[pa:pa+psz]
        diff = [i for i in range(0, psz, 4) if live[i:i+4] != romb[i:i+4]]
        # only allowed runtime change: key flag bit 0x1000 (set on key 0 at load)
        bad = [i for i in diff if not (i % 0x44 == 0x40 and
               (struct.unpack('>I', live[i:i+4])[0] ^ struct.unpack('>I', romb[i:i+4])[0]) == 0x1000)]
        print('verify PATH: %d words differ, %d not explained by key-flag bit 0x1000' % (len(diff), len(bad)))
        pt, n = secs['PTHD']
        nbad = 0
        for k in range(n):
            lo = r.rd(base + pt + k*0x24, 0x24); ro = buf[pt + k*0x24: pt + k*0x24 + 0x24]
            if lo[:16] != ro[:16] or lo[0x14:0x18] != ro[0x14:0x18]: nbad += 1; continue
            lp, ll = struct.unpack('>II', lo[0x18:0x20]); rp, rl = struct.unpack('>II', ro[0x18:0x20])
            if lp != rp + base or ll != rl + base: nbad += 1
        print('verify PTHD: %d/%d records mismatch in name/npts/sfx/relocated ptrs' % (nbad, n))
        res['meta']['verified_against'] = sys.argv[sys.argv.index('--verify') + 1]
        res['meta']['verify'] = dict(path_words_diff=len(diff), path_unexplained=len(bad), pthd_bad=nbad)
        if bad or nbad: sys.exit(1)
    json.dump(res, open(outp, 'w'), indent=1)
    print('wrote', outp, len(recs), 'paths', sum(len(p['keys']) for p in recs), 'keys')

main()
