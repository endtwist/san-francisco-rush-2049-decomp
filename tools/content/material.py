#!/usr/bin/env python3
"""Per-draw material state for extracted meshes.

The walker (dlwalk) snapshots rdp.RDPState.render_state() for every triangle:
othermode H/L, combiner, geometry mode, prim/env/fog/blend colours, G_TEXTURE
scale. decode() turns one snapshot into the material record exported in
<name>_mesh.json "materials" (triangles carry "m" = index), in the GLB
material "extras", and summarised in report.json.

Encodings (gbi.h F3DEX2 / RDP, N64 programming manual sec. 12-13):
  othermode L  bits 0-1 alpha compare (0 none, 1 threshold vs blend-colour
               alpha, 3 dither), bit 2 z source (1 = primitive depth),
               3 AA_EN, 4 Z_CMP, 5 Z_UPD, 6 IM_RD, 7 CLR_ON_CVG, 8-9 CVG_DST,
               10-11 ZMODE (0 opaque, 1 interpenetrating, 2 translucent,
               3 decal), 12 CVG_X_ALPHA, 13 ALPHA_CVG_SEL, 14 FORCE_BL;
               blender cycle 0: P 30-31, A 26-27, M 22-23, B 18-19;
               cycle 1: P 28-29, A 24-25, M 20-21, B 16-17.
               P/M: 0 IN (combiner colour), 1 MEM (framebuffer), 2 BLEND colour,
               3 FOG colour. A: 0 IN alpha, 1 FOG alpha, 2 SHADE alpha, 3 zero.
               B: 0 1-A, 1 MEM alpha, 2 one, 3 zero.
  othermode H  bits 12-13 texture filter (0 point, 2 bilerp, 3 average),
               14-15 TLUT, 16 TEXTLOD, 20-21 cycle type (0 1-cycle, 1 2-cycle,
               2 copy, 3 fill).
  geometry     0x1 ZBUFFER, 0x4 SHADE, 0x200 CULL_FRONT, 0x400 CULL_BACK,
               0x10000 FOG, 0x20000 LIGHTING, 0x40000 TEXTURE_GEN,
               0x80000 TEXTURE_GEN_LINEAR, 0x200000 SHADING_SMOOTH.
In 1-cycle mode the RDP runs blender cycle 0 only; in 2-cycle mode cycle 1 is
the final (framebuffer) cycle and cycle 0 is the fog stage.

Blend classification of the final cycle P*A + M*B (as references/display-lists-and-textures.md; the
RDP only blends with memory when FORCE_BL is set or coverage wraps):
  FORCE_BL and M = MEM:  B = 1-A  -> 'alpha'   (src a, 1 - src a)
                         B = one or MEM alpha -> 'add' (src a, one)
                         B = zero -> 'alpha_zero' (src a, zero)
  otherwise              -> 'opaque' (AA edge blend is coverage, not alpha)
Alpha a = IN alpha (combiner) or SHADE alpha (blender A), recorded as
blend.alpha. 'translucent' = blend in ('alpha', 'add').
Cut-out: alpha compare threshold -> cutoff = blend-colour alpha / 255;
ALPHA_CVG_SEL without FORCE_BL -> cutoff 0.5 (texture-edge cut-out, references/display-lists-and-textures.md).
"""

CC_A = ['COMBINED', 'TEXEL0', 'TEXEL1', 'PRIMITIVE', 'SHADE', 'ENVIRONMENT', '1', 'NOISE'] + ['0'] * 8
CC_B = ['COMBINED', 'TEXEL0', 'TEXEL1', 'PRIMITIVE', 'SHADE', 'ENVIRONMENT', 'CENTER', 'K4'] + ['0'] * 8
CC_C = ['COMBINED', 'TEXEL0', 'TEXEL1', 'PRIMITIVE', 'SHADE', 'ENVIRONMENT', 'SCALE', 'COMBINED_ALPHA',
        'TEXEL0_ALPHA', 'TEXEL1_ALPHA', 'PRIMITIVE_ALPHA', 'SHADE_ALPHA', 'ENV_ALPHA', 'LOD_FRACTION',
        'PRIM_LOD_FRAC', 'K5'] + ['0'] * 16
