/* test_render.c — validate the decompiled scene-node visibility/LOD pieces
 * against what the game actually did in the same RDRAM image:
 *
 *  1. 0x8009EBC0 scenery cull: invert every scenery node's bit31, re-run the
 *     decompiled function with camera 0's eye, require all 403 node flag words
 *     to come back bit-identical to the dump.
 *  2. 0x8009C8F0 LOD choice: walk the frame display list the game built
 *     (G_DL calls into model DLs, each preceded by its G_MTX), attribute every
 *     model call to a scene node by matching the matrix translation
 *     ((instance pos - eye) * 16, s15.16) and require the called DL to be
 *     exactly the level the decompiled selector picks; require no node the
 *     selector distance-culls to appear.
 *  3. 0x8009DD18/0x8009DC50: every attributed (drawn) node must test visible.
 *
 * usage: test_render dump <rdram> [deswap] [cut <dir>]
 *        test_render fixture <dir>        (runs every render_*.pages in dir)
 */
#include "track_render.h"
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NODES 403   /* live scene nodes on Track 1 (first all-zero record) */

static int node_count(void)
{
    int n = 0;
    for (; n < 2048; n++) {
        u32 a = TRK_NODES + (u32)n * TRK_NODE_STRIDE;
        int zero = 1;
        for (u32 k = 0; k < TRK_NODE_STRIDE; k += 4) if (trk_r32(a + k)) { zero = 0; break; }
        if (zero) break;
    }
    return n;
}

static int check_scenery(void)
{
    int n = node_count();
    u32 *saved = malloc(sizeof(u32) * (size_t)n);
    for (int i = 0; i < n; i++) saved[i] = trk_r32(TRK_NODES + (u32)i * TRK_NODE_STRIDE);
    s8 track = (s8)trk_r8(TRK_TRACK_INDEX);
    int cnt = trk_r8(TRK_SCENERY_CNT + (u32)(s32)track);
    int first = trk_rs16(TRK_SCENERY_FIRST);
    for (int i = first; i < first + cnt && i < n; i++) {
        u32 a = TRK_NODES + (u32)i * TRK_NODE_STRIDE;
        trk_w32(a, trk_r32(a) ^ 0x80000000u);
    }
    f32 eye[3];
    for (int k = 0; k < 3; k++) eye[k] = trk_rf(TRK_CAMERAS + 0x24 + 4 * k);
    s32 stretch = trk_scenery_cull(0, eye, 0);
    int diff = 0, hidden = 0;
    for (int i = 0; i < n; i++) {
        u32 f = trk_r32(TRK_NODES + (u32)i * TRK_NODE_STRIDE);
        if (f != saved[i]) { if (diff < 5) printf("  node %d flags %08X expected %08X\n", i, f, saved[i]); diff++; }
        if (i >= first && i < first + cnt && (f & 0x80000000u)) hidden++;
    }
    printf("scenery 0x8009EBC0: track %d stretch %d, %d scenery nodes (first %d), %d hidden; %d/%d node flag words bit-exact\n",
           track, stretch, cnt, first, hidden, n - diff, n);
    free(saved);
    return diff == 0 && cnt > 0;
}

/* ---- frame display-list walk ---- */
typedef struct { u32 mtx, dl; } Call;

static int is_dyn(u32 a) { return a >= 0x80040000u && a < 0x80100000u; }

static int walk_dl(u32 start, Call *out, int max)
{
    u32 stack[32]; int sp = 0, n = 0;
    u32 a = start, cur = 0;
    for (int steps = 0; steps < 400000; steps++) {
        u32 w0 = trk_r32(a), w1 = trk_r32(a + 4);
        u32 op = w0 >> 24;
        if (op == 0xDA) cur = w1;
        if (op == 0xDE) {
            int branch = ((w0 >> 16) & 0xFF) == 1;
            if (is_dyn(w1)) {
                if (!branch) { if (sp >= 32) return n; stack[sp++] = a + 8; }
                a = w1;
                continue;
            }
            if (n < max && cur) { out[n].mtx = cur; out[n].dl = w1; n++; }
            if (branch) { if (!sp) return n; a = stack[--sp]; continue; }
        }
        if (op == 0xDF) { if (!sp) return n; a = stack[--sp]; continue; }
        a += 8;
    }
    return n;
}

