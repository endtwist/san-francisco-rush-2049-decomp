/* test_collision.c — validate the decompiled wheel ground query against what
 * the game itself computed, using race RDRAM images.
 *
 * For every car slot and wheel: snapshot the fields the ROM's query wrote
 * (car+0x310 ground frame, +0x5A0 hit poly, +0x3A0 grid leaf, +0x624/+0x62C
 * surface codes), re-run trk_wheel_ground() on the wheel contact point
 * car+0x244[w], and compare.
 *
 * Timing caveat (documented in docs/044): a dump is taken after the
 * integrator moved the car, so car+0x244 is the point the NEXT tick will
 * query. Exact equality is only expected when that point equals the one the
 * game queried — i.e. a consecutive-frame pair (mode "pair": contacts from
 * dump A, results from dump B) or a stationary car.
 *
 * usage:
 *   test_collision single <rdram> [deswap] [mincar maxcar]   (report)
 *   test_collision pair <rdramA> <rdramB> [deswap]          (exact check)
 *   test_collision fixture <pages> <expect.txt>               (regression)
 *   test_collision cut <rdramA> <rdramB> <out.pages> <out.txt> [deswap]
 */
#include "track_collision.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAR_BASE   0x8014A250u
#define CAR_STRIDE 0x808u
static int g_hok;
static int g_path[4]; /* strict cases by path: flat, smooth 0x1000, tube 0x2000, no-ground */

typedef struct {
    f32 pt[3];
    u32 grid; u16 hint;           /* query inputs (from the earlier frame) */
    f32 mat[9]; u16 poly; s16 bank; u16 attr; u32 gridOut; /* expected */
    f32 suspAold, suspCnew;  /* A.car+0x5DC[w], B.car+0x5EC[w]: phase A writes 0x5EC = -(0x5DC_old - out.y) */
    s32 valid; s32 ci;
} Case;

static int car_valid(u32 car)
{
    u32 t = trk_r32(car + 0);
    if (t < 0x80000000u || t >= 0x80800000u) return 0;
    f32 x = trk_rf(car + 0x22C);
    return x == x && fabsf(x) < 100000.0f;
}

/* gather expected outputs from image B for car/wheel, inputs from image A */
static void gather(u8 *A, u8 *B, u32 car, int w, Case *c)
{
    trk_mem_attach(A);
    for (int k = 0; k < 3; k++) c->pt[k] = trk_rf(car + CAR_CONTACTS_W1 + w * 12 + k * 4);
    c->grid = trk_r32(car + CAR_GRID_CACHE + w * 4);
    c->suspAold = trk_rf(car + 0x5DC + w * 4);
    c->hint = trk_r16(car + CAR_LAST_POLY + w * 2);
    trk_mem_attach(B);
    for (int k = 0; k < 9; k++) c->mat[k] = trk_rf(car + CAR_WHEEL_MAT + w * 0x24 + k * 4);
    c->poly = trk_r16(car + CAR_LAST_POLY + w * 2);
    c->bank = trk_rs16(car + CAR_SURF_BANK + w * 2);
    c->attr = trk_r16(car + CAR_SURF_ATTR + w * 2);
    c->gridOut = trk_r32(car + CAR_GRID_CACHE + w * 4);
    c->suspCnew = trk_rf(car + 0x5EC + w * 4);
    c->valid = 1;
}

