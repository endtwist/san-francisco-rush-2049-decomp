/* tools/render/test_blend.c — draw-time HLE interpolation (game/render
 * rdl_blend.c, references/display-lists-and-textures.md) on archived pairs of consecutive LIVE frames
 * (the game's own frame build in the app, saved by RUSH_SELFTEST=hleinterp
 * with RUSH_SELFTEST_DUMPDIR: 8 MB mirror + the 32-byte trailer
 * gcb_hle_snapshot appends = live task, per-view emission range, magic,
 * 2D / HUD list range).
 *
 *   test_blend A.bin.gz B.bin.gz [--diag]       exit 0 = all checks pass
 *
 * Frames are interpreted exactly as gcb_hle_build_ex does (emission-time
 * object identity from the trailer, track draw-driver tables), without
 * texture decode (vertices do not depend on it). Checks:
 *   1. t = 1: blended vertex records == rdl_pack_frame(B)'s vertex section, byte
 *      for byte;
 *   2. t = 0: bit-identical to frame A on every matched, unsnapped state pair
 *      drawing the same model vertices (and at least one such vertex);
 *   3. t = 0.5: finite; screen-space rect vertices (HUD / 2D) == B exactly;
 *      vertices of unmatched and snapped states == B exactly;
 *   4. self-blend (B against a copy of B): every state matches by identity,
 *      none snaps, and t = 0.5 reproduces B within 1e-3 (decompose/compose
 *      round trip of the TRS + camera split);
 *   5. teleport: A's modelview translations moved by 1000 -> every state with a
 *      perspective transform snaps (move) and t = 0.5 == B exactly;
 *   6. camera cut: A's camera (projection MUL) translation moved by 1000 ->
 *      every such state snaps (cut) and t = 0.5 == B exactly;
 *   7. pop-in: A without its second half of states -> the B states only that
 *      half held are unmatched and draw B exactly;
 *   8. purity: the two RDRAM images are byte-identical before and after.
 * --diag prints the unmatched / snap-reason histogram. */
#include "rdl.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#define RAM (8u << 20)
static int fails;
#define CHECK(c, ...) do { if (c) { printf("PASS "); } else { printf("FAIL "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

static uint8_t *load(const char *p, uint32_t tr[8])
{
    gzFile g = gzopen(p, "rb");
    if (!g) { fprintf(stderr, "cannot open %s\n", p); exit(2); }
    uint8_t *m = calloc(1, RAM + 32);
    int n = gzread(g, m, RAM + 32);
    gzclose(g);
    if (n != (int)(RAM + 32) && n != (int)(RAM + 16)) { fprintf(stderr, "%s: %d bytes (want 8 MB + 32 trailer)\n", p, n); exit(2); }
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
    if (tr[5] > tr[4] && tr[4] >= 0x80000000u) { p.hud_lo = tr[4]; p.hud_hi = tr[5]; }   /* HUD list (sec. 17) */
    if (tr[2] > tr[1] && tr[1] >= 0x80000000u) {
        uint32_t amb = 0, n = rdl_emit_objmap(mem, m + (tr[1] & 0x7FFFFFu), tr[2] - tr[1], om, 2048, &amb);
        if (n) { p.objmap = om; p.nobjmap = n; }
    }
    memset(f, 0, sizeof *f);
    int rc = rdl_run_frame(&p, f);
    rdl_mem_free(mem);
    if (rc < 0) { fprintf(stderr, "interpretation failed\n"); exit(2); }
}

static uint64_t fnv(const uint8_t *p, size_t n)
{
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ull; }
    return h;
}

/* vertices of B at t whose bytes differ from B's packed record, restricted by mode:
 * 0 = all, 1 = rects only (vxf -1), 2 = unmatched or snapped states only */
