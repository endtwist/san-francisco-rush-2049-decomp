/* tools/render/test_blend_mid.c — draw-time HLE interpolation (game/render
 * rdl_blend.c, references/display-lists-and-textures.md) at mid-points t in (0, 1), against an
 * INDEPENDENT reference ( P7).
 *
 *   test_blend_mid A.bin.gz B.bin.gz [-v]       exit 0 = every vertex within tolerance
 *
 * Same archived pairs of consecutive live frames as tools/render/test_blend.c
 * (interpreted the same way). rdl_blend_match pairs the transform states; for
 * every matched, unsnapped pair this program computes the blended vertices
 * itself, in double precision, from the two recorded RdlXform records and the
 * documented contract (rdl_blend.c header: modelview = lerp(T), slerp(R),
 * lerp(S) and lerp(w) of A's and B's; projection = blend(camera pmul, same
 * decomposition) * lerp(pload); B's viewport) with a different algorithm:
 *   - rotation: the relative rotation D = Ra^-1 Rb as a 3x3 matrix, its axis
 *     and angle (log map), R(t) = Ra * exp(t * log D) (Rodrigues) — no
 *     quaternions; equals the short-arc slerp for angles < 180 degrees;
 *   - scale / reflection: row norms, a reflected basis keeps its sign on row 0
 *     (the contract's convention), w = M[3][3] divided out and lerped;
 *   - clip = (x, y, z, 1) * MV(t) * P(t); world = (x, y, z, 1) * MV(t);
 *     screen = the viewport transform of rdl_interp.c with B's viewport.
 * Checked at t = 0.1, 0.25, 0.37, 0.5, 0.75, 0.9 on every vertex of a blended
 * state: |C - REF| <= 2e-4 x max(1, |REF| of that record's x, y, z, w) for the
 * screen position and the world position. Vertices of unblended states (rects,
 * unmatched, snapped) must be B's record exactly. Reports the worst error. */
#include "rdl.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#define RAM (8u << 20)

static uint8_t *load(const char *p, uint32_t tr[8])
{
    gzFile g = gzopen(p, "rb");
    if (!g) { fprintf(stderr, "cannot open %s\n", p); exit(2); }
    uint8_t *m = calloc(1, RAM + 32);
    int n = gzread(g, m, RAM + 32);
    gzclose(g);
    if (n != (int)(RAM + 32) && n != (int)(RAM + 16)) { fprintf(stderr, "%s: %d bytes\n", p, n); exit(2); }
    memcpy(tr, m + RAM, 32);
    if (tr[3] != 0x4C495645u) { fprintf(stderr, "%s: no live trailer\n", p); exit(2); }
    return m;
}

static void interpret(const uint8_t *m, const uint32_t tr[8], RdlFrame *f)
{
    static RdlObjMapEntry om[2048];
    uint32_t dl, ds;
    RdlMemory *mem = rdl_mem_from_image(m, RAM);
    rdl_task_dl(mem, tr[0], &dl, &ds, NULL, NULL);
    RdlParams p; memset(&p, 0, sizeof p);
    p.mem = mem; p.dl_start = dl; p.build_objects = 1;
    if (tr[5] > tr[4] && tr[4] >= 0x80000000u) { p.hud_lo = tr[4]; p.hud_hi = tr[5]; }
    if (tr[2] > tr[1] && tr[1] >= 0x80000000u) {
        uint32_t amb = 0, n = rdl_emit_objmap(mem, m + (tr[1] & 0x7FFFFFu), tr[2] - tr[1], om, 2048, &amb);
        if (n) { p.objmap = om; p.nobjmap = n; }
    }
    memset(f, 0, sizeof *f);
    int rc = rdl_run_frame(&p, f);
    rdl_mem_free(mem);
    if (rc < 0) { fprintf(stderr, "interpretation failed\n"); exit(2); }
}

/* ---- the independent reference (double, rotation matrices, log/exp map) ---- */

typedef struct { double R[3][3], s[3], t[3], w; } Pose;   /* row vectors: v' = v * (diag(s) R) + t, all times w */