/* run one case on image B (track data identical in A and B) */
static int run_case(u8 *B, u32 car, int w, const Case *c, int verbose, f32 *maxd)
{
    trk_mem_attach(B);
    /* restore query inputs into the car slot */
    trk_w32(car + CAR_GRID_CACHE + w * 4, c->grid);
    trk_w16(car + CAR_LAST_POLY + w * 2, c->hint);
    f32 out[3], mat[9];
    s32 surf = -1;
    trk_wheel_ground(car, c->pt, out, &surf, mat, w);
    u16 poly = trk_r16(car + CAR_LAST_POLY + w * 2);
    s16 bank = trk_rs16(car + CAR_SURF_BANK + w * 2);
    u16 attr = trk_r16(car + CAR_SURF_ATTR + w * 2);
    u32 grid = trk_r32(car + CAR_GRID_CACHE + w * 4);
    f32 md = 0;
    int bits = 1;
    for (int k = 0; k < 9; k++) {
        f32 d = fabsf(mat[k] - c->mat[k]);
        if (d > md) md = d;
        if (memcmp(&mat[k], &c->mat[k], 4)) bits = 0;
    }
    /* height check: 0x800CF150..0x800CF18C: 0x5CC = 0x5DC_old - out.y; 0x5EC = -0x5CC */
    f32 v5cc = c->suspAold - out[1];
    f32 neg = -v5cc;
    int hok = !memcmp(&neg, &c->suspCnew, 4);
    g_hok += hok;
    int ok = poly == c->poly && bank == c->bank && attr == c->attr && grid == c->gridOut && bits && hok;
    if (maxd && md > *maxd) *maxd = md;
    if (verbose || (!ok && maxd))
        printf("  car%d w%d poly %4u/%4u bank %d/%d attr %04x/%04x grid %08X/%08X mat %s (maxdiff %.3g) surf %d h %.6f height %s (game h %.6f)\n",
               (int)((car - CAR_BASE) / CAR_STRIDE), w, poly, c->poly, bank, c->bank, attr, c->attr,
               grid, c->gridOut, bits ? "EXACT" : "diff", md, (int)surf, out[1], hok ? "EXACT" : "diff", c->suspAold + c->suspCnew);
    /* restore expected so later cars see an unmodified image */
    trk_w16(car + CAR_LAST_POLY + w * 2, c->poly);
    trk_w32(car + CAR_GRID_CACHE + w * 4, c->gridOut);
    return ok;
}

static u8 *load_any(const char *p, int deswap)
{
    u8 *m = trk_load_rdram(p, deswap);
    if (!m) { printf("SKIP: cannot read %s\n", p); exit(0); }
    return m;
}

/* A car took exactly one integrator step between dump A and dump B iff
 * B.prevPos (car+0x238, written by the integrator at 0x800D0424 before it
 * moves the car) is bit-identical to A.pos (car+0x22C). Only then is
 * A.car+0x244 exactly the point B's query used. The player car runs two
 * 1/60 s substeps per frame (dt +0x634 = 1/60, AI cars ~1/30), so it never
 * qualifies; it is reported, not asserted. */
static int single_step(u8 *A, u8 *B, u32 car)
{
    u32 off = car - TRK_RDRAM_BASE;
    return !memcmp(B + off + 0x238, A + off + 0x22C, 12);
}