static uint32_t diff_vs_b(const RdlBlendFrame *a, const RdlBlendFrame *b, const RdlFrame *fb, const uint8_t *pv, float t,
                          int mode, uint32_t *considered)
{
    uint32_t n = rdl_blend_nverts(b), d = 0, c = 0;
    uint8_t *o = malloc((size_t)n * 40 + 1);
    rdl_blend_verts(a, b, t, o, NULL);
    for (uint32_t v = 0; v < n; v++) {
        int32_t x = fb->vxf[v];
        if (mode == 1 && x >= 0) continue;
        if (mode == 2) {
            int snap = 0;
            if (x < 0) continue;
            int32_t m = rdl_blend_matched(b, (uint32_t)x, &snap);
            if (m >= 0 && !snap) continue;
        }
        c++;
        if (memcmp(o + 40u * v, pv + 40u * v, 40)) d++;
    }
    free(o);
    if (considered) *considered = c;
    return d;
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: test_blend A.bin.gz B.bin.gz [--diag]\n"); return 2; }
    int diag = argc > 3 && !strcmp(argv[3], "--diag");
    uint32_t ta[8], tb[8];
    uint8_t *ma = load(argv[1], ta), *mb = load(argv[2], tb);
    uint64_t ha = fnv(ma, RAM), hb = fnv(mb, RAM);
    RdlFrame fa, fb;
    interpret(ma, ta, &fa);
    interpret(mb, tb, &fb);
    uint8_t *pack; size_t plen;
    if (rdl_pack_frame(&fb, &pack, &plen)) { fprintf(stderr, "pack failed\n"); return 2; }
    uint32_t ov; memcpy(&ov, pack + 52, 4);
    const uint8_t *pv = pack + ov;
    printf("frames: A %u draws %u verts %u states; B %u draws %u verts %u states\n", fa.ndraws, fa.nverts, fa.nxforms,
           fb.ndraws, fb.nverts, fb.nxforms);

    RdlBlendFrame *A = rdl_blend_keep(&fa), *B = rdl_blend_keep(&fb);
    RdlBlendStats st;
    rdl_blend_match(A, B, NULL, &st);
    printf("match: %u states: identity %u, nearest instance %u, slot %u, unmatched %u, snapped %u, 2D %u, forced %u\n", st.xforms,
           st.by_identity, st.by_nearest, st.by_slot, st.unmatched, st.snapped, st.screen2d, st.forced);
    {
        uint8_t *o = malloc((size_t)fb.nverts * 40 + 1);
        RdlBlendStats sv;
        rdl_blend_verts(A, B, 0.5f, o, &sv);
        free(o);
        printf("vertices at t=0.5: %u: blended %u, screen-space rects %u, unmatched %u, snapped %u\n", sv.verts, sv.verts_blended,
               sv.verts_rect, sv.verts_unmatched, sv.verts_snapped);
    }
    if (diag) {
        static const char *nm[] = { "blend", "2D", "forced", "proj-shape", "mv-not-TRS", "move", "rot", "cam-not-TRS", "cam-cut", "proj-jump" };
        uint32_t hist[11] = { 0 }, vh[11] = { 0 };
        uint32_t *nv = calloc(fb.nxforms + 1, sizeof *nv);
        for (uint32_t v = 0; v < fb.nverts; v++) if (fb.vxf[v] >= 0) nv[fb.vxf[v]]++;
        for (uint32_t i = 0; i < fb.nxforms; i++) {
            int r = rdl_blend_snap_reason(A, B, i, NULL);
            int k = r < 0 ? 10 : r;
            hist[k]++; vh[k] += nv[i];
        }
        for (int k = 0; k <= 10; k++)
            if (hist[k]) printf("  %-12s states %5u  vertices %6u\n", k == 10 ? "unmatched" : nm[k], hist[k], vh[k]);
        /* unmatched by key kind */
        uint32_t um_top = 0, um_obj = 0;
        for (uint32_t i = 0; i < fb.nxforms; i++) if (rdl_blend_matched(B, i, NULL) < 0) { if (fb.xforms[i].key_obj) um_obj++; else um_top++; }
        printf("  unmatched: %u in an instance, %u top level\n", um_obj, um_top);
        for (uint32_t i = 0, shown = 0; i < 2 * fb.nxforms && shown < 12; i++) {
            /* snapped states first, then unmatched ones that draw vertices */
            int r = rdl_blend_snap_reason(A, B, i % fb.nxforms, NULL);
            if (r == 0 || (i < fb.nxforms && r < 0) || (i >= fb.nxforms && (r > 0 || !nv[i % fb.nxforms]))) continue;
            uint32_t j = i % fb.nxforms;
            const RdlXform *x = &fb.xforms[j];
            int32_t m = rdl_blend_matched(B, j, NULL);
            const char *nm2 = x->call >= 0 && fb.calls[x->call].object_idx >= 0 ? fb.objects[fb.calls[x->call].object_idx].name : "-";
            printf("  B state %u (%s): reason %d key %08X occ %u sub %u verts %u  T(%.1f %.1f %.1f)", j, nm2, r, x->key_obj, x->key_occ,
                   x->key_sub, nv[j], x->mv[3][0], x->mv[3][1], x->mv[3][2]);
            if (m >= 0) printf("  <- A state %d T(%.1f %.1f %.1f)", m, fa.xforms[m].mv[3][0], fa.xforms[m].mv[3][1], fa.xforms[m].mv[3][2]);
            printf("\n");
            shown++;
        }
        free(nv);
    }

    RdlBlendCheck ck;
    rdl_blend_selfcheck(A, B, pv, &ck);
    CHECK(ck.t1_diff == 0 && ck.t1_bytes == fb.nverts * 40u, "t=1: %u vertex bytes, %u differ from rdl_pack_frame(B)", ck.t1_bytes, ck.t1_diff);
    CHECK(ck.t0_verts > 0 && ck.t0_diff == 0, "t=0: %u identical-geometry state pairs, %u vertices, %u not bit-identical to frame A",
          ck.t0_pairs, ck.t0_verts, ck.t0_diff);
    CHECK(ck.mid_nonfinite == 0, "t=0.5: %u vertices, %u non-finite", ck.mid_verts, ck.mid_nonfinite);
    uint32_t c1, c2;
    uint32_t d1 = diff_vs_b(A, B, &fb, pv, 0.5f, 1, &c1), d2 = diff_vs_b(A, B, &fb, pv, 0.5f, 2, &c2);
    CHECK(d1 == 0, "t=0.5: screen-space rect vertices (HUD/2D) == B: %u considered, %u differ", c1, d1);
    CHECK(d2 == 0, "t=0.5: vertices of unmatched / snapped states == B: %u considered, %u differ", c2, d2);

    /* 4. self-blend */
    RdlBlendFrame *B2 = rdl_blend_keep(&fb);
    RdlBlendStats s2;
    rdl_blend_match(B2, B, NULL, &s2);
    {
        uint32_t n = fb.nverts;
        uint8_t *o = malloc((size_t)n * 40 + 1);
        rdl_blend_verts(B2, B, 0.5f, o, NULL);
        double worst = 0;
        for (uint32_t v = 0; v < n; v++) {
            float p[4], q[4];
            memcpy(p, o + 40u * v, 16); memcpy(q, pv + 40u * v, 16);
            double sc = fabs(q[3]) > 1 ? fabs(q[3]) : 1;
            for (int k = 0; k < 4; k++) { double e = fabs((double)p[k] - q[k]) / sc; if (e > worst) worst = e; }
        }
        free(o);
        uint32_t other = 0, nottrs = 0;
        for (uint32_t i = 0; i < fb.nxforms; i++) {
            int r = rdl_blend_snap_reason(B2, B, i, NULL);
            if (r == RDL_SNAP_MV_NOT_TRS) nottrs++;
            else if (r != 0 && r != RDL_SNAP_2D && r != RDL_SNAP_FORCED) other++;
        }
        CHECK(s2.by_identity == s2.xforms && other == 0 && worst < 1e-3,
              "self-blend: %u states, identity %u, snapped for motion %u (not a TRS modelview: %u); t=0.5 max |pos error|/w = %.2e",
              s2.xforms, s2.by_identity, other, nottrs, worst);
    }
    rdl_blend_free(B2);

    /* 5. teleport / 6. camera cut / 7. pop-in on modified copies of A */
    int32_t *full = malloc((fb.nxforms + 1) * sizeof *full);
    for (uint32_t i = 0; i < fb.nxforms; i++) full[i] = rdl_blend_matched(B, i, NULL);
    for (int test = 5; test <= 7; test++) {
        RdlFrame g = fa;   /* shallow: only xforms / vxf are replaced below */
        RdlXform *xs = malloc((fa.nxforms + 1) * sizeof *xs);
        int32_t *vx = malloc((fa.nverts + 1) * sizeof *vx);
        memcpy(xs, fa.xforms, fa.nxforms * sizeof *xs);
        memcpy(vx, fa.vxf, fa.nverts * sizeof *vx);
        uint32_t cut = fa.nxforms / 2;
        if (test == 5) for (uint32_t i = 0; i < fa.nxforms; i++) xs[i].mv[3][0] += 1000.f * xs[i].mv[3][3];   /* 1000 units after the homogeneous divide */
        if (test == 6) for (uint32_t i = 0; i < fa.nxforms; i++) if (xs[i].pmul_n) xs[i].pmul[3][0] += 1000.f;
        if (test == 7) { g.nxforms = cut; for (uint32_t v = 0; v < fa.nverts; v++) if (vx[v] >= (int32_t)cut) vx[v] = -1; }
        g.xforms = xs; g.vxf = vx;
        RdlBlendFrame *G = rdl_blend_keep(&g);
        RdlBlendStats s3;
        rdl_blend_match(G, B, NULL, &s3);
        uint32_t c, d = diff_vs_b(G, B, &fb, pv, 0.5f, 0, &c);
        if (test == 5) {
            /* no state may still blend with its own (teleported) partner; a
             * re-pair with another instance that now lies within the snap
             * distance (particles spread over the arena) is a legal match */
            uint32_t same = 0, other = 0;
            for (uint32_t i = 0; i < fb.nxforms; i++) {
                if (rdl_blend_snap_reason(G, B, i, NULL) != 0) continue;
                if (rdl_blend_matched(B, i, NULL) == full[i]) same++; else other++;
            }
            CHECK(same == 0, "teleport (A translations +1000): %u states still blended with their own partner (%u re-paired with another instance), "
                  "t=0.5 differs from B in %u/%u vertices (snapped %u)", same, other, d, c, s3.snapped);
        } else if (test == 6) {
            uint32_t blendable = 0, cutn = 0;
            for (uint32_t i = 0; i < fb.nxforms; i++) {
                int r = rdl_blend_snap_reason(G, B, i, NULL);
                if (r == 0 && fb.xforms[i].pmul_n) blendable++;
                if (r == RDL_SNAP_CAM_CUT) cutn++;
            }
            CHECK(blendable == 0, "camera cut (A camera translation +1000): %u camera states still blended, %u snapped as cut", blendable, cutn);
        } else {
            /* B states unmatched against the half-A but matched against full A by identity */
            uint32_t newly = 0, bad = 0, nv = 0;
            uint8_t *o = malloc((size_t)fb.nverts * 40 + 1);
            rdl_blend_verts(G, B, 0.5f, o, NULL);
            for (uint32_t i = 0; i < fb.nxforms; i++) {
                if (rdl_blend_matched(B, i, NULL) >= 0 || full[i] < 0) continue;   /* B now matched against G */
                newly++;
                for (uint32_t v = 0; v < fb.nverts; v++) if (fb.vxf[v] == (int32_t)i) { nv++; if (memcmp(o + 40u * v, pv + 40u * v, 40)) bad++; }
            }
            free(o);
            CHECK(newly > 0 && bad == 0, "pop-in (A without its last %u states): %u B states became unmatched, their %u vertices differ from B in %u",
                  fa.nxforms - cut, newly, nv, bad);
            /* rematch B against the real A for the remaining checks */
            rdl_blend_match(A, B, NULL, NULL);
        }
        rdl_blend_free(G);
        free(xs); free(vx);
        if (test == 6) rdl_blend_match(A, B, NULL, NULL);
        if (test == 5) rdl_blend_match(A, B, NULL, NULL);
    }
    free(full);
    CHECK(fnv(ma, RAM) == ha && fnv(mb, RAM) == hb, "purity: both RDRAM images unchanged by interpretation + blending");
    rdl_blend_free(A); rdl_blend_free(B);
    free(pack);
    rdl_frame_free(&fa); rdl_frame_free(&fb);
    free(ma); free(mb);
    printf("%s test_blend: %d failure(s)\n", fails ? "FAIL" : "PASS", fails);
    return fails ? 1 : 0;
}