static void mtx_trans(u32 m, double t[3])
{
    for (int k = 0; k < 3; k++)
        t[k] = (double)trk_rs16(m + 2 * (12 + k)) + (double)trk_r16(m + 32 + 2 * (12 + k)) / 65536.0;
}

/* parent of each node from the child (+0x16) / sibling (+0x18) links */
static int g_parent[2048];
static int g_path[4];   /* exact-matrix nodes by builder: D45C, D99C(0x10000), D99C(0x8000), D708 */
static void build_parents(int n)
{
    for (int i = 0; i < n; i++) g_parent[i] = -1;
    for (int p = 0; p < n; p++) {
        s16 c = trk_rs16(TRK_NODES + (u32)p * TRK_NODE_STRIDE + 0x16);
        int guard = 0;
        while (c >= 0 && c < n && guard++ < 2048) {
            g_parent[c] = p;
            c = trk_rs16(TRK_NODES + (u32)c * TRK_NODE_STRIDE + 0x18);
        }
    }
}
/* walker skips a whole subtree when a node is scenery-masked (bit31) or its
 * matrix builder range-culls it (both branch to 0x8009E784 = next sibling) */
static int ancestor_culled(int i)
{
    u8 mb[64];
    for (int a = g_parent[i]; a >= 0; a = g_parent[a]) {
        u32 node = TRK_NODES + (u32)a * TRK_NODE_STRIDE;
        if (trk_r32(node) & 0x80000000u) return 1;
        if (trk_node_matrix(node, 0, mb, 0) == 0) return 1;
    }
    return 0;
}

typedef struct { int match, mismatch, culled_absent, culled_drawn, absent, absent_masked, dd18_bad, calls;
                 int mtx_exact, mtx_bad, range_absent, range_drawn, other_absent, anc_absent, child_unmodeled; } LodStats;