CC_D = ['COMBINED', 'TEXEL0', 'TEXEL1', 'PRIMITIVE', 'SHADE', 'ENVIRONMENT', '1', '0']
AC_ABD = ['COMBINED', 'TEXEL0', 'TEXEL1', 'PRIMITIVE', 'SHADE', 'ENVIRONMENT', '1', '0']
AC_C = ['LOD_FRACTION', 'TEXEL0', 'TEXEL1', 'PRIMITIVE', 'SHADE', 'ENVIRONMENT', 'PRIM_LOD_FRAC', '0']
BL_PM = ['IN', 'MEM', 'BLEND', 'FOG']
BL_A = ['IN_ALPHA', 'FOG_ALPHA', 'SHADE_ALPHA', '0']
BL_B = ['1MA', 'MEM_ALPHA', '1', '0']
ZMODE = ['opaque', 'interpenetrating', 'translucent', 'decal']
CYCLE = ['1cycle', '2cycle', 'copy', 'fill']
FILTER = {0: 'point', 1: 'point', 2: 'bilerp', 3: 'average'}

G_ZBUFFER, G_SHADE, G_CULL_FRONT, G_CULL_BACK = 0x1, 0x4, 0x200, 0x400
G_FOG, G_LIGHTING, G_TEXTURE_GEN, G_TEXTURE_GEN_LINEAR = 0x10000, 0x20000, 0x40000, 0x80000
FORCE_BL, ALPHA_CVG_SEL, CVG_X_ALPHA, Z_CMP, Z_UPD, AA_EN, IM_RD = 0x4000, 0x2000, 0x1000, 0x10, 0x20, 0x8, 0x40


def combiner_formula(comb):
    """-> {'c0','a0','c1','a1'}: '(A - B) * C + D' strings (GBI names; cycle 0 = first)."""
    if comb is None:
        return None
    w0, w1 = comb
    f = lambda a, b, c, d: '(%s - %s) * %s + %s' % (a, b, c, d)
    return {
        'c0': f(CC_A[(w0 >> 20) & 0xF], CC_B[(w1 >> 28) & 0xF], CC_C[(w0 >> 15) & 0x1F], CC_D[(w1 >> 15) & 7]),
        'a0': f(AC_ABD[(w0 >> 12) & 7], AC_ABD[(w1 >> 12) & 7], AC_C[(w0 >> 9) & 7], AC_ABD[(w1 >> 9) & 7]),
        'c1': f(CC_A[(w0 >> 5) & 0xF], CC_B[(w1 >> 24) & 0xF], CC_C[w0 & 0x1F], CC_D[(w1 >> 6) & 7]),
        'a1': f(AC_ABD[(w1 >> 21) & 7], AC_ABD[(w1 >> 3) & 7], AC_C[(w1 >> 18) & 7], AC_ABD[w1 & 7]),
    }


def alpha_inputs(comb, cycle):
    """Inputs the final combiner ALPHA can depend on (set of names), following
    COMBINED into cycle 0 in 2-cycle mode. Terms multiplied by zero are dropped."""
    if comb is None:
        return set()
    w0, w1 = comb
    eqs = {0: ((w0 >> 12) & 7, (w1 >> 12) & 7, (w0 >> 9) & 7, (w1 >> 9) & 7),
           1: ((w1 >> 21) & 7, (w1 >> 3) & 7, (w1 >> 18) & 7, w1 & 7)}

    def deps(eq, prev):
        a, b, c, d = eq
        out = set()
        if c != 7 and a != b and not (a == 7 and b == 7):
            for x in (a, b):
                out |= prev if x == 0 else ({AC_ABD[x]} - {'0'})
            out |= {AC_C[c]} - {'0'}
        out |= prev if d == 0 else ({AC_ABD[d]} - {'0'})
        return out
    first = deps(eqs[0], set())
    return deps(eqs[1], first) if cycle == 1 else first


def blender(oml, cycle):
    c0 = (BL_PM[(oml >> 30) & 3], BL_A[(oml >> 26) & 3], BL_PM[(oml >> 22) & 3], BL_B[(oml >> 18) & 3])
    c1 = (BL_PM[(oml >> 28) & 3], BL_A[(oml >> 24) & 3], BL_PM[(oml >> 20) & 3], BL_B[(oml >> 16) & 3])
    return c0, c1