static int mode_pair(u8 *A, u8 *B, int verbose, Case *cases, int *ncase)
{
    int total = 0, okc = 0, info = 0, infook = 0;
    f32 maxd = 0;
    g_hok = 0;
    for (int ci = 0; ci < 8; ci++) {
        u32 car = CAR_BASE + ci * CAR_STRIDE;
        trk_mem_attach(B);
        if (!car_valid(car)) continue;
        int strict = single_step(A, B, car);
        for (int w = 0; w < 4; w++) {
            Case c;
            gather(A, B, car, w, &c);
            c.ci = ci;
            int hk = g_hok;
            int ok = run_case(B, car, w, &c, verbose && strict, strict ? &maxd : NULL);
            if (!strict) { g_hok = hk; info++; infook += ok; continue; }
            total++; okc += ok;
            if (ok) {
                trk_mem_attach(B);
                u16 fl = trk_r16(trk_r32(TRK_G_POLYS) + (u32)c.poly * TRK_POLY_SIZE);
                g_path[(fl & 0x2000) ? 2 : (fl & 0x1000) ? 1 : 0]++;
            }
            if (cases) { cases[*ncase] = c; (*ncase)++; }
        }
    }
    printf("pair: %d/%d single-step wheel queries bit-exact (poly, codes, grid leaf, 9-float frame, height); "
           "max frame diff %.3g; paths flat/smooth/tube %d/%d/%d; [info: %d/%d multi-step wheels also exact]\n", okc, total, maxd, g_path[0], g_path[1], g_path[2], infook, info);
    return okc == total && total > 0;
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: see header\n"); return 2; }
    if (!strcmp(argv[1], "single") && argc >= 3) {
        int ds = argc > 3 ? atoi(argv[3]) : 0;
        u8 *A = load_any(argv[2], ds);
        u8 *B = malloc(TRK_RDRAM_SIZE);
        memcpy(B, A, TRK_RDRAM_SIZE);
        mode_pair(A, B, 1, NULL, NULL);
        return 0;
    }
    if (!strcmp(argv[1], "pair") && argc >= 4) {
        int ds = argc > 4 ? atoi(argv[4]) : 0;
        u8 *A = load_any(argv[2], ds), *B = load_any(argv[3], ds);
        return mode_pair(A, B, 0, NULL, NULL) ? 0 : 1;
    }
    if (!strcmp(argv[1], "cut") && argc >= 6) {
        int ds = argc > 6 ? atoi(argv[6]) : 0;
        u8 *A = load_any(argv[2], ds), *B = load_any(argv[3], ds);
        Case cases[64]; int n = 0;
        trk_mem_track_touches(1);
        int ok = mode_pair(A, B, 0, cases, &n);
        if (!ok) { printf("FAIL: refusing to cut a fixture from a failing pair\n"); return 1; }
        /* the fixture needs B's car slots' query-input fields to be restorable:
         * run_case writes them, so their pages are already touched. */
        int pages = trk_save_pages(argv[4], B);
        FILE *f = fopen(argv[5], "w");
        for (int i = 0; i < n; i++) {
            Case *c = &cases[i];
            fprintf(f, "%d %d", c->ci, i % 4);
            for (int k = 0; k < 3; k++) { u32 b; memcpy(&b, &c->pt[k], 4); fprintf(f, " %08X", b); }
            fprintf(f, " %08X %u", c->grid, c->hint);
            for (int k = 0; k < 9; k++) { u32 b; memcpy(&b, &c->mat[k], 4); fprintf(f, " %08X", b); }
            { u32 b1, b2; memcpy(&b1, &c->suspAold, 4); memcpy(&b2, &c->suspCnew, 4);
              fprintf(f, " %u %d %u %08X %08X %08X\n", c->poly, c->bank, c->attr, c->gridOut, b1, b2); }
        }
        fclose(f);
        printf("cut: %d pages, %d cases\n", pages, n);
        return 0;
    }
    if (!strcmp(argv[1], "fixture") && argc >= 4) {
        u8 *B = trk_load_pages(argv[2]);
        FILE *f = fopen(argv[3], "r");
        if (!B || !f) { printf("FAIL: missing fixture %s / %s\n", argv[2], argv[3]); return 1; }
        int total = 0, okc = 0, ci, w;
        f32 maxd = 0;
        while (fscanf(f, "%d %d", &ci, &w) == 2) {
            Case c; u32 b;
            for (int k = 0; k < 3; k++) { if (fscanf(f, "%X", &b) != 1) return 1; memcpy(&c.pt[k], &b, 4); }
            unsigned hint;
            if (fscanf(f, "%X %u", &c.grid, &hint) != 2) return 1;
            c.hint = (u16)hint;
            for (int k = 0; k < 9; k++) { if (fscanf(f, "%X", &b) != 1) return 1; memcpy(&c.mat[k], &b, 4); }
            unsigned poly, attr; int bank;
            u32 b1, b2;
            if (fscanf(f, "%u %d %u %X %X %X", &poly, &bank, &attr, &c.gridOut, &b1, &b2) != 6) return 1;
            memcpy(&c.suspAold, &b1, 4); memcpy(&c.suspCnew, &b2, 4);
            c.poly = (u16)poly; c.bank = (s16)bank; c.attr = (u16)attr;
            total++;
            okc += run_case(B, CAR_BASE + (u32)ci * CAR_STRIDE, w, &c, 0, &maxd);
        }
        fclose(f);
        printf("fixture: %d/%d wheel queries exact\n", okc, total);
        return (okc == total && total > 0) ? 0 : 1;
    }
    fprintf(stderr, "bad args\n");
    return 2;
}