static int pose_of(const float m[4][4], Pose *p)
{
    double w = m[3][3];
    if (fabs(w) < 1e-9) return 0;
    p->w = w;
    for (int i = 0; i < 3; i++) {
        double r[3] = { m[i][0] / w, m[i][1] / w, m[i][2] / w };
        double l = sqrt(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]);
        if (l < 1e-12) return 0;
        p->s[i] = l;
        for (int j = 0; j < 3; j++) p->R[i][j] = r[j] / l;
        p->t[i] = m[3][i] / w;
    }
    double det = p->R[0][0] * (p->R[1][1] * p->R[2][2] - p->R[1][2] * p->R[2][1]) - p->R[0][1] * (p->R[1][0] * p->R[2][2] - p->R[1][2] * p->R[2][0]) +
                 p->R[0][2] * (p->R[1][0] * p->R[2][1] - p->R[1][1] * p->R[2][0]);
    if (det < 0) { p->s[0] = -p->s[0]; for (int j = 0; j < 3; j++) p->R[0][j] = -p->R[0][j]; }
    /* re-orthonormalise (Gram-Schmidt) so the log map sees a rotation */
    double *a = p->R[0], *b = p->R[1], *c = p->R[2];
    double na = sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); for (int j = 0; j < 3; j++) a[j] /= na;
    double d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; for (int j = 0; j < 3; j++) b[j] -= d * a[j];
    double nb = sqrt(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]); for (int j = 0; j < 3; j++) b[j] /= nb;
    c[0] = a[1] * b[2] - a[2] * b[1]; c[1] = a[2] * b[0] - a[0] * b[2]; c[2] = a[0] * b[1] - a[1] * b[0];
    return 1;
}

static void mul3(double o[3][3], const double a[3][3], const double b[3][3])
{
    double r[3][3];
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j];
    memcpy(o, r, sizeof r);
}

/* R(t) = Ra * exp(t log(Ra^T Rb)) */
static void rot_blend(const double Ra[3][3], const double Rb[3][3], double t, double o[3][3])
{
    double RaT[3][3], D[3][3];
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) RaT[i][j] = Ra[j][i];
    mul3(D, RaT, Rb);
    double c = (D[0][0] + D[1][1] + D[2][2] - 1) / 2;
    if (c > 1) c = 1;
    if (c < -1) c = -1;
    double th = acos(c);
    double ax[3] = { D[2][1] - D[1][2], D[0][2] - D[2][0], D[1][0] - D[0][1] };
    double n = sqrt(ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2]);
    double E[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    if (n > 1e-12 && th > 1e-12) {
        for (int k = 0; k < 3; k++) ax[k] /= n;
        double a = t * th, sa = sin(a), ca = 1 - cos(a);
        double K[3][3] = { { 0, -ax[2], ax[1] }, { ax[2], 0, -ax[0] }, { -ax[1], ax[0], 0 } }, K2[3][3];
        mul3(K2, K, K);
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) E[i][j] += sa * K[i][j] + ca * K2[i][j];
    }
    mul3(o, Ra, E);
}

static void pose_blend(const Pose *a, const Pose *b, double t, double m[4][4])
{
    double R[3][3];
    rot_blend(a->R, b->R, t, R);
    double w = a->w + (b->w - a->w) * t;
    for (int i = 0; i < 3; i++) {
        double s = a->s[i] + (b->s[i] - a->s[i]) * t;
        for (int j = 0; j < 3; j++) m[i][j] = s * R[i][j] * w;
        m[i][3] = 0;
        m[3][i] = (a->t[i] + (b->t[i] - a->t[i]) * t) * w;
    }
    m[3][3] = w;
}

static void mul4(double o[4][4], const double a[4][4], const double b[4][4])
{
    double r[4][4];
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) { double s = 0; for (int k = 0; k < 4; k++) s += a[i][k] * b[k][j]; r[i][j] = s; }
    memcpy(o, r, sizeof r);
}

static int ref_state(const RdlXform *xa, const RdlXform *xb, double t, double mv[4][4], double mvp[4][4])
{
    Pose pa, pb;
    if (!pose_of(xa->mv, &pa) || !pose_of(xb->mv, &pb)) return 0;
    pose_blend(&pa, &pb, t, mv);
    double pl[4][4], proj[4][4];
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) pl[i][j] = xa->pload[i][j] + ((double)xb->pload[i][j] - xa->pload[i][j]) * t;
    if (xb->pmul_n) {
        Pose ca, cb; double cm[4][4];
        if (!pose_of(xa->pmul, &ca) || !pose_of(xb->pmul, &cb)) return 0;
        pose_blend(&ca, &cb, t, cm);
        mul4(proj, cm, pl);
    } else memcpy(proj, pl, sizeof proj);
    mul4(mvp, mv, proj);
    return 1;
}

/* one blend case: every mid-point vertex of B vs the reference */
typedef struct { long states, checked, bad, exact_n, exact_bad; double worst, worst_world; } Res;
static int g_verbose;

