#!/usr/bin/env python3
"""splitref.py REF_GAME -- give the unconverted Controller Pak ports of fe10_ptpak.c (pak_dirty_next, pak_dirty_mark, pak_note_flush, pak_error_box) files of their own
in a copy of the reference tree (the merge base's game/), as the converted tree has them: the harness has a registry entry for a hand port only where its own file holds
pp_info_<name>, and the perturbation and seed runs of the functions that call them directly (dc-inline) link the reference copies. Run it on a COPY of the reference tree."""
import re, os, sys
REF = sys.argv[1]
src = open(REF + '/frontend/fe10_ptpak.c').read()

HEAD = '''#include "runtime/pp_rt.h"
#include <string.h>
#include "rom_calls.h"
#include "state.h"
#include "records.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai
'''

# name, rom, file, start marker, end marker, function text signature, thunk, info
items = [
    ('pak_dirty_next', 0x800A1C6C, 'save/pak_dirty_next.c', '/* ---- 0x800A1C6C pak_dirty_next', '/* ---- 0x800A1DD4 pak_dirty_mark',
     'static PPRet pp_thunk_pak_dirty_next(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.i = (u32)pak_dirty_next_port(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i); return r; }\n'
     'const PPPortInfo pp_info_pak_dirty_next = { "pak_dirty_next", 0x800A1C6Cu, "iiii", \'i\', 32, pp_thunk_pak_dirty_next, \'h\' };\n',
     't_dnext', 'e_dnext'),
    ('pak_dirty_mark', 0x800A1DD4, 'save/pak_dirty_mark.c', '/* ---- 0x800A1DD4 pak_dirty_mark', '/* ---- 0x800A1F18 track_data_decompress',
     'static PPRet pp_thunk_pak_dirty_mark(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); pak_dirty_mark_port(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i); return r; }\n'
     'const PPPortInfo pp_info_pak_dirty_mark = { "pak_dirty_mark", 0x800A1DD4u, "iiii", \'v\', 32, pp_thunk_pak_dirty_mark, \'h\' };\n',
     't_dmark', 'e_dmark'),
    ('pak_note_flush', 0x800A1F18, 'save/pak_note_flush.c', '/* ---- 0x800A1F18 track_data_decompress', '/* ---- 0x800DE20C save_settings',
     'static PPRet pp_thunk_pak_note_flush(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.i = (u32)track_data_decompress_port(a[0].v.i, a[1].v.i); return r; }\n'
     'const PPPortInfo pp_info_pak_note_flush = { "pak_note_flush", 0x800A1F18u, "ii", \'i\', 32, pp_thunk_pak_note_flush, \'h\' };\n',
     't_tdd', 'e_tdd'),
]
out_files = {}
for name, rom, path, s_mark, e_mark, tail, tfn, einfo in items:
    a = src.index(s_mark)
    b = src.index(e_mark)
    block = src[a:b]
    src = src[:a] + '/* %s: split out into game/%s (reference copy of the unconverted port) */\n\n' % (name, path) + src[b:]
    body = '/*\n * ROM: 0x%08X  %s (reference copy of the unconverted hand port of fe10_ptpak.c)\n */\n' % (rom, name) + HEAD + '\n' + block.rstrip() + '\n\n' + tail
    out_files[path] = body
    # the thunk line and the PPPortInfo row of the table
    src = re.sub(r'static PPRet %s\(const PPArg \*a\)[^\n]*\n' % tfn, '', src)
    src = re.sub(r'static const PPPortInfo %s\s*=[^\n]*\n' % einfo, 'extern const PPPortInfo pp_info_%s;\n' % name, src)
    src = src.replace('&%s,' % einfo, '&pp_info_%s,' % name)

# the pak_error_box (save_settings_port)
a = src.index('/* ---- 0x800DE20C save_settings')
b = src.index('/* ---- 0x800CD104 ghost note create')
block = src[a:b]
src = src[:a] + '/* pak_error_box: split out into game/frontend/pak_error_box.c (reference copy of the unconverted port) */\n\n' + src[b:]
out_files['frontend/pak_error_box.c'] = ('/*\n * ROM: 0x800DE20C  pak_error_box (reference copy of the unconverted hand port of fe10_ptpak.c)\n */\n' + HEAD + '\n' + block.rstrip() + '\n\n' +
    'static PPRet pp_thunk_pak_error_box(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); save_settings_port(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i); return r; }\n'
    'const PPPortInfo pp_info_pak_error_box = { "pak_error_box", 0x800DE20Cu, "iiiiiii", \'v\', 32, pp_thunk_pak_error_box, \'h\' };\n')
src = re.sub(r'static PPRet t_saves\(const PPArg \*a\)[^\n]*\n', '', src)
src = re.sub(r'static const PPPortInfo e_saves\s*=[^\n]*\n', 'extern const PPPortInfo pp_info_pak_error_box;\n', src)
src = src.replace('&e_saves,', '&pp_info_pak_error_box,')
open(REF + '/frontend/fe10_ptpak.c', 'w').write(src)
for path, body in out_files.items():
    open(REF + '/' + path, 'w').write(body)
mk = REF + '/frontend/playthru_adapters.mk'
s = open(mk).read()
s += 'HAND_SRCS += $(GC)/save/pak_dirty_mark.c $(GC)/save/pak_dirty_next.c $(GC)/save/pak_note_flush.c $(GC)/frontend/pak_error_box.c\n'
open(mk, 'w').write(s)
print('ok', list(out_files))

# the headers that named the addresses in other files, so that the new files are the only ones that implement them
p = REF + '/frontend/fe10_ptpak.c'
t = open(p).read()
for a in ('800A1C6C', '800A1F18', '800DE20C', '800A1DD4'):
    t = re.sub(r' \* ROM: 0x%s[^\n]*\n' % a, '', t, count=1)
open(p, 'w').write(t)
p = REF + '/modes/pak.c'
t = open(p).read()
for a in ('800A1DD4', '800A1C6C'):
    t = re.sub(r' \* ROM: 0x%s[^\n]*\n' % a, '', t, count=1)
open(p, 'w').write(t)
