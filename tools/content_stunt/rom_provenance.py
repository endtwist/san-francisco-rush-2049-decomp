#!/usr/bin/env python3
"""ROM provenance of the exported arenas (plan 040 A.2: the ROM is the only
asset source). For each arena: raw-inflate the ROM stream that holds the
level (found by scanning the ROM for raw-deflate streams whose output
contains the level's placement-table header name, e.g. 'STUNT1'), then check
that the vertex records every exported instance's stream loads (G_VTX banks,
16-byte records; pointer-free data, so relocation cannot change them) occur
in the inflated ROM data, byte-for-byte except the vertex 'flag' short
(bytes 6-7; ignored by F3DEX2, rewritten by the game at load); and that
every exported texture's loaded texel block (first <= 512 B from SETTIMG) and
its TLUT (first 32 B) occur in it too.

usage: rom_provenance.py [--json out.json]    (needs the RDRAM dumps)
"""
import json, os, sys, zlib
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'lib'))
from rdram import RDRAM
import locate, textures

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
ROM = os.path.join(ROOT, 'San Francisco Rush 2049 (USA).z64')
DUMPS = os.environ.get('STUNT_DUMPS', os.path.join(ROOT, 'dumps', 'm64-stunt'))
IDS = {'stunt1': 'STUNT1', 'stunt2': 'STUNT2', 'stunt3': 'STUNT3', 'stunt4': 'STUNT4', 'obstacle1': 'OBSTACLE1'}


def streams(rom, lo=0x300000, hi=0xC00000):
    """All raw-deflate streams that inflate to >= 64 KB (offset -> bytes)."""
    hi = min(hi, len(rom))
    out = {}
    o = lo
    while o < hi:
        b = rom[o]
        if (b & 7) in (4, 5):        # BFINAL? + BTYPE=10 (dynamic) first block
            try:
                d = zlib.decompressobj(-15)
                data = d.decompress(rom[o:o + 0x200000])
                if d.eof and len(data) >= 0x10000:
                    out[o] = data
                    o += max(16, len(rom[o:o + 0x200000]) - len(d.unused_data))
                    o = (o + 15) & ~15
                    continue
            except zlib.error:
                pass
        o += 16
    return out


def vtx_banks(ram, cmds):
    a, banks = cmds, []
    for _ in range(200000):
        w0, w1 = ram.u32(a), ram.u32(a + 4)
        op = w0 >> 24
        if op == 0x01:
            banks.append((w1 | 0x80000000, ((w0 >> 12) & 0xFF) * 16))
        elif op == 0xDF:
            break
        a += 8
    return banks


def in_rom(b, blob):
    """16-byte vertex records equal except bytes 6-7 (the 'flag' short F3DEX2
    ignores: the game sets 0x4000 in it at runtime, ROM has 0x8000 -> RAM
    0xC000 on stunt1)."""
    n = len(b) // 16
    j = blob.find(b[:6])
    while j >= 0:
        if all(blob[j + 16 * r:j + 16 * r + 6] == b[16 * r:16 * r + 6] and
               blob[j + 16 * r + 8:j + 16 * r + 16] == b[16 * r + 8:16 * r + 16] for r in range(n)):
            return True
        j = blob.find(b[:6], j + 1)
    return False


def main():
    rom = open(ROM, 'rb').read()
    found = streams(rom)
    res = {}
    for name, tid in IDS.items():
        dump = os.path.join(DUMPS, name + '_t08.bin')
        if not os.path.exists(dump):
            print('SKIP', name, 'dump missing')
            continue
        key = tid.encode() + b'L'          # instance names, e.g. STUNT1L35
        cands = [o for o, d in found.items() if key in d]
        ram = RDRAM(dump)
        ob, obn, ib, _ = locate.find_track(ram, tid)
        obhd = locate.read_obhd(ram, ob, obn)
        insts = locate.read_instances(ram, ib, set(obhd))
        banks = set()
        for ins in insts:
            if ins['in_obhd']:
                banks.update(vtx_banks(ram, obhd[ins['name']]['cmds']))
        blob = b''.join(found[o] for o in cands)
        hit = sum(1 for a, n in banks if in_rom(ram.rd(a, n), blob))
        flags = sorted({'%04X' % ram.u16(a + 16 * r + 6) for a, n in banks for r in range(n // 16)})
        nbytes = sum(n for a, n in banks)
        man = json.load(open(os.path.join(ROOT, 'tools', 'content', 'meshes', name + '_textures.json')))
        tex_hit = 0
        for k, e in man.items():
            # references/display-lists-and-textures.md: keys are per-tile hashes; 'src' = RDRAM source of the
            # TMEM load, 'tmem' = the tile's word offset in it
            nb = min(512, (e['tile_w'] * e['tile_h'] * e['bits'] + 7) // 8)
            ok = ram.rd(int(e['src'], 16) + 8 * e['tmem'], nb) in blob
            if 'tlut' in e:
                ok = ok and ram.rd(int(e['tlut'], 16), 32) in blob
            tex_hit += ok
        res[name] = {'textures': len(man), 'textures_found_in_rom': tex_hit,'rom_streams': ['0x%06X' % o for o in cands],
                     'inflated_bytes': [len(found[o]) for o in cands],
                     'vtx_loads': len(banks), 'vtx_loads_found_in_rom': hit, 'vtx_bytes': nbytes,
                     'ram_vtx_flag_values': flags}
        print(name, res[name])
    if '--json' in sys.argv:
        json.dump(res, open(sys.argv[sys.argv.index('--json') + 1], 'w'), indent=1)
    return 0 if all(r['vtx_loads'] and r['vtx_loads_found_in_rom'] == r['vtx_loads'] and
                    r['textures_found_in_rom'] == r['textures'] for r in res.values()) else 1


if __name__ == '__main__':
    sys.exit(main())
