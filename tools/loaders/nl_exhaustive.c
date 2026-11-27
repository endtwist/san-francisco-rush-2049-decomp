/*
 * nl_exhaustive.c -- every resource of the ROM through the native loaders, not only the ones the sessions load.
 *
 * Called once from the capture hook (NL_EXHAUSTIVE=1) inside the running game. Everything it touches in RDRAM is
 * saved first and restored after, so the session goes on unchanged.
 *
 *  1. All 183 ids, file form: native load, serialize the loaded form, compare with the decoded file (formats whose
 *     game loader only copies the file), or note the structure for OBJS containers.
 *  2. Every OBJS container (82 ids), against the game's own res_slot_fixup run in scratch memory, for all twelve
 *     relocation parameter sets: players 0 / 1 / 2, high / low detail option, mirror off / on. Block bytes and the
 *     per-slot tables are compared.
 *  3. Language strings (ids 0..5): the game's lang_text_parse on each, block bytes and the text context.
 *  4. Road (ids 139..157): the game's road_tables_init on each, the table pointers it sets.
 */
#include "pp_rt.h"
#if __has_include("pp_mem.h")
#include "pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nl_verify.h"
#include "../../game/native/loaders/nl_core.h"
#include "../../game/native/loaders/nl_formats.h"
#include "../../game/native/loaders/nl_save.h"
#include <zlib.h>

extern FILE *nl_log;
extern const char *nl_session;

#define SCRATCH 0x80500000u
#define SLOT0 0x80156D38u

static const int OBJS_IDS_LO1 = 22, OBJS_IDS_HI1 = 37, OBJS_IDS_LO2 = 54, OBJS_IDS_HI2 = 119;
static int is_objs(int id) { return (id >= OBJS_IDS_LO1 && id <= OBJS_IDS_HI1) || (id >= OBJS_IDS_LO2 && id <= OBJS_IDS_HI2); }

/* a saved piece of RDRAM */
typedef struct { u32 a, n; u8 *b; } Save;
static void save(Save *s, u32 a, u32 n) { s->a = a; s->n = n; s->b = (u8 *)malloc(n); memcpy(s->b, pp_p(a, n), n); }
static void restore(Save *s) { memcpy(pp_p(s->a, s->n), s->b, s->n); free(s->b); }

static void file_round_trip(int id)
{
    uint32_t fs = 0;
    char d[160] = "";
    u8 *file = nl_verify_file(id, &fs, d, sizeof d);
    const char *err = NULL;
    NlLoadParams p = { .base = SCRATCH, .flags = 10, .mirror = 0, .first = 1 };
    NlRes *r;
    NlCoverage cv;
    int ok = 1;
    char detail[200] = "";
    if (!file) { fprintf(nl_log, "NLEXH %d none FAIL %s\n", id, d); return; }
    r = nl_res_load(id, file, fs, &p, &err);
    if (!r) { fprintf(nl_log, "NLEXH %d %s FAIL load: %s\n", id, nl_format_name(nl_format_of_id(id)), err ? err : "?"); free(file); return; }
    nl_res_coverage(r, &cv);
    if (!is_objs(id)) {
        u8 *buf = (u8 *)calloc(1, fs + 16);
        size_t n = nl_res_serialize_loaded(r, buf, fs);
        if (n != fs) { ok = 0; snprintf(detail, sizeof detail, "serialize returned %zu of %u", n, fs); }
        else if (memcmp(buf, file, fs)) {
            size_t i = 0;
            while (buf[i] == file[i]) i++;
            ok = 0;
            snprintf(detail, sizeof detail, "differs from +0x%zX", i);
        }
        free(buf);
    }
    if (ok && nl_res_bad_pointers(r)) { ok = 0; snprintf(detail, sizeof detail, "bad-pointers=%d", nl_res_bad_pointers(r)); }
    if (ok && nl_res_dl_problems(r)) { ok = 0; snprintf(detail, sizeof detail, "dl-problems=%d", nl_res_dl_problems(r)); }
    fprintf(nl_log, "NLEXH %d %s roundtrip %s size=%u typed=%zu image=%zu dl=%zu other=%zu ptrs=%zu %s\n", id,
            nl_format_name(nl_format_of_id(id)), ok ? "OK" : "FAIL", fs, cv.typed, cv.image, cv.display_list, cv.other,
            cv.pointers, detail);
    nl_res_free(r);
    free(file);
}

