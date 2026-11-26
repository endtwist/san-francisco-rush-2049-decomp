/*
 * tools/loaders/capture.c -- loader acceptance hooks for the headless runner (development only).
 *
 * Linked into a copy of the runner (tools/loaders/build_runner.sh), it wraps ports of the game with hand
 * entries that run the game's own port first and then compare what it left in RDRAM with the native loaders
 * (game/native/loaders):
 *
 *   res_load 0x80097164            the decoded resource is in RDRAM, chunk tables relocated, display lists
 *                                  relocated: parse the same file natively, serialize for the same base address
 *                                  and flags, compare byte for byte (+ the per-slot tables)         NLRES lines
 *   second-stage loaders           lang_text_parse (strings), the venue loader (placement: seen at its GDAT
 *                                  lookup), road_data_load (route), road_tables_init (road pointers),
 *                                  audio_init (project and sample directory)                        NLSTAGE2 lines
 *   drift                          what the game changes in a loaded block afterwards (sampled)     NLDRIFT lines
 *   NL_EXHAUSTIVE=1                every resource id loaded by the game's own code in scratch memory under all
 *                                  relocation parameters (nl_exhaustive.c)                          NLEXH lines
 *
 * Output goes to $NL_LOG (default stderr); $NL_SESSION names the session. Not part of the game.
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
#include "../../game/native/loaders/nl_data.h"

#define RES_LOAD 0x80097164u
#define SLOT0 0x80156D38u

FILE *nl_log;
const char *nl_session;
static int g_installed;

typedef struct { u32 slot, id, f3, f5, base, size, flags, mirror, nhum, hhigh; } Pre;

/* ---- slots ------------------------------------------------------------------------------------------ */
static u32 slot_base(u32 slot, u32 *id)
{
    u32 r = SLOT0 + slot * 20u;
    u32 d = pp_ld_u32(r + 12);
    *id = pp_ld_u8(r + 6);
    if (!d) return 0;
    return pp_ld_s8(r + 5) ? pp_ld_u32(d) : d;
}
static int slot_find_base(u32 base, u32 lo, u32 hi)
{
    for (u32 i = 0; i < 64; i++) {
        u32 id, b = slot_base(i, &id);
        if (b && b == base && id >= lo && id <= hi) return (int)i;
    }
    return -1;
}

/* ---- drift: what the game changes in a loaded block after the loader is done ------------------------ */
typedef struct { int live; u32 id, slot, base, size; u8 *snap; } Trk;
static Trk g_trk[128];

static void track_add(const Pre *p, u32 fsize)
{
    for (int i = 0; i < 128; i++)
        if (g_trk[i].live && g_trk[i].slot == p->slot) { free(g_trk[i].snap); g_trk[i].live = 0; }
    for (int i = 0; i < 128; i++)
        if (!g_trk[i].live) {
            g_trk[i].live = 1; g_trk[i].id = p->id; g_trk[i].slot = p->slot; g_trk[i].base = p->base; g_trk[i].size = fsize;
            g_trk[i].snap = (u8 *)malloc(fsize);
            memcpy(g_trk[i].snap, pp_p(p->base, fsize), fsize);
            return;
        }
}
static void drift_check(void)
{
    for (int i = 0; i < 128; i++) {
        Trk *t = &g_trk[i];
        if (!t->live) continue;
        u32 id, b = slot_base(t->slot, &id);
        if (b == 0 || id != t->id) { free(t->snap); t->live = 0; continue; }
        if (b != t->base) {
            fprintf(nl_log, "NLMOVE %s %u slot=%u 0x%08X -> 0x%08X\n", nl_session, t->id, t->slot, t->base, b);
            t->base = b; memcpy(t->snap, pp_p(b, t->size), t->size); continue;
        }
        const u8 *ram = pp_p(t->base, t->size);
        if (memcmp(ram, t->snap, t->size) == 0) continue;
        char buf[400]; int n = 0; u32 total = 0, nr = 0;
        for (u32 k = 0; k < t->size; ) {
            if (ram[k] == t->snap[k]) { k++; continue; }
            u32 s = k, last = k;
            while (k < t->size && (ram[k] != t->snap[k] || k - last < 8)) { if (ram[k] != t->snap[k]) last = k; k++; }
            u32 len = last - s + 1; total += len; nr++;
            if (nr <= 8) n += snprintf(buf + n, sizeof buf - n, " +0x%X(%u)", s, len);
            if (getenv("NL_DRIFT_BYTES") && nr <= 4) {
                fprintf(nl_log, "NLDRIFTBYTES %u +0x%X old", t->id, s);
                for (u32 q = 0; q < len && q < 32; q++) fprintf(nl_log, " %02X", t->snap[s + q]);
                fprintf(nl_log, " new");
                for (u32 q = 0; q < len && q < 32; q++) fprintf(nl_log, " %02X", ram[s + q]);
                fprintf(nl_log, "\n");
            }
        }
        fprintf(nl_log, "NLDRIFT %s %u slot=%u 0x%08X bytes=%u ranges=%u%s\n", nl_session, t->id, t->slot, t->base, total, nr, buf);
        fflush(nl_log);
        memcpy(t->snap, ram, t->size);
    }
}

