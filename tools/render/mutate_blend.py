#!/usr/bin/env python3
"""tools/render/mutate_blend.py — mutation kill rate of the blend-math checks
(docs/061 P7): tools/render/test_blend_mid.c (mid-points vs an independent
reference) plus tools/render/test_blend.c (endpoints, snaps, purity) on the
archived live pairs dumps/render/app_b8/interp/*_live_{a,b}.bin.gz.

Each mutant is one textual change of gamecore/render/rdl_blend.c, compiled as
a separate object linked ahead of librender.a (Makefile BLEND_SRC); KILLED when
either test fails on any pair. The unmutated source must pass first. Copies
live in $GC_BUILD_DIR/render/mut/; nothing in the repo is written.
  --mid-only   count kills by test_blend_mid alone (the mid-point claim)
Exit 0 iff every mutant is killed (equivalent mutants are listed separately)."""
import glob, os, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'gamecore')   # the tree: gamecore (reference, default) | game | a path (tools/refactor/tree.sh, docs/129)
GCN = os.path.basename(os.path.normpath(GCT))
SRC = os.path.join(GCT, 'render/rdl_blend.c')
GCB = os.environ.get('GC_BUILD_DIR', '/tmp/appfix-build6')
B = os.path.join(GCB, 'render')
MUT = os.path.join(B, 'mut')
os.makedirs(MUT, exist_ok=True)
PAIRS = sorted(glob.glob(os.path.join(ROOT, 'dumps/render/app_b8/interp/*_live_a.bin.gz')))

M = [
    ('translation lerp uses 1-t', 'o->t[i] = a->t[i] + (b->t[i] - a->t[i]) * t;', 'o->t[i] = a->t[i] + (b->t[i] - a->t[i]) * (1.f - t);'),
    ('translation = A', 'o->t[i] = a->t[i] + (b->t[i] - a->t[i]) * t;', 'o->t[i] = a->t[i];'),
    ('scale lerp at t/2', 'o->s[i] = a->s[i] + (b->s[i] - a->s[i]) * t;', 'o->s[i] = a->s[i] + (b->s[i] - a->s[i]) * t * 0.5f;'),
    ('w = B', 'o->w = a->w + (b->w - a->w) * t;', 'o->w = b->w;'),
    ('slerp weights swapped', 'wa = sinf((1.f - t) * th) / s; wb = sinf(t * th) / s;', 'wb = sinf((1.f - t) * th) / s; wa = sinf(t * th) / s;'),
    ('slerp long arc (no sign flip)', 'if (d < 0) { d = -d; for (int i = 0; i < 4; i++) b[i] = -b[i]; }', 'if (0) { d = -d; }'),
    ('slerp -> nlerp below 0.5', 'if (d > 0.9995f) { wa = 1.f - t; wb = t; }', 'if (d > 0.5f) { wa = 1.f - t; wb = t; }'),
    ('slerp angle doubled', 'float th = acosf(d), s = sinf(th);', 'float th = 2.f * acosf(d), s = sinf(th);'),
    ('rotation = A', 'slerp(a->q, b->q, t, o->q);', 'memcpy(o->q, a->q, sizeof o->q);'),
    ('quat x sign', 'q[3] = 0.25f * s; q[0] = (R21 - R12) / s;', 'q[3] = 0.25f * s; q[0] = (R12 - R21) / s;'),
    ('rows_from_quat not transposed', 'r[i][j] = R[j][i];   /* rows = R^T */', 'r[i][j] = R[i][j];'),
    ('compose drops scale', 'm[i][j] = r[i][j] * x->s[i];', 'm[i][j] = r[i][j];'),
    ('compose drops w', 'if (x->w != 1.f) for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) m[i][j] *= x->w;', ';'),
    ('decompose: no reflection fix', 'if (det < 0) { o->s[0] = -o->s[0]; for (int j = 0; j < 3; j++) r[0][j] = -r[0][j]; det = -det; }', 'if (det < 0) det = -det;'),
    ('pload = B', 'pl[r][c] = xa->pload[r][c] + (xb->pload[r][c] - xa->pload[r][c]) * tt;', 'pl[r][c] = xb->pload[r][c];'),
    ('pload lerp uses t^2', 'pl[r][c] = xa->pload[r][c] + (xb->pload[r][c] - xa->pload[r][c]) * tt;', 'pl[r][c] = xa->pload[r][c] + (xb->pload[r][c] - xa->pload[r][c]) * tt * tt;'),
    ('camera = B', 'blend_trs(&ca, &cb, tt, &cm);', 'cm = cb;'),
    ('camera blended at 1-t', 'blend_trs(&ca, &cb, tt, &cm);', 'blend_trs(&ca, &cb, 1.f - tt, &cm);'),
    ('proj = pload * camera', 'mtx_mul4(proj, pm, pl);', 'mtx_mul4(proj, pl, pm);'),
    ('mvp = proj * mv', 'mtx_mul4(mvp[i], mv[i], proj);', 'mtx_mul4(mvp[i], proj, mv[i]);'),
    ('clip drops translation row', 'clip[j] = in[0] * mvp[x][0][j] + in[1] * mvp[x][1][j] + in[2] * mvp[x][2][j] + mvp[x][3][j];',
     'clip[j] = in[0] * mvp[x][0][j] + in[1] * mvp[x][1][j] + in[2] * mvp[x][2][j];'),
    ('world from mvp', 'world[j] = in[0] * mv[x][0][j] + in[1] * mv[x][1][j] + in[2] * mv[x][2][j] + mv[x][3][j];',
     'world[j] = in[0] * mvp[x][0][j] + in[1] * mvp[x][1][j] + in[2] * mvp[x][2][j] + mvp[x][3][j];'),
    ('viewport x offset sign', 'out[0] = (2.f * vsx / W) * cx + (2.f * vtx / W - 1.f) * w;', 'out[0] = (2.f * vsx / W) * cx + (1.f - 2.f * vtx / W) * w;'),
    ('viewport y scale', 'out[1] = (2.f * vsy / H) * cy + (1.f - 2.f * vty / H) * w;', 'out[1] = (vsy / H) * cy + (1.f - 2.f * vty / H) * w;'),
    ('depth', 'out[2] = 0.5f * (cz + w);', 'out[2] = 0.5f * (cz - w);'),
    ('t clamp squared', 'float tt = t < 0.f ? 0.f : t;', 'float tt = t < 0.f ? 0.f : t * t;'),
    ('mid-t uses A viewport', 'if (t <= 0.f) fb_pos_of(a, &a->xf[b->match[x]], clip, pos);', 'if (t < 1.f) fb_pos_of(a, &a->xf[b->match[x]], clip, pos);'),
    ('blended vertex keeps B st/rgba from A order', 'put_vertex(out + 40u * v, pos, s->st, world, s->rgba);\n        if (st) st->verts_blended++;',
     'put_vertex(out + 40u * v, pos, s->st, s->world, s->rgba);\n        if (st) st->verts_blended++;'),
]