/* one OBJS container: the game's fixup against the native loader, under every parameter set */
static void objs_differential(int id, u32 slot)
{
    uint32_t fs = 0;
    char d[160] = "";
    u8 *file = nl_verify_file(id, &fs, d, sizeof d);
    int combos = 0, bad = 0;
    char first_bad[220] = "";
    Save sblock, sslot, stab[4], sglob;
    u32 sr = SLOT0 + slot * 20u;
    if (!file) return;
    save(&sblock, SCRATCH, fs);
    save(&sslot, sr, 20);
    save(&stab[0], 0x801161F4u + slot * 8, 8);
    save(&stab[1], 0x80151AE8u + slot * 8, 8);
    save(&stab[2], 0x80138670u + slot * 8, 8);
    save(&stab[3], 0x801392D0u, 8);
    save(&sglob, 0x8014A108u, 2);
    u8 g_hhigh = *pp_p(0x80152570u, 1), g_mirror = *pp_p(0x80140A04u, 1);
    for (int nh = 0; nh < 3; nh++)
        for (int hh = 0; hh < 2; hh++)
            for (int mi = 0; mi < 2; mi++) {
                u32 flags = (nh == 1 ? 2 : nh == 2 ? 4 : 0) | (hh ? 16 : 8);
                memcpy(pp_p(SCRATCH, fs), file, fs);
                pp_st_u8(sr + 0, 1); pp_st_u8(sr + 1, 0); pp_st_u8(sr + 2, 0); pp_st_u8(sr + 3, 1); pp_st_u8(sr + 4, 0);
                pp_st_u8(sr + 5, 0); pp_st_u8(sr + 6, (u8)id); pp_st_u32(sr + 12, SCRATCH); pp_st_u32(sr + 16, 0);
                pp_st_u16(0x8014A108u, (u16)nh); pp_st_u8(0x80152570u, (u8)hh); pp_st_u8(0x80140A04u, (u8)mi);
                pp_call_v(0x80096CA8u, "ii", "res_slot_fixup", 2, pp_ai(slot), pp_ai(1));
                NlVerifyIn in = { .slot = slot, .id = (unsigned)id, .f3 = 1, .base = SCRATCH, .flags = flags, .mirror = mi, .session = nl_session };
                NlRes *r = nl_verify_native(&in, &fs, d, sizeof d);
                char det[200] = "";
                int ok = 0;
                if (r) {
                    ok = nl_verify_block(r, SCRATCH, fs, 0, NULL, 0, det, sizeof det);
                    if (ok) {
                        NlSlotTables t;
                        nl_res_slot_tables(r, &t);
                        u32 want[8] = { t.objs_ptr, t.objs_count, t.texs_ptr, t.texs_count, t.pals_ptr, t.pals_count, t.pthd_ptr, t.pthd_count };
                        u32 got[8] = { pp_ld_u32(0x801161F4u + slot * 8), pp_ld_u32(0x801161F4u + slot * 8 + 4), pp_ld_u32(0x80151AE8u + slot * 8),
                                       pp_ld_u32(0x80151AE8u + slot * 8 + 4), pp_ld_u32(0x80138670u + slot * 8), pp_ld_u32(0x80138670u + slot * 8 + 4),
                                       pp_ld_u32(0x801392D0u), pp_ld_u32(0x801392D4u) };
                        int n = (id >= 101 && id <= 119) ? 8 : 6;
                        for (int i = 0; i < n; i++)
                            if (want[i] != got[i]) { ok = 0; snprintf(det, sizeof det, "table word %d native 0x%X ram 0x%X", i, want[i], got[i]); break; }
                    }
                    if (ok && nl_res_dl_problems(r)) { ok = 0; snprintf(det, sizeof det, "dl-problems=%d", nl_res_dl_problems(r)); }
                    nl_res_free(r);
                } else ok = 0;
                combos++;
                if (!ok) {
                    bad++;
                    if (!first_bad[0]) snprintf(first_bad, sizeof first_bad, "nhum=%d hhigh=%d mirror=%d: %s", nh, hh, mi, det);
                }
            }
    pp_st_u8(0x80152570u, g_hhigh); pp_st_u8(0x80140A04u, g_mirror);
    restore(&sblock); restore(&sslot); for (int i = 0; i < 4; i++) restore(&stab[i]); restore(&sglob);
    free(file);
    fprintf(nl_log, "NLEXH %d objs fixup-differential %s combos=%d failed=%d %s\n", id, bad ? "FAIL" : "OK", combos, bad, first_bad);
}