/* ---- res_load -------------------------------------------------------------------------------------- */
static void params_now(Pre *p, u32 slot)
{
    u32 r = SLOT0 + slot * 20u;
    p->slot = slot;
    p->id = pp_ld_u8(r + 6);
    p->f3 = (u8)pp_ld_s8(r + 3);
    p->f5 = (u8)pp_ld_s8(r + 5);
    u32 d = pp_ld_u32(r + 12);
    p->base = p->f5 ? pp_ld_u32(d) : d;
    p->size = pp_ld_u32(r + 8);
    p->nhum = (u32)(s32)(s16)pp_ld_u16(0x8014A108u);
    p->hhigh = (u8)pp_ld_s8(0x80152570u);
    p->mirror = (u8)pp_ld_s8(0x80140A04u);
    {   /* the relocation mask res_slot_fixup builds */
        u32 f = 0;
        if ((s16)p->nhum == 1) f = 2; else if ((s16)p->nhum == 2) f = 4;
        f |= p->hhigh ? 16 : 8;
        p->flags = f;
    }
}

int nl_exhaustive_run(void);
static void check_resdir(void);
static const PPPortInfo *g_real_load;
static PPRet cap_res_load(const PPArg *a)
{
    Pre pre;
    params_now(&pre, a[0].v.i);
    PPRet r = g_real_load->fn(a);
    {
        static int once;
        if (!once) { once = 1; check_resdir(); }
    }
    NlVerifyIn in = { .slot = pre.slot, .id = pre.id, .f3 = pre.f3, .f5 = pre.f5, .base = pre.base,
                      .size = pre.size, .flags = pre.flags, .mirror = pre.mirror != 0,
                      .nhum = (s16)pre.nhum, .hhigh = pre.hhigh, .session = nl_session };
    NlVerifyOut out;
    nl_verify_load(&in, &out);
    fprintf(nl_log, "NLRES %s %u %u 0x%08X 0x%X f3=%u f5=%u flags=%u mirror=%u %s %s %s\n", in.session, pre.id, pre.slot,
            pre.base, out.file_size, pre.f3, pre.f5, pre.flags, pre.mirror != 0, out.format[0] ? out.format : "-",
            out.ok ? "OK" : "FAIL", out.detail);
    fflush(nl_log);
    if (out.file_size) track_add(&pre, out.file_size);
    {
        static int ran, loads;
        if (!ran && ++loads >= 6 && getenv("NL_EXHAUSTIVE")) { ran = 1; nl_exhaustive_run(); }
    }
    return r;
}