def build(src_path, tag):
    exe, exe2 = os.path.join(MUT, f'test_blend_mid_{tag}'), os.path.join(MUT, f'test_blend_{tag}')
    cf = ['-std=c11', '-O2', '-g', '-ffp-contract=off', '-w', '-I' + os.path.join(GCT, 'render')]
    trk = [os.path.join(GCT, 'track/track_render.c'), os.path.join(GCT, 'track/track_mem.c')]
    lib = os.path.join(B, 'librender.a')
    for out, test in ((exe, 'test_blend_mid.c'), (exe2, 'test_blend.c')):
        r = subprocess.run(['cc'] + cf + ['-o', out, os.path.join(ROOT, 'tools/render', test), src_path] + trk + [lib, '-lz', '-lm'],
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if r.returncode != 0:
            return None, r.stdout[-400:]
    return (exe, exe2), ''


def run(exes):
    mid_fail = old_fail = 0
    for a in PAIRS:
        b = a.replace('_live_a.', '_live_b.')
        if subprocess.run([exes[0], a, b], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode != 0: mid_fail += 1
        if subprocess.run([exes[1], a, b], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode != 0: old_fail += 1
    return mid_fail, old_fail


def main():
    mid_only = '--mid-only' in sys.argv
    if not PAIRS:
        print('no archived pairs'); return 2
    subprocess.run(['make', '-s', '-C', os.path.join(GCT, 'render'), 'blendmid', f'GC_BUILD_DIR={GCB}'], check=True)
    src = open(SRC).read()
    exes, err = build(SRC, 'orig')
    if not exes:
        print('original does not build:', err); return 2
    mf, of = run(exes)
    print(f'original: test_blend_mid fails {mf}/{len(PAIRS)} pairs, test_blend fails {of}/{len(PAIRS)}')
    if mf or of:
        return 1
    k_mid = k_any = 0
    for i, (name, old, new) in enumerate(M):
        if src.count(old) != 1:
            print(f'M{i:02d} {name}: pattern found {src.count(old)} times'); return 2
        p = os.path.join(MUT, f'rdl_blend_m{i:02d}.c')
        open(p, 'w').write(src.replace(old, new))
        exes, err = build(p, f'm{i:02d}')
        if not exes:
            print(f'M{i:02d} {name}: does not compile (killed by the compiler): {err.strip().splitlines()[-1] if err else ""}')
            k_mid += 1; k_any += 1; continue
        mf, of = run(exes)
        k_mid += mf > 0; k_any += (mf > 0 or of > 0)
        print(f'M{i:02d} {"KILLED  " if (mf if mid_only else mf or of) else "SURVIVED"} {name}: test_blend_mid fails {mf}/{len(PAIRS)} pairs, test_blend fails {of}/{len(PAIRS)}')
    n = len(M)
    print(f'mutate_blend: test_blend_mid alone kills {k_mid}/{n} ({100.0 * k_mid / n:.1f} %); with test_blend {k_any}/{n} ({100.0 * k_any / n:.1f} %)')
    return 0 if (k_mid if mid_only else k_any) == n else 1


if __name__ == '__main__':
    sys.exit(main())