static LodStats check_lod_buffer(u32 start, int verbose)
{
    static Call calls[4096];
    LodStats st = {0};
    int nc = walk_dl(start, calls, 4096);
    st.calls = nc;
    int n = node_count();
    build_parents(n);
    f32 eye[3];
    for (int k = 0; k < 3; k++) eye[k] = trk_rf(TRK_CAMERAS + 0x24 + 4 * k);
    f32 saved_d = trk_rf(0x80124EE8);
    for (int i = 0; i < n; i++) {
        u32 node = TRK_NODES + (u32)i * TRK_NODE_STRIDE;
        u16 id = trk_r16(node + 0x14);
        u32 tab = trk_r32(TRK_MODEL_TABS + (u32)(id >> 10) * 8);
        u32 obj = trk_r32(node + 8);
        if (!tab || obj < 0x80000000u || obj >= 0x80800000u) continue;
        u32 model = tab + (u32)(id & 0x3FF) * 0x58;
        s32 nl = trk_rs16(model + 0x16);
        if (nl <= 0 || nl > 8) continue;
        if (trk_r32(node) & 4) continue;       /* forced-LOD nodes: depth>0 helpers, not measured */
        s32 level = -1; f32 dist = 0;
        u32 dl = trk_node_lod_select(node, 0, &level, &dist);
        /* drawn = some call whose matrix translation matches this node and
         * whose DL is one of this model's level DLs */
        double p[3] = { (double)trk_rf(obj + 0x24) - eye[0], (double)trk_rf(obj + 0x28) - eye[1], (double)trk_rf(obj + 0x2C) - eye[2] };
        u32 got = 0; int ngot = 0;
        for (int c = 0; c < nc; c++) {
            double t[3];
            mtx_trans(calls[c].mtx, t);
            if (fabs(p[0] * 16 - t[0]) < 2.0 && fabs(p[1] * 16 - t[1]) < 2.0 && fabs(p[2] * 16 - t[2]) < 2.0) {
                for (s32 k = 0; k < nl; k++)
                    if (trk_r32(model + 0x20 + 16 * (u32)k) == calls[c].dl) {
                        if (got != calls[c].dl) ngot++;
                        got = calls[c].dl;
                    }
            }
        }
        /* matrix builders: exact 64-byte compare against the frame's G_MTX */
        u8 mbuf[64];
        s32 mr = trk_node_matrix(node, 0, mbuf, 0);
        int mexact = 0;
        if (mr == 1)
            for (int c = 0; c < nc; c++) {
                u32 ma = calls[c].mtx;
                int same = 1;
                for (int b = 0; b < 64 && same; b++) if (trk_r8(ma + (u32)b) != mbuf[b]) same = 0;
                if (!same) continue;
                for (s32 k = 0; k < nl; k++)
                    if (trk_r32(model + 0x20 + 16 * (u32)k) == calls[c].dl) { mexact = 1; if (!got) { got = calls[c].dl; ngot = 1; } }
            }
        if (got) {
            if (mr == 0) { st.range_drawn++; if (verbose) printf("  node %d range-culled but drawn\n", i); }
            else if (mexact) {
                st.mtx_exact++;
                u32 fl = trk_r32(node);
                g_path[(fl & 0x10000) ? 1 : (fl & 0x8000) ? 2 : (fl & 0x400000) ? 3 : 0]++;
            }
            else { st.mtx_bad++; if (verbose) printf("  node %d drawn but matrix differs (flags %08X)\n", i, trk_r32(node)); }
        } else if (dl && !(trk_r32(node) & 0x80000000u)) {
            if (mr == 0) st.range_absent++;
            else if (ancestor_culled(i)) st.anc_absent++;
            else if (g_parent[i] >= 0) st.child_unmodeled++;   /* depth>=1: parent-relative transform */
            else { st.other_absent++; if (verbose) printf("  node %d unexplained absent: flags %08X child %d next %d dd18 %d mr %d\n", i, trk_r32(node), trk_rs16(node + 0x16), trk_rs16(node + 0x18), trk_node_visible(node, 0), mr); }
        }
        if (got && !trk_node_visible(node, 0)) st.dd18_bad++;
        if (!dl) {
            if (got) { st.culled_drawn++; if (verbose) printf("  node %d culled (d %.1f) but drawn %08X\n", i, dist, got); }
            else st.culled_absent++;
        } else if (!got) { if (trk_r32(node) & 0x80000000u) st.absent_masked++; else st.absent++; }
        else if (got == dl && ngot == 1) st.match++;
        else { st.mismatch++; if (verbose) printf("  node %d LOD mismatch: picked L%d %08X, frame drew %08X (d %.2f)\n", i, level, dl, got, dist); }
    }
    trk_wf(0x80124EE8, saved_d);
    return st;
}

static u32 g_dl_start;  /* found frame DL start (or preset from fixture .start file) */

static int check_lod(void)
{
    /* candidate frame DL starts: G_MOVEWORD(seg 6 = 0) followed by G_DL */
    u32 best_start = 0; LodStats best = {0};
    for (u32 a = g_dl_start ? g_dl_start : 0x80040000u; a < (g_dl_start ? g_dl_start + 8 : 0x80100000u); a += 8) {
        if (trk_r32(a) != 0xDB060000u || trk_r32(a + 4) != 0 || trk_r32(a + 8) != 0xDE000000u) continue;
        LodStats st = check_lod_buffer(a, 0);
        if (st.match > best.match) { best = st; best_start = a; }
    }
    if (!best_start) { printf("lod: FAIL no frame display list found\n"); return 0; }
    g_dl_start = best_start;
    memset(g_path, 0, sizeof g_path);
    best = check_lod_buffer(best_start, 1);
    printf("matrix paths (exact): D45C %d, D99C/0x10000 %d, D99C/0x8000 %d, D708 %d\n", g_path[0], g_path[1], g_path[2], g_path[3]);
    printf("matrix 0x8009D45C/D99C/D708: %d drawn nodes with bit-exact 64-byte G_MTX, %d differ, %d range-culled-but-drawn; "
           "absent LOD-visible unmasked nodes: %d range-culled (|d|>=2048), %d under a masked/culled ancestor, %d child nodes not attributed (depth>=1 transforms not modeled), %d unexplained\n",
           best.mtx_exact, best.mtx_bad, best.range_drawn, best.range_absent, best.anc_absent, best.child_unmodeled, best.other_absent);
    printf("lod 0x8009C8F0: frame DL @%08X (%d model calls): %d drawn nodes at the predicted LOD level, %d mismatches; "
           "%d distance-culled & absent, %d culled-but-drawn; not drawn although LOD-visible: %d scenery-masked (bit31) + %d other "
           "(walker/frustum/matrix-range tests, not decompiled); DD18 violations %d\n",
           best_start, best.calls, best.match, best.mismatch, best.culled_absent, best.culled_drawn, best.absent_masked, best.absent, best.dd18_bad);
    return best.match > 50 && best.mismatch == 0 && best.culled_drawn == 0 && best.dd18_bad == 0 &&
           best.mtx_bad == 0 && best.range_drawn == 0 && best.mtx_exact > 50 && best.other_absent == 0;
}

