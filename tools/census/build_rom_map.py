#!/usr/bin/env python3
"""Regenerate tools/census/rom_map.json: every byte of the 12 MB ROM labelled.

Sources (ROM only, plus observation logs for the 'observed' fields):
  * resource table decoded from the loader 0x80097164 (see restable.py)
  * boot segment layout: splat.us.yaml (code to ROM 0x283D0), OSTask structs (ucode
    addresses, read from RDRAM at 0x80156BF0 gfx / 0x80155248 audio: rspboot 0x80027DD0+0xD0,
    F3DEX2 text 0x80028CC0, data 0x8002DDF0; audio text 0x8002A050, data 0x8002E210)
  * code images: game code 0xB0CB10 (boot data hard-codes it), overlays via 0x8002B020/24
  * observed loads: tools/census/observed.json (written by analyze.py from PI-DMA logs)
usage: build_rom_map.py [--out rom_map.json]"""
import json, os, sys, hashlib, zlib, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import romimg, restable
from labels import label_for, STATIC_REFS

HERE = os.path.dirname(os.path.abspath(__file__))
V = 0x7FFFF400   # boot vram - rom

def build():
    img, res = restable.load()
    r = img.r
    assert len(r) == 0xC00000
    regions = []
    def add(s, e, name, kind, **kw):
        assert e > s, (name, hex(s), hex(e))
        d = dict(start='0x%06X' % s, end='0x%06X' % e, size=e - s, name=name, kind=kind)
        d.update(kw); regions.append(d)
    # --- boot segment (IPL3 copies ROM 0x1000.. to 0x80000400)
    add(0x0, 0x40, 'rom_header', 'header', note='internal name %r, id %r' % (r[0x20:0x34].decode('ascii', 'replace').strip(), r[0x3B:0x3F].decode('ascii', 'replace')))
    add(0x40, 0x1000, 'ipl3', 'boot', note='CIC boot code; copies ROM 0x1000+0x100000 to 0x80000400 (observed DMA)')
    add(0x1000, 0x283D0, 'boot_code', 'code', vram='0x80000400', note='libultra/libc/scheduler/inflate/LZSS + boot-tail code (splat.us.yaml)')
    add(0x283D0, 0x289D0, 'boot_rodata', 'data', vram='0x800277D0')
    add(0x289D0, 0x28AA0, 'ucode_rspboot_text', 'ucode', vram='0x80027DD0', note='OSTask.ucode_boot, size 0xD0')
    add(0x28AA0, 0x298C0, 'boot_data_0', 'data', vram='0x80027EA0')
    add(0x298C0, 0x2AC50, 'ucode_f3dex_text', 'ucode', vram='0x80028CC0', note='gfx OSTask.ucode; "F3DEX.NoN fifo 2.08" (data string)')
    add(0x2AC50, 0x2BB80, 'ucode_audio_text', 'ucode', vram='0x8002A050', note='audio OSTask.ucode ("N64 RSP mixer V1.1"); RSP code ends at 0x2BB7C (jr), zero fill to 0x2BB80')
    add(0x2BB80, 0x2E9F0, 'boot_data_1', 'data', vram='0x8002AF80', note='incl. overlay ROM pointers 0x8002B020/24, deflate tables, libc strings')
    add(0x2E9F0, 0x2EE10, 'ucode_f3dex_data', 'ucode', vram='0x8002DDF0', note='gfx OSTask.ucode_data (0x420)')
    add(0x2EE10, 0x2F040, 'ucode_audio_data', 'ucode', vram='0x8002E210', note='audio OSTask.ucode_data (task size 0x800 = DMEM max; table ends at 0x2F040)')
    add(0x2F040, 0x2F4E0, 'boot_data_2', 'data', vram='0x8002E440', note='build stamp "07-17-00 02:26:18 MERRILL BLACKOUT", default DLs, resource SIZE table 0x8002E580, language byte 0x8002E860')
    # --- resources
    obs = {}
    op = os.path.join(HERE, 'observed.json')
    if os.path.exists(op):
        obs = json.load(open(op)).get('resources', {})
    ents = []
    for e in res:
        d, used = restable.decode(r, e)
        assert len(d) == e['size'], e['id']
        ents.append((e['rom'], e['rom'] + used, e, d))
    ents.sort(key=lambda x: x[0])
    cur = 0x2F4E0
    prev = None
    for s, end, e, d in ents:
        if s > cur and prev is not None and s - cur >= 8 and struct.unpack('<II', r[cur:cur + 8]) == (zlib.crc32(prev[1]) & 0xFFFFFFFF, len(prev[1])):
            # gzip-style trailer of the previous DEFLATE stream: CRC32 + ISIZE of its decoded data
            add(cur, cur + 8, 'res%03d_trailer' % prev[0]['id'], 'trailer', bytes=r[cur:cur + 8].hex(),
                note='CRC32 0x%08X + ISIZE 0x%X (little-endian) of decoded res%03d; not read by the loader' % (zlib.crc32(prev[1]) & 0xFFFFFFFF, len(prev[1]), prev[0]['id']))
            cur += 8
        if s > cur:
            gap = r[cur:s]
            if set(gap) == {0} and s - cur < 16:
                add(cur, s, 'pad', 'padding', fill='0x00')
            else:
                add(cur, s, 'unreferenced_0x%06X' % cur, 'unreferenced', bytes=gap.hex(), note='not covered by any resource stream')
        lab = label_for(e['id'])
        o = obs.get(str(e['id']), {})
        if lab.get('note', '').startswith('CUT'): reach = 'unreachable'
        elif o.get('load') or o.get('resident') or o.get('access'): reach = 'observed'
        elif STATIC_REFS.get(e['id']): reach = 'static_only'
        else: reach = 'unknown'
        add(s, end, 'res%03d_%s' % (e['id'], lab['name']), 'resource', id=e['id'],
            method=restable.METHODS[e['method']], decoded_size=e['size'], flag=e['flag'],
            sha1=hashlib.sha1(d).hexdigest(), group=lab['group'], format=lab['format'], note=lab.get('note', ''),
            reachability=reach, static_refs=STATIC_REFS.get(e['id'], []), observed=o)
        cur = end
        prev = (e, d)
    # --- compressed code images
    for name, s, vram in (('gamecode', romimg.GAME_ROM, '0x80086A50'), ('ovl_a_frontend', img.ovl_rom['a'], '0x8038A400'), ('ovl_b_battlehud', img.ovl_rom['b'], '0x8038A400')):
        if s > cur:
            gap = r[cur:s]; assert set(gap) == {0}, hex(cur)
            add(cur, s, 'pad', 'padding', fill='0x00')
        d, used = romimg.inflate_at(r, s)
        add(s, s + used, name, 'code', method='deflate', decoded_size=len(d), vram=vram, sha1=hashlib.sha1(d).hexdigest(),
            note={'gamecode': 'inflated at boot (observed DMA)', 'ovl_a_frontend': 'menus (ovl1)', 'ovl_b_battlehud': 'battle HUD (ovl2)'}[name])
        cur = s + used
    tail = r[cur:]
    assert set(tail) == {0}
    add(cur, 0xC00000, 'pad_tail', 'padding', fill='0x00')
    # coverage self-check
    regions.sort(key=lambda x: int(x['start'], 16))
    p = 0
    for g in regions:
        assert int(g['start'], 16) == p, g['name']; p = int(g['end'], 16)
    assert p == 0xC00000
    tot = {}
    for g in regions: tot[g['kind']] = tot.get(g['kind'], 0) + g['size']
    return dict(rom=os.path.basename(romimg.ROM_PATH), rom_size=len(r), rom_sha1=hashlib.sha1(r).hexdigest(),
                generator='tools/census/build_rom_map.py', resource_table=dict(addr=hex(restable.ADDR_TBL), size=hex(restable.SIZE_TBL),
                method=hex(restable.METH_TBL), flag=hex(restable.FLAG_TBL), count=restable.N_RES, loader='0x80097164', request_api='0x80097798'),
                bytes_by_kind=tot,
                reachability={k: sorted(g['id'] for g in regions if g.get('reachability') == k) for k in ('observed', 'static_only', 'unreachable', 'unknown')},
                cut_content='assets/cut/manifest.json (res069-075, res037+053, object TRK_S5G1 in res060, deep sweep of loaded containers)',
                regions=regions)

if __name__ == '__main__':
    out = sys.argv[sys.argv.index('--out') + 1] if '--out' in sys.argv else os.path.join(HERE, 'rom_map.json')
    m = build()
    json.dump(m, open(out, 'w'), indent=1)
    print('wrote', out, len(m['regions']), 'regions', m['bytes_by_kind'])
