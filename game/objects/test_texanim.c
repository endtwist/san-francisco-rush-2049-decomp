/*
 * test_texanim — checks the texture animator against recorded RDRAM frames.
 *
 * Loads a sequence of 361 consecutive Track 1 frames (globals, scroll and
 * flipbook tables, texture display lists, the flame display lists). For each
 * frame k it loads the state, sets ticks (0x8002EB98) to 2, runs
 * tex_anim_update and compares every word of the tables and display list
 * regions with frame k + 1; then it free-runs 360 frames.
 *
 * ROM: none (C helper)
 */
#include "objects.h"
#include "objseq.h"

int main(int argc, char** argv)
{
    const char* seqp = argc > 1 ? argv[1] : "fixtures/texseq_t1.bin";
    const char* stp  = argc > 2 ? argv[2] : "fixtures/texstatic_t1.bin";
    Seq s, st;
    if (seq_load(seqp, &s) || seq_load(stp, &st)) { printf("SKIP: cannot load %s / %s\n", seqp, stp); return 0; }
    gc_rdram_init();
    seq_apply(&st, 0);   /* table-of-tables 0x8011A840, rate const 0x80123E28 */
    GC_CHECK_U32(gc_r32(0x80123E28u), 0x3D088880u, "rate constant 0x80123E28");
    struct { u32 a, len; const char* what; } cmp[] = {
        { 0x80119000u, 0x1800, "tables" },
        { 0x802A0000u, 0x7000, "texDLs" },
        { 0x802B0868u, 0x190,  "TXHD" },
        { 0x80356900u, 0x100,  "flameDL1" },
        { 0x8041EB00u, 0x100,  "flameDL2" },
    };
    u32 chk = 0, bad = 0, changed = 0, tile_changes = 0, img_changes = 0;
    for (u32 k = 0; k + 1 < s.nfr; k++) {
        seq_apply(&s, k);
        gc_w32(OBJ_G_TICKS, 2);
        tex_anim_update(gc_r32(OBJ_G_TICKS));
        for (u32 c = 0; c < GC_ARRAY_COUNT(cmp); c++)
            for (u32 a = cmp[c].a; a < cmp[c].a + cmp[c].len; a += 4) {
                const u8* w1 = seq_word(&s, k + 1, a), *w0 = seq_word(&s, k, a);
                if (!w1) continue;
                u32 want = gc_be32(w1), got = gc_r32(a);
                chk++;
                if (gc_be32(w0) != want) {
                    changed++;
                    if ((want >> 24) == 0xF2 && a >= 0x802A0000u && a < 0x802A7000u) tile_changes++;
                    if (a == 0x802A0B14u) img_changes++;
                }
                if (got != want) {
                    if (bad < 10) printf("  MISMATCH frame %u %s @%08X got %08X want %08X\n",
                                         s.frnum[k + 1], cmp[c].what, a, got, want);
                    bad++;
                }
            }
    }
    printf("texanim: %u frames, %u words compared, %u changed in RDRAM (%u tile-size, %u settimg), %u mismatches\n",
           s.nfr - 1, chk, changed, tile_changes, img_changes, bad);
    GC_CHECK(bad == 0, "uvscroll+flipbook single-step");
    GC_CHECK(tile_changes > 0, "sequence exercises UV scroll");
    GC_CHECK(img_changes > 0, "sequence exercises flipbook");
    {   /* free run from frame 0 */
        u32 fb = 0, fc = 0;
        seq_apply(&s, 0);
        for (u32 k = 0; k + 1 < s.nfr; k++) {
            gc_w32(OBJ_G_TICKS, 2);
            tex_anim_update(2);
            for (u32 c = 0; c < GC_ARRAY_COUNT(cmp); c++)
                for (u32 a = cmp[c].a; a < cmp[c].a + cmp[c].len; a += 4) {
                    const u8* w1 = seq_word(&s, k + 1, a);
                    if (!w1) continue;
                    fc++;
                    if (gc_be32(w1) != gc_r32(a)) {
                        if (fb < 6) printf("  FREERUN MISMATCH frame %u @%08X got %08X want %08X\n",
                                           s.frnum[k + 1], a, gc_r32(a), gc_be32(w1));
                        fb++;
                    }
                }
        }
        printf("texanim freerun: %u words, %u mismatches\n", fc, fb);
        GC_CHECK(fb == 0, "texanim freerun");
    }
    return gc_test_summary("texanim");
}