static int run_all(void)
{
    /* LOD first: it must see the dump's own flags (scenery check rewrites bit31
     * to identical values, but keep the order independent of that). */
    int ok1 = check_lod();
    int ok2 = check_scenery();
    return ok1 && ok2;
}

int main(int argc, char **argv)
{
    if (argc >= 3 && !strcmp(argv[1], "dump")) {
        int ds = argc > 3 ? atoi(argv[3]) : 0;
        u8 *m = trk_load_rdram(argv[2], ds);
        if (!m) { printf("SKIP: cannot read %s\n", argv[2]); return 0; }
        trk_mem_attach(m);
        int cut = argc > 5 && !strcmp(argv[4], "cut");
        int ok = run_all();
        if (cut && ok) {
            /* second pass with the DL start pinned, so only needed pages are kept */
            free(m);
            m = trk_load_rdram(argv[2], ds);
            trk_mem_attach(m);
            trk_mem_track_touches(1);
            ok = run_all();
            u8 *orig = trk_load_rdram(argv[2], ds);
            int pages = trk_save_pages(argv[5], orig);
            char sp[1024]; snprintf(sp, sizeof sp, "%s.start", argv[5]);
            FILE *f = fopen(sp, "w"); fprintf(f, "%08X\n", g_dl_start); fclose(f);
            printf("cut: %d pages -> %s (+ .start)\n", pages, argv[5]);
        }
        printf("%s\n", ok ? "PASS" : "FAIL");
        return ok ? 0 : 1;
    }
    if (argc >= 3 && !strcmp(argv[1], "fixture")) {
        DIR *d = opendir(argv[2]);
        if (!d) { printf("FAIL: no fixture dir %s\n", argv[2]); return 1; }
        struct dirent *e; int runs = 0, fails = 0;
        while ((e = readdir(d))) {
            size_t L = strlen(e->d_name);
            if (strncmp(e->d_name, "render_", 7) || L < 6 || strcmp(e->d_name + L - 6, ".pages")) continue;
            char p[1024]; snprintf(p, sizeof p, "%s/%s", argv[2], e->d_name);
            u8 *m = trk_load_pages(p);
            if (!m) { printf("FAIL: bad fixture %s\n", p); fails++; continue; }
            printf("[%s]\n", e->d_name);
            char sp[1100]; snprintf(sp, sizeof sp, "%s.start", p);
            FILE *sf = fopen(sp, "r");
            g_dl_start = 0;
            if (!sf || fscanf(sf, "%X", &g_dl_start) != 1) { printf("FAIL: missing %s\n", sp); fails++; if (sf) fclose(sf); free(m); continue; }
            fclose(sf);
            trk_mem_attach(m);
            if (!run_all()) fails++;
            runs++;
            free(m);
        }
        closedir(d);
        printf("render fixtures: %d run, %d failed\n", runs, fails);
        return (runs > 0 && fails == 0) ? 0 : 1;
    }
    fprintf(stderr, "usage: see header\n");
    return 2;
}