/* ---- second-stage loaders ------------------------------------------------------------------------------ */
static int sdir_hook_apply(NlRes *sdir, u32 id);
static void stage2x(const char *what, u32 slot, u32 want_id, int route_mask);
static void stage2(const char *what, u32 slot, u32 want_id) { stage2x(what, slot, want_id, 0); }
static void stage2x(const char *what, u32 slot, u32 want_id, int route_mask)
{
    Pre pre;
    NlVerifyIn in;
    NlRes *n;
    uint32_t fs = 0;
    char detail[200] = "";
    int ok;
    params_now(&pre, slot);
    in = (NlVerifyIn){ .slot = slot, .id = pre.id, .f3 = pre.f3, .f5 = pre.f5, .base = pre.base, .size = pre.size,
                       .flags = pre.flags, .mirror = pre.mirror != 0, .session = nl_session };
    if (want_id != pre.id && want_id != 0xFFFFu) {
        fprintf(nl_log, "NLSTAGE2 %s %s id=%u slot=%u FAIL slot holds id %u\n", nl_session, what, want_id, slot, pre.id);
        return;
    }
    n = nl_verify_native(&in, &fs, detail, sizeof detail);
    if (!n) { fprintf(nl_log, "NLSTAGE2 %s %s id=%u slot=%u 0x%08X FAIL %s\n", nl_session, what, pre.id, slot, pre.base, detail); return; }
    {
        uint32_t ign[2 * 16];
        int ni = 0;
        if (route_mask) {   /* the section byte road_graph_link_build derives from the checkpoint crossings */
            const NlRoute *rt = nl_res_route(n);
            for (int k = 0; rt && k < rt->net.sections && k < 16; k++) { ign[2 * ni] = 828 + 16 * k + 8; ign[2 * ni + 1] = 1; ni++; }
        }
        sdir_hook_apply(n, pre.id);
        ok = nl_verify_block(n, pre.base, fs, 1, ign, ni, detail, sizeof detail);
    }
    fprintf(nl_log, "NLSTAGE2 %s %s id=%u slot=%u 0x%08X %s %s\n", nl_session, what, pre.id, slot, pre.base, ok ? "OK" : "FAIL", ok ? "" : detail);
    nl_res_free(n);
    fflush(nl_log);
}

#define WRAP(NAME, POST)                                                                          \
    static const PPPortInfo *g_real_##NAME;                                                      \
    static PPPortInfo g_info_##NAME;                                                             \
    static PPRet w_##NAME(const PPArg *a) { PPRet r = g_real_##NAME->fn(a); POST(a); return r; }