static void strings_differential(int id, u32 slot)
{
    uint32_t fs = 0;
    char d[160] = "";
    u8 *file = nl_verify_file(id, &fs, d, sizeof d);
    Save sblock, sslot, sctx, sptr;
    u32 sr = SLOT0 + slot * 20u;
    if (!file) return;
    save(&sblock, SCRATCH, fs); save(&sslot, sr, 20); save(&sctx, 0x8017A4E0u, 0x28); save(&sptr, 0x80140AF0u, 4);
    memcpy(pp_p(SCRATCH, fs), file, fs);
    pp_st_u8(sr + 0, 1); pp_st_u8(sr + 5, 0); pp_st_u8(sr + 6, (u8)id); pp_st_u32(sr + 12, SCRATCH);
    pp_st_u32(0x80140AF0u, slot);
    pp_call_v(0x800A4E58u, "", "lang_text_parse", 0);
    NlVerifyIn in = { .slot = slot, .id = (unsigned)id, .base = SCRATCH, .session = nl_session };
    NlRes *r = nl_verify_native(&in, &fs, d, sizeof d);
    char det[200] = "";
    int ok = 0;
    if (r) {
        ok = nl_verify_block(r, SCRATCH, fs, 1, NULL, 0, det, sizeof det);
        if (ok) {
            const NlStrings *s = nl_res_strings(r);
            u32 ctx = 0x8017A4E0u;
            u32 want[12] = { s->n[0], nl_res_n64(r, s->t0), s->n[1], nl_res_n64(r, s->t1), s->n[2], nl_res_n64(r, s->t2),
                             s->n[3], nl_res_n64(r, s->t3), s->n[4], nl_res_n64(r, s->t4), s->n[5], nl_res_n64(r, s->t5) };
            u32 got[12] = { pp_ld_u16(ctx), pp_ld_u32(ctx + 4), pp_ld_u16(ctx + 8), pp_ld_u32(ctx + 12), pp_ld_u16(ctx + 10),
                            pp_ld_u32(ctx + 16), pp_ld_u16(ctx + 20), pp_ld_u32(ctx + 28), pp_ld_u16(ctx + 22), pp_ld_u32(ctx + 32),
                            pp_ld_u16(ctx + 24), pp_ld_u32(ctx + 36) };
            for (int i = 0; i < 12; i++) if (want[i] != got[i]) { ok = 0; snprintf(det, sizeof det, "context word %d native 0x%X ram 0x%X", i, want[i], got[i]); break; }
        }
        nl_res_free(r);
    }
    restore(&sblock); restore(&sslot); restore(&sctx); restore(&sptr);
    free(file);
    fprintf(nl_log, "NLEXH %d strings lang_text_parse-differential %s %s\n", id, ok ? "OK" : "FAIL", ok ? "" : det);
}

static void road_differential(int id)
{
    uint32_t fs = 0;
    char d[160] = "";
    u8 *file = nl_verify_file(id, &fs, d, sizeof d);
    static const u32 gl[9] = { 0x801526DCu, 0x801526F0u, 0x80152034u, 0x80124EECu, 0x801497F8u, 0x8015201Cu, 0x801525ECu, 0x80152568u, 0x80152460u };
    Save sg[9], sc, sblock;
    if (!file) return;
    save(&sblock, SCRATCH, fs);
    memcpy(pp_p(SCRATCH, fs), file, fs);
    for (int i = 0; i < 9; i++) save(&sg[i], gl[i], 4);
    save(&sc, 0x8015267Cu, 2);
    pp_st_u32(0x801526DCu, SCRATCH);
    pp_call_v(0x800AB638u, "", "road_tables_init", 0);
    NlVerifyIn in = { .slot = 0, .id = (unsigned)id, .base = SCRATCH, .session = nl_session };
    NlRes *r = nl_verify_native(&in, &fs, d, sizeof d);
    char det[200] = "";
    int ok = 0;
    if (r) {
        const NlRoad *rd = nl_res_road(r);
        u32 want[9] = { SCRATCH, nl_res_n64(r, rd->seg), nl_res_n64(r, rd->node), nl_res_n64(r, rd->poly), nl_res_n64(r, rd->vert),
                        nl_res_n64(r, rd->mover), rd->hdr.count[4], nl_res_n64(r, rd->vidx), nl_res_n64(r, rd->polylists) };
        u32 got[9] = { pp_ld_u32(0x801526F0u), pp_ld_u32(0x80152034u), pp_ld_u32(0x80124EECu), pp_ld_u32(0x801497F8u),
                       pp_ld_u32(0x8015201Cu), pp_ld_u32(0x801525ECu), pp_ld_u16(0x8015267Cu), pp_ld_u32(0x80152568u), pp_ld_u32(0x80152460u) };
        ok = 1;
        for (int i = 0; i < 9; i++) if (want[i] != got[i]) { ok = 0; snprintf(det, sizeof det, "word %d native 0x%X ram 0x%X", i, want[i], got[i]); break; }
        nl_res_free(r);
    }
    for (int i = 0; i < 9; i++) restore(&sg[i]);
    restore(&sc);
    restore(&sblock);
    free(file);
    fprintf(nl_log, "NLEXH %d road road_tables_init-differential %s %s\n", id, ok ? "OK" : "FAIL", ok ? "" : det);
}