static Res check_pair(const RdlFrame *fa, const RdlFrame *fb, const char *label)
{
    Res r; memset(&r, 0, sizeof r);
    RdlBlendFrame *A = rdl_blend_keep(fa), *B = rdl_blend_keep(fb);
    RdlBlendStats st;
    rdl_blend_match(A, B, NULL, &st);
    double W = fb->fb_w ? fb->fb_w : 320, H = fb->fb_h ? fb->fb_h : 240;
    static const double ts[] = { 0.1, 0.25, 0.37, 0.5, 0.75, 0.9 };
    uint32_t n = fb->nverts;
    uint8_t *o = malloc((size_t)n * 40 + 1);
    double (*mv)[4][4] = malloc((fb->nxforms + 1) * sizeof *mv), (*mvp)[4][4] = malloc((fb->nxforms + 1) * sizeof *mvp);
    uint8_t *ok = malloc(fb->nxforms + 1);
    for (size_t k = 0; k < sizeof ts / sizeof ts[0]; k++) {
        double t = ts[k];
        rdl_blend_verts(A, B, (float)t, o, NULL);
        for (uint32_t i = 0; i < fb->nxforms; i++) {
            int snap = 0;
            int32_t m = rdl_blend_matched(B, i, &snap);
            ok[i] = m >= 0 && !snap && ref_state(&fa->xforms[m], &fb->xforms[i], t, mv[i], mvp[i]);
            if (k == 0 && ok[i]) r.states++;
        }
        for (uint32_t v = 0; v < n; v++) {
            int32_t x = fb->vxf[v];
            const uint8_t *rec = o + 40u * v;
            if (x < 0 || !ok[x]) {
                /* unblended: B's record exactly (pos, st, world, rgba as rdl_pack_frame writes them) */
                const RdlVertex *s = &fb->verts[v];
                float p[9]; memcpy(p, rec, 36);
                int same = !memcmp(p, s->pos, 16) && !memcmp(p + 4, s->st, 8) && !memcmp(p + 6, s->world, 12) && !memcmp(rec + 36, s->rgba, 4);
                r.exact_n++; r.exact_bad += !same;
                continue;
            }
            const float *in = fb->vmodel[v];
            double clip[4], world[3];
            for (int j = 0; j < 4; j++) {
                clip[j] = in[0] * mvp[x][0][j] + in[1] * mvp[x][1][j] + in[2] * mvp[x][2][j] + mvp[x][3][j];
                if (j < 3) world[j] = in[0] * mv[x][0][j] + in[1] * mv[x][1][j] + in[2] * mv[x][2][j] + mv[x][3][j];
            }
            const RdlXform *xb = &fb->xforms[x];
            double vsx = xb->vp_scale[0] / 4.0, vsy = xb->vp_scale[1] / 4.0, vtx = xb->vp_trans[0] / 4.0, vty = xb->vp_trans[1] / 4.0;
            double pos[4] = { (2 * vsx / W) * clip[0] + (2 * vtx / W - 1) * clip[3], (2 * vsy / H) * clip[1] + (1 - 2 * vty / H) * clip[3],
                              0.5 * (clip[2] + clip[3]), clip[3] };
            float p[9]; memcpy(p, rec, 36);
            double sc = 1, scw = 1;
            for (int j = 0; j < 4; j++) if (fabs(pos[j]) > sc) sc = fabs(pos[j]);
            for (int j = 0; j < 3; j++) if (fabs(world[j]) > scw) scw = fabs(world[j]);
            double e = 0, ew = 0;
            for (int j = 0; j < 4; j++) { double d = fabs(p[j] - pos[j]) / sc; if (d > e) e = d; }
            for (int j = 0; j < 3; j++) { double d = fabs(p[6 + j] - world[j]) / scw; if (d > ew) ew = d; }
            if (!(e == e)) e = 1e9;
            if (e > r.worst) r.worst = e;
            if (ew > r.worst_world) r.worst_world = ew;
            r.checked++;
            if (e > 2e-4 || ew > 2e-4 || !isfinite(p[0])) {
                r.bad++;
                if (g_verbose && r.bad <= 5)
                    printf("  [%s] t=%.2f vertex %u state %d: C (%.4f %.4f %.4f %.4f) REF (%.4f %.4f %.4f %.4f) err %.2e world err %.2e\n", label, t, v, x,
                           p[0], p[1], p[2], p[3], pos[0], pos[1], pos[2], pos[3], e, ew);
            }
        }
    }
    free(o); free(mv); free(mvp); free(ok);
    rdl_blend_free(A); rdl_blend_free(B);
    return r;
}

/* ---- designed perturbations of the recorded states (copies; vertices unchanged) ---- */

static int blendable(const RdlXform *x) { return !x->ortho && !x->hud && !x->forced_mvp; }