#define INSTALL(NAME, ADDR)                                                                      \
    do { g_real_##NAME = pp_lookup_generated(ADDR);                                              \
         if (g_real_##NAME) { g_info_##NAME = *g_real_##NAME; g_info_##NAME.fn = w_##NAME; g_info_##NAME.origin = 'h'; pp_hand_add(&g_info_##NAME); } \
         else fprintf(stderr, "capture: 0x%08X not in the registry\n", ADDR); } while (0)

/* the sample directory is engine state: replay the groups the engine has on its group stack (sndPushGroup) */
static int sdir_hook_apply(NlRes *sdir, u32 id)
{
    NlVerifyIn in;
    NlRes *proj;
    uint32_t fs;
    char d[160] = "";
    int cnt = (s16)pp_ld_u16(0x80038390u);
    u32 pbase = 0;
    if (id != 8) return 0;
    for (u32 i = 0; i < 64; i++) {
        u32 pid, b = slot_base(i, &pid);
        if (b && pid == 6) { pbase = b; in = (NlVerifyIn){ .slot = i, .id = 6, .base = b, .session = nl_session }; break; }
    }
    if (!pbase) return 0;
    proj = nl_verify_native(&in, &fs, d, sizeof d);
    if (!proj) return 0;
    for (int k = 0; k < cnt && k < 128; k++) {
        u32 grp = pp_ld_u32(0x80038398u + 4u * (u32)k);
        nl_audio_push_group(sdir, proj, pp_ld_u16(grp + 4), 0xB0000000u | (pp_ld_u32(0x801525FCu) & 0x0FFFFFFFu));
    }
    nl_res_free(proj);
    return 1;
}

/* strings: lang_text_parse 0x800A4E58 turns the pointer tables of the language block into addresses */
static void post_lang(const PPArg *a)
{
    (void)a;
    u32 slot = pp_ld_u32(0x80140AF0u), id, base = slot_base(slot, &id);
    if (!base || id > 5) return;
    stage2("lang_text_parse", slot, id);
    {   /* the text context it fills */
        NlVerifyIn in; NlRes *n; uint32_t fs; char d[160] = "";
        in = (NlVerifyIn){ .slot = slot, .id = id, .base = base, .session = nl_session };
        n = nl_verify_native(&in, &fs, d, sizeof d);
        if (!n) return;
        const NlStrings *s = nl_res_strings(n);
        u32 ctx = 0x8017A4E0u;
        u32 want[12] = { s->n[0], nl_res_n64(n, s->t0), s->n[1], nl_res_n64(n, s->t1), s->n[2], nl_res_n64(n, s->t2),
                         s->n[3], nl_res_n64(n, s->t3), s->n[4], nl_res_n64(n, s->t4), s->n[5], nl_res_n64(n, s->t5) };
        u32 got[12] = { pp_ld_u16(ctx), pp_ld_u32(ctx + 4), pp_ld_u16(ctx + 8), pp_ld_u32(ctx + 12), pp_ld_u16(ctx + 10),
                        pp_ld_u32(ctx + 16), pp_ld_u16(ctx + 20), pp_ld_u32(ctx + 28), pp_ld_u16(ctx + 22), pp_ld_u32(ctx + 32),
                        pp_ld_u16(ctx + 24), pp_ld_u32(ctx + 36) };
        int bad = -1;
        for (int i = 0; i < 12; i++) if (want[i] != got[i]) { bad = i; break; }
        if (bad >= 0) fprintf(nl_log, "NLSTAGE2 %s text_context id=%u FAIL word %d native 0x%08X ram 0x%08X\n", nl_session, id, bad, want[bad], got[bad]);
        else fprintf(nl_log, "NLSTAGE2 %s text_context id=%u OK\n", nl_session, id);
        nl_res_free(n);
    }
}
WRAP(lang, post_lang)

/* placement: the venue loader relocates the WHDR entries and then looks GDAT up */
static void post_lookup(const PPArg *a)
{
    if (a[1].v.i != 0x47444154u) return;       /* 'GDAT' */
    u32 table = a[0].v.i;
    if (!table) return;
    u32 base = pp_ld_u32(table);
    int s = slot_find_base(base, 120, 138);
    if (s < 0) return;
    stage2("venue_whdr", (u32)s, 0xFFFFu);
}
WRAP(lookup, post_lookup)

/* route: road_data_load 0x800BAAA0 stores each section's point-array address in the route block */
static void post_route(const PPArg *a)
{
    (void)a;
    u32 base = pp_ld_u32(0x80153F20u);
    int s = slot_find_base(base, 158, 182);
    if (s >= 0) stage2x("road_data_load", (u32)s, 0xFFFFu, 1);
}
WRAP(route, post_route)

/* road: road_tables_init 0x800AB638 points the globals into the road block */
static void post_road(const PPArg *a)
{
    (void)a;
    u32 base = pp_ld_u32(0x801526DCu);
    int s = slot_find_base(base, 139, 157);
    if (s < 0) return;
    {
        u32 id; NlVerifyIn in; NlRes *n; uint32_t fs; char d[160] = "";
        slot_base((u32)s, &id);
        in = (NlVerifyIn){ .slot = (u32)s, .id = id, .base = base, .session = nl_session };
        n = nl_verify_native(&in, &fs, d, sizeof d);
        if (!n) return;
        const NlRoad *rd = nl_res_road(n);
        u32 want[9] = { base, nl_res_n64(n, rd->seg), nl_res_n64(n, rd->node), nl_res_n64(n, rd->poly), nl_res_n64(n, rd->vert),
                        nl_res_n64(n, rd->mover), rd->hdr.count[4], nl_res_n64(n, rd->vidx), nl_res_n64(n, rd->polylists) };
        u32 got[9] = { pp_ld_u32(0x801526F0u), pp_ld_u32(0x80152034u), pp_ld_u32(0x80124EECu), pp_ld_u32(0x801497F8u),
                       pp_ld_u32(0x8015201Cu), pp_ld_u32(0x801525ECu), pp_ld_u16(0x8015267Cu), pp_ld_u32(0x80152568u),
                       pp_ld_u32(0x80152460u) };
        int bad = -1;
        for (int i = 0; i < 9; i++) if (want[i] != got[i]) { bad = i; break; }
        if (bad >= 0) fprintf(nl_log, "NLSTAGE2 %s road_tables_init id=%u FAIL word %d native 0x%08X ram 0x%08X\n", nl_session, id, bad, want[bad], got[bad]);
        else fprintf(nl_log, "NLSTAGE2 %s road_tables_init id=%u OK\n", nl_session, id);
        nl_res_free(n);
    }
}
WRAP(road, post_road)

/* audio: audio_init 0x800A5D34 requests, activates and patches resources 6, 7 and 8 */
static void post_audio(const PPArg *a)
{
    (void)a;
    for (u32 i = 0; i < 64; i++) {
        u32 id, b = slot_base(i, &id);
        if (b && id >= 6 && id <= 8) stage2("audio_init", i, id);
    }
}
WRAP(audio, post_audio)

/* ---- the resource directory: compared once, at the first load -------------------------------------------- */
static u8 *read_file(const char *rel, size_t *n)
{
    char path[1024];
    FILE *f;
    u8 *b;
    snprintf(path, sizeof path, "%s/data/%s", gc_res_dir(), rel);
    f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); *n = (size_t)ftell(f); fseek(f, 0, SEEK_SET);
    b = (u8 *)malloc(*n);
    if (fread(b, 1, *n, f) != *n) { free(b); b = NULL; }
    fclose(f);
    return b;
}
static void check_resdir(void)
{
    static NlResDir d;
    size_t n1, n2, n3;
    u8 *gc = read_file("code/gamecode/data_8010FD80.bin", &n1), *b1 = read_file("code/boot/boot_data_1_8002AF80.bin", &n2),
       *b2 = read_file("code/boot/boot_data_2_8002E440.bin", &n3);
    int bad = 0, first = -1;
    if (!gc || !b1 || !b2 || nl_resdir_load(&d, gc, n1, b1, n2, b2, n3) != 0) {
        fprintf(nl_log, "NLDATA resdir FAIL cannot load the data sections\n");
        goto out;
    }
    for (int i = 0; i < NL_RESDIR_COUNT; i++) {
        if (d.rom[i] != pp_ld_u32(0x8011B5BCu + 4u * (u32)i) || (u32)d.method[i] != pp_ld_u32(0x80123564u + 4u * (u32)i) ||
            d.chunked[i] != pp_ld_s8(0x801234ACu + (u32)i) || d.size[i] != pp_ld_u32(0x8002E580u + 4u * (u32)i)) {
            bad++;
            if (first < 0) first = i;
        }
    }
    if (d.language != pp_ld_u8(0x8002E860u) || d.overlay_rom[0] != pp_ld_u32(0x8002B020u) || d.overlay_rom[1] != pp_ld_u32(0x8002B024u)) bad++;
    fprintf(nl_log, "NLDATA %s resdir %s entries=%d bad=%d%s\n", nl_session, bad ? "FAIL" : "OK", NL_RESDIR_COUNT, bad, first >= 0 ? " (first id)" : "");
out:
    free(gc); free(b1); free(b2);
}

