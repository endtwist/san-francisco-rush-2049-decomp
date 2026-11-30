#!/usr/bin/env python3
"""tools/standalone/extract.py RESDIR [--rom ROM] — the extractor that builds the game-data part of
the single resources folder (references/rom-and-resources.md, :
"standalone, no ROM, no snapshots") from the cartridge image.

At run time the decompiled game needs no ROM: every cartridge read it makes is served
from a named file under RESDIR/data, through RESDIR/data/MANIFEST.txt (game/core
gc_res_*; game/boot/boot_res.c). Code is NOT shipped: the decompiled C replaces
it. A code image contributes only its data sections (initialised data, rodata,
tables, strings), loaded into the RDRAM mirror at their original addresses; its code
ranges are listed (kind text / ucode, file "-") so the loader can zero them and the
code guard can protect them, and its bss is listed for documentation (the game's own
code zeroes it: entry 0x80000400, main 0x80002238, overlay loader 0x800A11E4).

Layout written (everything else in RESDIR/data is removed first):
  data/MANIFEST.txt                    v2 manifest (format: references/rom-and-resources.md)
  data/res/NNN_<label>.bin             resource id NNN as the loader 0x80097164 leaves
                                       it in RDRAM (raw = the cartridge bytes; lzss /
                                       deflate = decoded), all 183 ids of the game's table
  data/code/<image>/<name>_<vram>.bin  one data section of a code image (kind ipl3 for the
                                       linear boot segment, data for a DEFLATE image)

usage: python3 tools/standalone/extract.py RESDIR [--rom ROM]
       (ROM: --rom, $GC_ROM, else the repo's .z64; never read at run time)
"""
import hashlib, os, shutil, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'census'))

BOOT_ROM, BOOT_VRAM = 0x1000, 0x80000400          # IPL3: cartridge 0x1000 -> 0x80000400
GAME_ROM = 0xB0CB10                                # main 0x80002238: inflate_rom(0xB0CB10, 0x80086A50)