/* replace the rotation part of mv (rows 0..2 = s_i * R[i]) keeping scale and translation */
static void set_rot(float mv[4][4], const double R[3][3])
{
    for (int i = 0; i < 3; i++) {
        double l = sqrt((double)mv[i][0] * mv[i][0] + (double)mv[i][1] * mv[i][1] + (double)mv[i][2] * mv[i][2]);
        for (int j = 0; j < 3; j++) mv[i][j] = (float)(l * R[i][j]);
    }
}
static void rot_z(double deg, double R[3][3])
{
    double a = deg * M_PI / 180, c = cos(a), s = sin(a);
    double M[3][3] = { { c, s, 0 }, { -s, c, 0 }, { 0, 0, 1 } };   /* row vectors */
    memcpy(R, M, sizeof M);
}
static void rows_of(const float mv[4][4], double R[3][3])
{
    for (int i = 0; i < 3; i++) {
        double l = sqrt((double)mv[i][0] * mv[i][0] + (double)mv[i][1] * mv[i][1] + (double)mv[i][2] * mv[i][2]);
        for (int j = 0; j < 3; j++) R[i][j] = mv[i][j] / l;
    }
}

enum { P_ROT100, P_QSIGN, P_W, P_PLOAD, P_VIEWPORT, P_N };
static const char *pname[P_N] = { "A rotated 100 deg (slerp proper)", "A at -110 deg, B at -130 deg about z (opposite quaternion signs)",
                                  "A homogeneous w = 2", "A projection load 4 % narrower", "viewport off-centre, A != B" };

static void perturb(int k, const RdlFrame *f0, RdlFrame *f, RdlXform **keep, int isA)
{
    *f = *f0;
    RdlXform *x = malloc((f0->nxforms + 1) * sizeof *x);
    memcpy(x, f0->xforms, f0->nxforms * sizeof *x);
    for (uint32_t i = 0; i < f0->nxforms; i++) {
        if (!blendable(&x[i])) continue;
        double R[3][3], Z[3][3], O[3][3];
        switch (k) {
        case P_ROT100:
            if (!isA) break;
            rows_of(x[i].mv, R); rot_z(100, Z); mul3(O, R, Z); set_rot(x[i].mv, O); break;
        case P_QSIGN:
            rot_z(isA ? -110 : -130, Z); set_rot(x[i].mv, Z); break;
        case P_W:
            if (!isA) break;
            for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) x[i].mv[r][c] *= 2.f;
            break;
        case P_PLOAD:
            if (!isA) break;
            x[i].pload[0][0] *= 1.04f; x[i].pload[1][1] *= 1.04f; break;
        case P_VIEWPORT:
            x[i].vp_trans[0] += isA ? 40 : 160; x[i].vp_trans[1] += isA ? -24 : 64; break;
        }
    }
    f->xforms = x;
    *keep = x;
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: test_blend_mid A.bin.gz B.bin.gz [-v]\n"); return 2; }
    g_verbose = argc > 3 && !strcmp(argv[3], "-v");
    uint32_t ta[8], tb[8];
    uint8_t *ma = load(argv[1], ta), *mb = load(argv[2], tb);
    RdlFrame fa, fb;
    interpret(ma, ta, &fa);
    interpret(mb, tb, &fb);
    int fails = 0;
    Res r = check_pair(&fa, &fb, "recorded");
    int pass = r.bad == 0 && r.exact_bad == 0 && r.checked > 0;
    fails += !pass;
    printf("%s recorded pair: %ld blended states; t in {0.1 .. 0.9} x6: %ld blended vertices vs the independent reference, %ld outside 2e-4 "
           "(worst screen %.2e, world %.2e); %ld unblended vertex records, %ld != B\n",
           pass ? "PASS" : "FAIL", r.states, r.checked, r.bad, r.worst, r.worst_world, r.exact_n, r.exact_bad);
    for (int k = 0; k < P_N; k++) {
        RdlFrame ga, gb; RdlXform *xa, *xb;
        perturb(k, &fa, &ga, &xa, 1);
        perturb(k, &fb, &gb, &xb, 0);
        Res q = check_pair(&ga, &gb, pname[k]);
        int ok = q.bad == 0 && q.exact_bad == 0 && q.checked > 0;
        fails += !ok;
        printf("%s designed: %s: %ld blended states, %ld vertices, %ld outside 2e-4 (worst %.2e / %.2e), unblended %ld (%ld != B)\n",
               ok ? "PASS" : "FAIL", pname[k], q.states, q.checked, q.bad, q.worst, q.worst_world, q.exact_n, q.exact_bad);
        free(xa); free(xb);
    }
    printf("%s test_blend_mid: %d failure(s)\n", fails ? "FAIL" : "PASS", fails);
    rdl_frame_free(&fa); rdl_frame_free(&fb);
    free(ma); free(mb);
    return fails ? 1 : 0;
}