def decode(rs, tex=None):
    """rs = rdp.RDPState.render_state() tuple; tex = texture key or 'SHADE'."""
    omh, oml, comb, geom, prim, env, fog, blend_c, tscale = rs
    cycle = (omh >> 20) & 3
    c0, c1 = blender(oml, cycle)
    final = c1 if cycle == 1 else c0
    P, A, M, B = final
    force = bool(oml & FORCE_BL)
    if force and M == 'MEM':
        mode = {'1MA': 'alpha', '1': 'add', 'MEM_ALPHA': 'add', '0': 'alpha_zero'}[B]
    else:
        mode = 'opaque'
    ac = oml & 3
    cutoff = None
    if ac == 1:
        cutoff = round(blend_c[3] / 255.0, 4)
    elif (oml & ALPHA_CVG_SEL) and not force and cycle in (0, 1):
        cutoff = 0.5
    ain = alpha_inputs(comb, cycle) if cycle in (0, 1) else {'TEXEL0'}
    zb = bool(geom & G_ZBUFFER)
    cull = 'both' if (geom & G_CULL_FRONT and geom & G_CULL_BACK) else \
        'front' if geom & G_CULL_FRONT else 'back' if geom & G_CULL_BACK else 'none'
    m = {
        'tex': tex,
        'blend': {'mode': mode, 'alpha': A if mode != 'opaque' else None,
                  'src': None if mode == 'opaque' else 'src_alpha',
                  'dst': {'alpha': 'one_minus_src_alpha', 'add': 'one', 'alpha_zero': 'zero'}.get(mode)},
        'translucent': mode in ('alpha', 'add'),
        'alpha_compare': {0: 'none', 1: 'threshold', 2: 'none', 3: 'dither'}[ac],
        'alpha_cutoff': cutoff,
        'alpha_inputs': sorted(ain),
        'depth': {'test': zb and bool(oml & Z_CMP), 'write': zb and bool(oml & Z_UPD),
                  'mode': ZMODE[(oml >> 10) & 3], 'source': 'primitive' if oml & 4 else 'pixel'},
        'cull': cull,
        'fog': bool(geom & G_FOG) and cycle == 1 and 'FOG' in c0,
        'lighting': bool(geom & G_LIGHTING),
        'texgen': 'linear' if geom & G_TEXTURE_GEN_LINEAR and geom & G_TEXTURE_GEN else
                  ('sphere' if geom & G_TEXTURE_GEN else None),
        'filter': FILTER[(omh >> 12) & 3],
        'cycle': CYCLE[cycle],
        'combiner': combiner_formula(comb),
        'blender': {'c0': '%s*%s + %s*%s' % c0, 'c1': '%s*%s + %s*%s' % c1},
        'prim': list(prim), 'env': list(env), 'fog_color': list(fog), 'blend_color': list(blend_c),
        'texture_scale': list(tscale),
        'raw': {'othermode_h': '%08X' % omh, 'othermode_l': '%08X' % oml,
                'combine': '%08X %08X' % comb if comb else None, 'geometry': '%08X' % geom},
    }
    return m


class Table:
    """Dedup (tex, render state) -> material index for one mesh."""
    def __init__(self):
        self.ix = {}
        self.list = []

    def get(self, tex, rs, observed=True):
        k = (tex, rs, observed)
        i = self.ix.get(k)
        if i is None:
            i = self.ix[k] = len(self.list)
            m = decode(rs, tex)
            m['observed'] = observed
            self.list.append(m)
        return i


def summary(mats, tris_per_mat=None):
    from collections import Counter
    c = Counter()
    for i, m in enumerate(mats):
        n = tris_per_mat[i] if tris_per_mat else 1
        c['blend:' + m['blend']['mode']] += n
        if m['alpha_cutoff'] is not None:
            c['cutout'] += n
        if m['texgen']:
            c['texgen'] += n
        if m['depth']['mode'] == 'decal':
            c['decal'] += n
        if not m['depth']['write']:
            c['no_depth_write'] += n
    return dict(c)