# Section maps. Sources: splat.us.yaml (boot code ends at ROM 0x283D0 = 0x800277D0),
# the GSM asm islands (disassembly; , game/audio/musyx/func_8002*.c),
# the OSTask fields the game writes (ucode addresses: musyx hw_task_submit, gfx task
# builder), tools/census/build_rom_map.py; game image: main 0x80002238 invalidates
# I-cache 0x80086A50..0x8010FD80 and D-cache 0x8010FD80..0x801249F0, then bzero
# 0x801249F0..0x8017A640; overlays: SFRush2049-decomp asm/us/ovl_{a,b}/extents.json
# text_end + the overlay loader 0x800A11E4 arguments (data end, bss range).
# (vram_lo, vram_hi, kind, name, note)
BOOT = [
    (0x80000400, 0x8000C980, 'text', 'boot_text_0', 'libultra / libc / scheduler / inflate / LZSS code'),
    (0x8000C980, 0x8000C990, 'text', 'exc_preamble',
     '__osExceptionPreamble: 4 instruction words osInitialize 0x80007E80 copies to the exception vectors; not shipped, the host synthesises them (game/boot/boot_os.c t_os_initialize, references/race-rules.md)'),
    (0x8000C990, 0x800277D0, 'text', 'boot_text_1', 'libultra + MusyX boot-tail code'),
    (0x800277D0, 0x800278BC, 'text', 'gsm_island_0', 'GSM 06.10 asm island func_800277D0'),
    (0x800278BC, 0x800278C4, 'data', 'gsm_exp_table', '8 x s8 table inside asm island func_800277D0 (its port reads 0x800278BC + xmaxc)'),
    (0x800278C4, 0x80027978, 'text', 'gsm_island_1', 'GSM 06.10 asm island func_800278C4'),
    (0x80027978, 0x80027980, 'data', 'gsm_qlb_table', '4 x u16 QLB table after asm island func_800278C4 (its port reads 0x80027978 + 2 bc)'),
    (0x80027980, 0x80027DD0, 'text', 'gsm_island_2', 'GSM 06.10 asm island func_80027B44 + its sample loop'),
    (0x80027DD0, 0x80027EA0, 'ucode', 'rspboot', 'RSP boot microcode (OSTask.ucode_boot); RSP stage is high-level on the host'),
    (0x80027EA0, 0x80028CC0, 'ucode', 'rsp_unreferenced', 'RSP microcode text no CPU code references (decodes as RSP code)'),
    (0x80028CC0, 0x8002A050, 'ucode', 'f3dex2_text', 'gfx OSTask.ucode, F3DEX2.NoN.fifo 2.08'),
    (0x8002A050, 0x8002AF80, 'ucode', 'audio_ucode_text', 'audio OSTask.ucode (N64 RSP mixer)'),
    (0x8002AF80, 0x8002C5E0, 'data', 'boot_data_1', 'boot .data/.rodata: overlay ROM pointers 0x8002B020/24, deflate tables, libc strings'),
    (0x8002C5E0, 0x8002C5FC, 'text', 'dcache_create_dirty_range', 'dcache_create_dirty_range: D-cache walk (7 instructions) inside the boot data block; jal-ed from 6 sites, C port game/libultra/dcache_create_dirty_range.c; not shipped'),
    (0x8002C5FC, 0x8002DDF0, 'data', 'boot_data_1b', 'boot .data/.rodata after dcache_create_dirty_range'),
    (0x8002DDF0, 0x8002E210, 'ucode', 'f3dex2_data', 'gfx OSTask.ucode_data (RSP DMEM image)'),
    (0x8002E210, 0x8002E440, 'ucode', 'audio_ucode_data', 'audio OSTask.ucode_data (RSP DMEM image)'),
    (0x8002E440, 0x8002E8E0, 'data', 'boot_data_2', 'build stamp, default DLs, resource size table 0x8002E580, language byte 0x8002E860'),
    (0x8002E8E0, 0x80086A50, 'bss', 'boot_bss', 'zeroed by the entry 0x80000400 (0x58170 bytes)'),
]
IMAGES = {   # name: (rom pointer or rom, vram, [(lo, hi, kind, name, note)])
    'gamecode': (GAME_ROM, 0x80086A50, [
        (0x80086A50, 0x8010FD80, 'text', 'text', 'game code (incl. 10 small opaque code runs)'),
        (0x8010FD80, 0x801249F0, 'data', 'data', 'game .data/.rodata (85 KB): resource tables 0x8011B5BC / 0x80123564 / 0x801234AC, strings, jump tables'),
        (0x801249F0, 0x8017A640, 'bss', 'bss', 'zeroed by main 0x80002238 (bzero after inflate_rom)')]),
    'ovl_a': ('ptr:0x8002B020', 0x8038A400, [
        (0x8038A400, 0x803AF978, 'text', 'text', 'front-end overlay code (extents.json text_end)'),
        (0x803AF978, 0x803B9A50, 'data', 'data', 'front-end overlay .data/.rodata'),
        (0x803B9A50, 0x803BAE20, 'bss', 'bss', 'zeroed by the overlay loader 0x800A11E4')]),
    'ovl_b': ('ptr:0x8002B024', 0x8038A400, [
        (0x8038A400, 0x80393B34, 'text', 'text', 'battle-HUD overlay code (extents.json text_end)'),
        (0x80393B34, 0x80394F70, 'data', 'data', 'battle-HUD overlay .data/.rodata'),
        (0x80394F70, 0x8039B440, 'bss', 'bss', 'zeroed by the overlay loader 0x800A11E4')]),
}
HEADER = ['# rush2049-resources v2 written by tools/standalone/extract.py',
          '# ROM sha1 %s (development input only; nothing reads the ROM at run time)',
          '# columns: file id rom kind size sha1 vram image note consumed (tab-separated)',
          '# file\tid\trom\tkind\tsize\tsha1\tvram\timage\tnote\tconsumed']


def check_ovl_text_end(name, text_end):
    p = os.path.join(ROOT, 'SFRush2049-decomp', 'asm', 'us', name, 'extents.json')
    if os.path.exists(p):
        import json
        d = json.load(open(p))
        assert int(d['text_end'], 16) == text_end, (name, d['text_end'], hex(text_end))


def main(argv):
    if len(argv) < 2 or argv[1].startswith('-'):
        print(__doc__)
        return 2
    if '--rom' in argv:
        os.environ['GC_ROM'] = argv[argv.index('--rom') + 1]
    import romimg
    stats = write(argv[1], romimg.rom())
    print('extract: %d files, %d bytes -> %s (code not shipped: %d bytes)' %
          (stats['files'], stats['bytes'], stats['dir'], stats['code_dropped']))
    return 0


