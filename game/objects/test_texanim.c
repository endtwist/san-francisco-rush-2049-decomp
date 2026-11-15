/* ============================================================================
 * gamecore/objects/test_texanim.c — frame-by-frame validation of the track
 * texture animator 0x800BD2C8 (UV scroll + flipbook) against emulator RDRAM.
 *
 * Fixture: fixtures/texseq_t1.bin(.gz) — 361 consecutive frames (Track 1,
 * race_state.st, no input) of: globals, scroll/flipbook tables
 * 0x80119000-0x8011A800, track index, 0x80156990, texture DLs
 * 0x802A0000-0x802A7000, TXHD, the flame DLs @0x80356900/0x8041EB00.
 * For each frame k: load k, set ticks (0x8002EB98) = 2 (value observed at
 * the call site, docs/045 §5), run tex_anim_update, compare every word of
 * the tables + DL regions with frame k+1. Then free-run 360 frames.
 * ==========================================================================*/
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
