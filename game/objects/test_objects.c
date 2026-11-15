/* ============================================================================
 * gamecore/objects/test_objects.c — frame-by-frame validation of the animated
 * object updater against emulator RDRAM.
 *
 * Fixture: fixtures/objseq_r3.bin(.gz) — 660 CONSECUTIVE game frames recorded
 * by /tmp/m64-objects/run_rec.sh (frame-callback region dumps, Track 1 race
 * state race_state.st, no input), packed by tools/objects/make_fixture.py.
 * Regions: dt, model table page, display slots, tasks, tex-frame table,
 * game mode, objects, player pos, PATH, PTHD, AnimRec heap chunk.
 *
 * Method: for each frame k, load frame k's regions into the mirror, run
 * anim_object_update() for every 0x800C0AC0 task (in list order), then
 * compare the mirror to frame k+1, word by word, field-classified:
 *   advance  AnimRec t / seg / flags
 *   move     DynObj pos, AnimRec prev/speed
 *   orient   DynObj 3x3 matrix (after scale)
 *   texanim  task timer/frame, obj texframe, display slots
 *   other    every remaining word in the compared regions (must not change
 *            except the excluded sfx fields obj+0x60..0x67, written only by
 *            stubbed sound helpers)
 * Usage: test_objects <objseq.bin> <objstatic.bin>
 * ==========================================================================*/
#include "objects.h"
#include <stdio.h>
#include <stdlib.h>

extern const u32 g_objmath_f32_addr[], g_objmath_f32_bits[];
extern const u32 g_objmath_f64_addr[];
extern const u64 g_objmath_f64_bits[];
extern u32 g_objmath_counts[4];

#include "objseq.h"

enum { C_ADV, C_MOVE, C_ORIENT, C_TEX, C_OTHER, C_N };
static const char* cname[C_N] = { "advance", "move", "orient", "texanim", "other" };
static u32 cchk[C_N], cbad[C_N];

#define MAXOBJ 64
static u32 g_obj[MAXOBJ], g_ar[MAXOBJ], g_task[MAXOBJ];
static int g_n;

/* classify a word address; -1 = excluded */
static int classify(u32 a)
{
    for (int i = 0; i < g_n; i++) {
        u32 o = g_obj[i], r = g_ar[i], t = g_task[i];
        if (a >= o && a < o + 0x70) {
            u32 off = a - o;
            if (off >= 0x60 && off < 0x68) return -1;       /* sfx (stubbed) */
            if (off >= 0x14 && off < 0x38) return C_ORIENT;
            if (off >= 0x38 && off < 0x44) return C_MOVE;
            if (off == 0x50) return C_TEX;
            return C_OTHER;
        }
        if (a >= r && a < r + 0x48) {
            u32 off = a - r;
            if (off == 0x04 || off == 0x0C) return C_ADV;
            if (off == 0x10 || (off >= 0x18 && off < 0x24)) return C_MOVE;
            return C_OTHER;
        }
        if (a >= t && a < t + 0x18) {
            u32 off = a - t;
            if (off == 0x04 || off == 0x10) return C_TEX;
            return C_OTHER;
        }
    }
    if (a >= OBJ_G_DISP_TBL && a < OBJ_G_DISP_TBL + 0x44 * 0x100) {
        /* display slots belong to the renderer; the updater only writes the
         * u16 at slot+0 of its own objects' slots -> compare those words */
        for (int i = 0; i < g_n; i++)
            if (a == OBJ_G_DISP_TBL + (u32)(gc_rs16(g_obj[i] + 0x0E) * 0x44)) return C_TEX;
        return -1;
    }
    return C_OTHER;
}