/* ---- save data ------------------------------------------------------------------------------------------ */
/* profile_load 0x800CCEFC: the profile image the note holds is parsed natively, written back and its block checksums checked */
static void post_profile(const PPArg *a)
{
    u32 h = a[0].v.i, obj = pp_ld_u32(h), data = obj && pp_ld_u32(obj + 44) ? pp_ld_u32(pp_ld_u32(obj + 44)) : 0;   /* **(obj + 0x2C) */
    NlProfile pr;
    u8 img[NL_PROFILE_SIZE], out[NL_PROFILE_SIZE];
    int vok = 0, bad;
    char which[160];
    if (!data) return;
    memcpy(img, pp_p(data, NL_PROFILE_SIZE), NL_PROFILE_SIZE);
    nl_profile_parse(&pr, img, sizeof img);
    nl_profile_serialize(&pr, out, sizeof out);
    bad = nl_profile_check(&pr, &vok, which, sizeof which);
    {   /* the game's own check (no repair): it must call the same blocks bad */
        s32 game_bad = (s32)pp_call_i(0x800C7818u, "ii", "pak_note_check_repair", 2, pp_ai(h), pp_ai(0));
        fprintf(nl_log, "NLSAVE %s profile_check game_bad=%d native_bad=%d %s\n", nl_session, game_bad != 0, bad != 0 || !vok,
                (game_bad != 0) == (bad != 0 || !vok) ? "OK" : "FAIL");
    }
    fprintf(nl_log, "NLSAVE %s profile data=0x%08X %s checksums_bad=%d version_ok=%d%s\n", nl_session, data,
            memcmp(img, out, sizeof img) == 0 ? "OK" : "FAIL", bad, vok, which);
    fflush(nl_log);
}
WRAP(profile, post_profile)