def write(resdir, r):
    """Writes RESDIR/data from the cartridge bytes r (big-endian .z64 order); returns the counts
    {files, bytes, code_dropped, dir}."""
    import romimg, restable
    from labels import label_for
    assert len(r) == 0xC00000 and r[0x20:0x29] == b'Rush 2049', 'not the Rush 2049 (USA) ROM'
    img, res = restable.load(romimg.Image(r))
    out = os.path.join(resdir, 'data')
    os.makedirs(out, exist_ok=True)
    # remove everything a previous extractor wrote (incl. pre-074 boot.bin / code_*.bin)
    for n in os.listdir(out):
        p = os.path.join(out, n)
        if os.path.isdir(p) and n in ('res', 'code'):
            shutil.rmtree(p)
        elif n.endswith('.bin') or n == 'MANIFEST.txt':
            os.remove(p)
    man = list(HEADER)
    man[1] = man[1] % hashlib.sha1(r).hexdigest()
    stats = dict(files=0, bytes=0, code_dropped=0)

    def line(file, rid, rom, kind, size, sha, vram, image, note, consumed):
        man.append('\t'.join([file, rid, '0x%06X' % rom, kind, '0x%X' % size, sha,
                              '0x%08X' % vram if vram else '-', image, note.replace('\t', ' '),
                              '0x%X' % consumed if consumed else '-']))

    def put(rel, data):
        p = os.path.join(out, rel)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        open(p, 'wb').write(data)
        stats['files'] += 1
        stats['bytes'] += len(data)
        return hashlib.sha1(data).hexdigest()

    def sections(image, base_vram, blob, secs, linear_rom=None):
        assert secs[0][0] == base_vram
        for (lo, hi, kind, name, note) in secs:
            assert lo < hi
            rom = (linear_rom + lo - base_vram) if linear_rom is not None else rom_key
            if kind == 'data':
                d = blob[lo - base_vram:hi - base_vram]
                assert len(d) == hi - lo, (image, name)
                rel = 'code/%s/%s_%08X.bin' % (image, name, lo)
                # a data section of the linear boot segment is kind 'ipl3': cartridge bytes
                # [rom, rom+size) = the file, served to PI reads like a raw resource
                line(rel, '-', rom, 'ipl3' if linear_rom is not None else 'data', hi - lo, put(rel, d), lo, image, note, 0)
            else:
                if kind in ('text', 'ucode'):
                    stats['code_dropped'] += hi - lo
                line('-', '-', rom, kind, hi - lo, '-', lo, image, note, 0)

    # --- the boot segment (linear: the IPL3 copies cartridge 0x1000.. to 0x80000400)
    seg_end = BOOT[-2][1]                      # end of the last initialised section
    boot = r[BOOT_ROM:BOOT_ROM + (seg_end - BOOT_VRAM)]
    line('-', '-', BOOT_ROM, 'segment', len(boot), '-', BOOT_VRAM, 'boot',
         'IPL3 copy (power-on): only the data sections below are loaded; code is not shipped; '
         'the rest of the 1 MB copy is zeroed by the entry (boot bss) or overwritten by the game image', 0)
    rom_key = BOOT_ROM
    sections('boot', BOOT_VRAM, boot, BOOT, linear_rom=BOOT_ROM)
    # --- DEFLATE code images
    for name, (src, vram, secs) in IMAGES.items():
        rom = img.w(int(src[4:], 16)) if isinstance(src, str) else src
        d, used = romimg.inflate_at(r, rom)
        if name.startswith('ovl'):
            check_ovl_text_end(name, secs[0][1])
        assert secs[1][1] == vram + len(d), (name, hex(secs[1][1]), hex(vram + len(d)))
        if name == 'gamecode':
            assert d[0x8010FD7C - vram:0x8010FD80 - vram] == b'\0' * 4   # alignment padding before .data
        line('-', '-', rom, 'image', len(d), hashlib.sha1(d).hexdigest(), vram, name,
             'DEFLATE code image (inflate_rom 0x80006814); sha1 of the full decoded image for reference only', used)
        rom_key = rom
        sections(name, vram, d, secs)
    # --- resources (the game's 183-entry table)
    seen = {}
    for e in res:
        lab = label_for(e['id'])
        try:
            d, used = restable.decode(r, e)
        except Exception as ex:                       # reported, not invented
            man.append('# id %d: not decodable (%s)' % (e['id'], ex))
            continue
        if e['method'] != 0 and len(d) != e['size']:
            man.append('# id %d: decoded %d bytes, table size %d' % (e['id'], len(d), e['size']))
        if e['rom'] in seen:
            man.append('# id %d: same ROM offset as id %d' % (e['id'], seen[e['rom']]))
        seen.setdefault(e['rom'], e['id'])
        rel = 'res/%03d_%s.bin' % (e['id'], lab['name'])
        kind = restable.METHODS[e['method']]
        line(rel, str(e['id']), e['rom'], kind, len(d), put(rel, d), 0, '-',
             '%s; %s' % (lab['group'], lab['format']), used if e['method'] else 0)
    open(os.path.join(out, 'MANIFEST.txt'), 'w', newline='\n').write('\n'.join(man) + '\n')
    stats['dir'] = out
    return stats


if __name__ == '__main__':
    sys.exit(main(sys.argv))