int main(int argc, char** argv)
{
    const char* seqp = argc > 1 ? argv[1] : "fixtures/objseq_r3.bin";
    const char* stp  = argc > 2 ? argv[2] : "fixtures/objstatic_r3.bin";
    Seq s, st;
    if (seq_load(seqp, &s) || seq_load(stp, &st)) {
        printf("SKIP: cannot load %s / %s\n", seqp, stp);
        return 0;
    }
    gc_rdram_init();
    seq_apply(&st, 0);

    /* consts: every rodata constant embedded in objmath.c equals the dump */
    for (int i = 0; g_objmath_f32_addr[i]; i++)
        GC_CHECK_U32(gc_r32(g_objmath_f32_addr[i]), g_objmath_f32_bits[i], "objmath f32 rodata");
    for (int i = 0; g_objmath_f64_addr[i]; i++)
        GC_CHECK(gc_r64(g_objmath_f64_addr[i]) == g_objmath_f64_bits[i], "objmath f64 rodata");
    seq_apply(&s, 0);
    GC_CHECK_U32(gc_r32(OBJ_G_DT), 0x3D088889u, "dt = 1/30");
    /* rodata the updater reads directly: compared against independent
     * expected bit patterns (150^2, 450^2, 0.0425 s), not against itself */
    GC_CHECK_U32(gc_r32(OBJ_G_SFXDIST2_A), 0x46AFC800u, "orient sfx radius^2 = 22500.0f");
    GC_CHECK_U32(gc_r32(OBJ_G_SFXDIST2_B), 0x4845C100u, "move sfx radius^2 = 202500.0f");
    GC_CHECK_U32(gc_r32(OBJ_G_TEXTIMER_B), 0x3D2E147Bu, "model id 0x16D tex timer = 0.0425f");

    /* find the 0x800C0AC0 tasks (stride 0x18 list @ 0x80138880) */
    for (u32 a = 0x80138880u; a + 0x18 <= 0x80138A80u; a += 0x18) {
        if (gc_r32(a + 0x14) != 0x800C0AC0u) continue;
        if (g_n >= MAXOBJ) break;
        g_task[g_n] = a; g_obj[g_n] = gc_r32(a + 0x0C); g_ar[g_n] = gc_r32(g_obj[g_n] + 0x6C);
        g_n++;
    }
    GC_CHECK(g_n == 21, "21 path-object tasks on Track 1");
    printf("objects: %d tasks, %u frames (%u..%u)\n", g_n, s.nfr, s.frnum[0], s.frnum[s.nfr - 1]);
    for (u32 k = 1; k < s.nfr; k++)
        if (s.frnum[k] != s.frnum[k - 1] + 1) { GC_CHECK(0, "frames consecutive"); break; }

    /* compared ranges */
    struct { u32 a, len; } cmp[] = {
        { 0x80383DE0u, 0x620 },            /* AnimRec chunk   */
        { 0x8014DF00u, 0xA00 },            /* objects         */
        { 0x80138880u, 0x200 },            /* tasks           */
        { 0x803456D0u, 0x3F0 },            /* PTHD (flags)    */
        { 0x80130F00u, 0x700 },            /* display slots   */
    };
    u32 first_bad_frame = 0; int reported = 0;
    u32 seg_changes = 0, rev_changes = 0;

    for (u32 k = 0; k + 1 < s.nfr; k++) {
        seq_apply(&s, k);
        for (int i = 0; i < g_n; i++) anim_object_update(g_task[i], 1);
        for (u32 c = 0; c < GC_ARRAY_COUNT(cmp); c++)
            for (u32 a = cmp[c].a; a < cmp[c].a + cmp[c].len; a += 4) {
                int cl = classify(a);
                if (cl < 0) continue;
                const u8* w = seq_word(&s, k + 1, a);
                if (!w) continue;
                u32 want = gc_be32(w), got = gc_r32(a);
                const u8* w0 = seq_word(&s, k, a);
                if (cl == C_ADV && w0 && a % 0x48 != 0) {
                    /* count segment / direction events for the report */
                }
                cchk[cl]++;
                if (want != got) {
                    cbad[cl]++;
                    if (!first_bad_frame) first_bad_frame = s.frnum[k];
                    if (reported < 12) {
                        reported++;
                        printf("  MISMATCH frame %u->%u %-7s @%08X got %08X (%g) want %08X (%g)\n",
                               s.frnum[k], s.frnum[k + 1], cname[cl], a, got,
                               gc_f32_from_bits(got), want, gc_f32_from_bits(want));
                    }
                }
            }
        for (int i = 0; i < g_n; i++) {
            const u8* a0 = seq_word(&s, k, g_ar[i] + 0x0C);
            const u8* a1 = seq_word(&s, k + 1, g_ar[i] + 0x0C);
            if (a0 && a1) {
                if (gc_be16(a0) != gc_be16(a1)) seg_changes++;
                if (gc_be16(a0 + 2) != gc_be16(a1 + 2)) rev_changes++;
            }
        }
    }
    /* free-run: load frame 0 once, then run the updater 659 times with no
     * reloads; the object/anim/task state must track the emulator exactly
     * (proves no hidden external writer and no drift). */
    {
        u32 bad = 0, chk = 0;
        seq_apply(&s, 0);
        for (u32 k = 0; k + 1 < s.nfr; k++) {
            for (int i = 0; i < g_n; i++) anim_object_update(g_task[i], 1);
            for (u32 c = 0; c < GC_ARRAY_COUNT(cmp); c++)
                for (u32 a = cmp[c].a; a < cmp[c].a + cmp[c].len; a += 4) {
                    int cl = classify(a);
                    if (cl < 0) continue;
                    const u8* w = seq_word(&s, k + 1, a);
                    if (!w) continue;
                    chk++;
                    if (gc_be32(w) != gc_r32(a)) {
                        if (bad < 6) printf("  FREERUN MISMATCH frame %u %s @%08X got %08X want %08X\n",
                                            s.frnum[k + 1], cname[cl], a, gc_r32(a), gc_be32(w));
                        bad++;
                    }
                }
        }
        printf("  freerun  %8u words compared over %u frames, %u mismatches\n", chk, s.nfr - 1, bad);
        GC_CHECK(bad == 0, "freerun");
    }
    printf("events exercised: %u segment steps, %u direction flips\n", seg_changes, rev_changes);
    for (int c = 0; c < C_N; c++) {
        printf("  %-8s %8u words compared, %u mismatches\n", cname[c], cchk[c], cbad[c]);
        GC_CHECK(cbad[c] == 0, cname[c]);
    }
    GC_CHECK(seg_changes > 0 && rev_changes > 0, "sequence exercises segment steps and reversals");
    printf("stub calls: sfx_start %u sfx_update %u sfx_stop %u sfx_event %u sfx_move %u "
           "sfx_orient %u body %u remove %u\n",
           g_obj_stubs.sfx_start, g_obj_stubs.sfx_update, g_obj_stubs.sfx_stop,
           g_obj_stubs.sfx_event, g_obj_stubs.sfx_move, g_obj_stubs.sfx_orient,
           g_obj_stubs.body, g_obj_stubs.remove);
    printf("decompiled anim_path_reset (0x800C085C) calls: %u\n", g_obj_reset_calls);
    printf("math paths: slerp endpoint %u, slerp sin-weighted %u, slerp lerp %u, quat_to_mat3 %u\n",
           g_objmath_counts[0], g_objmath_counts[1], g_objmath_counts[2], g_objmath_counts[3]);
    (void)first_bad_frame;
    return gc_test_summary("objects");
}