/* ghost_load_inflate 0x800CBE08: the frames the game inflated against the native inflate of the note */
static void post_ghost(const PPArg *a)
{
    u32 h = a[0].v.i, o = pp_ld_u32(h), m = o ? pp_ld_u32(pp_ld_u32(o + 40)) : 0, buf, csize;
    NlGhost g;
    int rc, ok = 0;
    char det[120] = "";
    if (!m) return;
    buf = pp_ld_u32(m + 76);
    csize = pp_ld_u32(m + 60);
    if (!buf || csize > 0x100000u) return;
    rc = nl_ghost_load(&g, pp_p(m, 88 + csize), 88 + csize);
    if (rc) snprintf(det, sizeof det, "native load rc=%d", rc);
    else if (g.count != pp_ld_u32(m + 84)) snprintf(det, sizeof det, "count native %u ram %u", g.count, pp_ld_u32(m + 84));
    else if (memcmp(g.frames, pp_p(buf, (u32)g.nframes_bytes), g.nframes_bytes)) snprintf(det, sizeof det, "frames differ");
    else ok = 1;
    fprintf(nl_log, "NLSAVE %s ghost note=0x%08X csize=%u frames=%u %s %s\n", nl_session, m, csize, rc ? 0 : g.count, ok ? "OK" : "FAIL", det);
    if (!rc) nl_ghost_free(&g);
    fflush(nl_log);
}
WRAP(ghost, post_ghost)

/* ---- install, sampling -------------------------------------------------------------------------------- */
static void reach(const PPPortInfo *p)
{
    static unsigned cnt;
    (void)p;
    if (g_installed && (++cnt & 0x3FF) == 0) drift_check();
    if (g_installed) return;
    g_installed = 1;
    g_real_load = pp_lookup_generated(RES_LOAD);
    if (!g_real_load) { fprintf(stderr, "capture: res_load not in the registry\n"); return; }
    {
        static PPPortInfo info;
        info = *g_real_load;
        info.fn = cap_res_load;
        info.origin = 'h';
        pp_hand_add(&info);
    }
    INSTALL(lang, 0x800A4E58u);
    INSTALL(lookup, 0x80096B5Cu);
    INSTALL(route, 0x800BAAA0u);
    INSTALL(road, 0x800AB638u);
    INSTALL(audio, 0x800A5D34u);
    INSTALL(profile, 0x800CCEFCu);
    INSTALL(ghost, 0x800CBE08u);
}

__attribute__((constructor)) static void cap_init(void)
{
    const char *lp = getenv("NL_LOG");
    nl_log = lp ? fopen(lp, "w") : stderr;
    if (!nl_log) nl_log = stderr;
    pp_port_reach_hook = reach;
    nl_session = getenv("NL_SESSION") ? getenv("NL_SESSION") : "run";
}