/* a slot nothing uses, for the scratch loads */
static int free_slot(void)
{
    for (int i = 63; i >= 0; i--)
        if (pp_ld_u32(SLOT0 + (u32)i * 20u + 12) == 0) return i;
    return -1;
}

/* ghost frames: a note compressed the way pak_ghost_compress does (raw DEFLATE, level 9, 1 KB window, memLevel 4),
 * inflated by the game's inflate_ram and by the native loader */
static void ghost_differential(void)
{
    enum { NFR = 1500 };
    u8 frames[3 * NFR], packed[8192];
    z_stream z;
    u32 seed = 12345;
    Save sb;
    int ok = 0, rc = -9;
    size_t csize;
    char det[120] = "";
    for (int i = 0; i < 3 * NFR; i++) {
        seed = seed * 1664525u + 1013904223u;
        frames[i] = (u8)((i / 3) % 7 == 0 ? (seed >> 24) : (i % 3) * 40 + ((i / 90) & 15));
    }
    memset(&z, 0, sizeof z);
    deflateInit2(&z, 9, Z_DEFLATED, -10, 4, Z_DEFAULT_STRATEGY);
    z.next_in = frames; z.avail_in = sizeof frames; z.next_out = packed; z.avail_out = sizeof packed;
    deflate(&z, Z_FINISH);
    csize = z.total_out;
    deflateEnd(&z);
    save(&sb, SCRATCH, 0x40000);
    {
        u8 *m = pp_p(SCRATCH, 0x40000);
        memset(m, 0, 88);
        m[4] = 0x11;
        nl_put32(m + 60, (u32)csize);
        nl_put32(m + 64, sizeof frames);
        memcpy(m + 88, packed, csize);
        s32 n = (s32)pp_call_i(0x8000697Cu, "iii", "inflate_ram", 3, pp_ai(SCRATCH + 88), pp_ai((u32)csize), pp_ai(SCRATCH + 0x20000));
        NlGhost g;
        rc = nl_ghost_load(&g, m, 88 + csize);
        if (rc) snprintf(det, sizeof det, "native load rc=%d", rc);
        else if ((size_t)n != sizeof frames) snprintf(det, sizeof det, "game inflated %d bytes, expected %zu", n, sizeof frames);
        else if (g.nframes_bytes != sizeof frames || memcmp(g.frames, frames, sizeof frames)) snprintf(det, sizeof det, "native frames differ");
        else if (memcmp(pp_p(SCRATCH + 0x20000, sizeof frames), g.frames, sizeof frames)) snprintf(det, sizeof det, "game frames differ from native");
        else if (g.count != NFR) snprintf(det, sizeof det, "count %u", g.count);
        else ok = 1;
        if (!rc) nl_ghost_free(&g);
    }
    restore(&sb);
    fprintf(nl_log, "NLEXH ghost inflate_ram-differential %s csize=%zu frames=%d %s\n", ok ? "OK" : "FAIL", csize, NFR, det);
}

int nl_exhaustive_run(void)
{
    int slot = free_slot();
    if (slot < 0) { fprintf(nl_log, "NLEXH none FAIL no free slot\n"); return -1; }
    for (int id = 0; id <= 182; id++) file_round_trip(id);
    for (int id = 0; id <= 182; id++)
        if (is_objs(id)) objs_differential(id, (u32)slot);
    for (int id = 0; id <= 5; id++) strings_differential(id, (u32)slot);
    for (int id = 139; id <= 157; id++) road_differential(id);
    ghost_differential();
    fflush(nl_log);
    return 0;
}
