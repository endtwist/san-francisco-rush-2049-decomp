#!/usr/bin/env python3
"""splitref2.py REF_GAME -- round 4: give the unconverted hand ports that U1 converted (viewport_setup, text_sprintf, text_printf) a registry entry of their own
in a COPY of the reference tree (run splitref.py on it first). The harness has a registry entry for a hand port that sits in a built-in table only where a
file other than the *_adapters.c holds pp_info_<name> for the address: seeds and perturbation for the converted versions need the reference to answer for it.
The code is the unconverted port's, unchanged; only the registration moves."""
import re, sys

REF = sys.argv[1]

# text_sprintf / text_printf: the two PPPortInfo rows of render/rdl_hud.c become the public pp_info_<name> of that file
p = REF + '/render/rdl_hud.c'
s = open(p).read()
s = s.replace('static const PPPortInfo hri_sprintf = {', 'const PPPortInfo pp_info_text_sprintf = {')
s = s.replace('static const PPPortInfo hri_printf  = {', 'const PPPortInfo pp_info_text_printf = {')
s = s.replace('{ &hri_sprintf, &hri_printf, 0 }', '{ &pp_info_text_sprintf, &pp_info_text_printf, 0 }')
open(p, 'w').write(s)
p = REF + '/render/render_adapters.c'
s = open(p).read()
open(p, 'w').write(s.replace('&hri_sprintf, &hri_printf', '&pp_info_text_sprintf, &pp_info_text_printf'))

# viewport_setup: bv_viewport_setup of boot/boot_vi.c gets the pp_info_viewport_setup row (the table of boot_adapters.c points at it)
p = REF + '/boot/boot_vi.c'
s = open(p).read()
marker = '/* ---- frame timing helpers 0x800013C0'
add = '''static PPRet pp_thunk_viewport_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    bv_viewport_setup(a[0].v.i, a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_viewport_setup = { "viewport_setup", 0x80001B44u, "iiii", 'v', 32, pp_thunk_viewport_setup, 'h' };

'''
assert marker in s
open(p, 'w').write(s.replace(marker, add + marker, 1))
p = REF + '/boot/boot_adapters.c'
s = open(p).read()
s = s.replace('E(viewport_setup,      0x80001B44u, "iiii",  \'v\', t_viewport)\n', 'extern const PPPortInfo pp_info_viewport_setup;\n')
s = s.replace('&hb_viewport_setup,', '&pp_info_viewport_setup,')
s = re.sub(r'static PPRet t_viewport\(const PPArg \*a\)[^\n]*\n', '', s)
open(p, 'w').write(s)

# the battle overlay's ext_call4 marshals a call with the registry signature of its callee (bx_ext_sig); a callee that the harness does not link answers "iiii",
# and the seeds of the native battle functions declare the calls the sessions made. U6 named the signatures of seven callees in a scratch copy of this table.
p = REF + '/battle/prod/bx_ext_pp.c'
s = open(p).read()
rows = ''.join('    { 0x%08Xu, "%s" },   /* round 4 seeds */\n' % (a, 'i' * n) for a, n in (
    (0x8008C074, 7), (0x8008C874, 1), (0x8008D6FC, 3), (0x800A78BC, 6), (0x800AF5E0, 7), (0x800C4200, 3), (0x800C55E4, 3)))
marker = '    { 0x800BE078u, "iiiiiii" },  /* boxed text (x, y, w, h, sp10, sp14, str) */\n'
assert marker in s
open(p, 'w').write(s.replace(marker, marker + rows, 1))
