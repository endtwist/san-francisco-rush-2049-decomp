/* gamecore/ported/shims/test_shims_prod.c — PRODUCTION smoke test of the host
 * shims (libgamecore_ported.a + core + physics helpers; NO mipsi, NO ROM
 * code) — docs/060.
 *   1. shim table: sorted, every generated entry carries its own address,
 *      dispatch reaches it through pp_call (registry miss -> shim);
 *   2. functional spot checks through pp_call (sprintf with the game's own
 *      format strings, queues, events, PI DMA bound to core);
 *   3. call chains on real fixture dumps, run natively the way the game will
 *      run them: a race frame's physics/world/HUD/AI path and a menu frame.
 *      Requirement: ZERO library stubs (every libc/libm/libultra callee is a
 *      shim) and zero stub hits outside the documented hardware set, except
 *      the listed game-code callees owned by wave 2 (reported by name).
 * Exactness of the shims is NOT asserted here (that is shim_oracle.c, ROM vs
 * shim); this proves the production library runs the chains. */
#include "pp_shims.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <zlib.h>

extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];

static int g_fail, g_checks;
#define CHECK(c, ...) do { g_checks++; if (!(c)) { g_fail++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static u8 *load_dump(const char *path)
{
    gzFile f = gzopen(path, "rb");
    if (!f) return NULL;
    u8 *m = malloc(GC_RDRAM_SIZE);
    int n = gzread(f, m, GC_RDRAM_SIZE);
    gzclose(f);
    if (n != (int)GC_RDRAM_SIZE) { free(m); return NULL; }
    if (!(m[0x400] == 0x3C && m[0x401] == 0x08)) gc_deswap_words(m, GC_RDRAM_SIZE);
    return m;
}

static void put_str(u32 a, const char *s) { do pp_st_u8(a++, (u8)*s); while (*s++); }
static int str_eq(u32 a, const char *s) { do { if (pp_ld_u8(a++) != (u8)*s) return 0; } while (*s++); return 1; }

/* game-code callees (not shims: game functions owned by wave 2 / other
 * workstreams) that the chosen chains are known to reach */
static const u32 k_game_callees[] = { 0x800C7578u, 0x800B4818u, 0x800A2504u };
static int is_game_callee(u32 a)
{
    for (size_t i = 0; i < sizeof k_game_callees / sizeof k_game_callees[0]; i++) if (k_game_callees[i] == a) return 1;
    return 0;
}

typedef struct { const char *name, *dump; int allow_game; } Chain;

static int run_chain(const Chain *c, const char *root)
{
    char path[1024];
    snprintf(path, sizeof path, c->dump[0] == '/' ? "%.0s%s" : "%s/%s", root, c->dump);
    u8 *d = load_dump(path);
    const PPPortInfo *p = pp_lookup_name(c->name);
    if (!d) { printf("SKIP chain %s: %s missing\n", c->name, path); return 0; }
    CHECK(p != NULL, "chain %s not in the registry", c->name);
    if (!p) { free(d); return 0; }
    memcpy(gc_rdram, d, GC_RDRAM_SIZE);
    pp_sp = PP_STACK_TOP;
    pp_shim_reset_counters();
    u32 before[256]; int nb = pp_shim_unported_list(before, 256);
    long pc0 = pp_port_calls;
    jmp_buf jb; int fault = 0;
    pp_fault_jmp = &jb;
    if (setjmp(jb) == 0) p->fn(NULL); else fault = 1;
    pp_fault_jmp = NULL;
    long changed = 0;
    for (u32 k = 0; k < GC_RDRAM_SIZE; k++) changed += gc_rdram[k] != d[k];
    u32 after[256]; int na = pp_shim_unported_list(after, 256);
    int lib_stubs = 0, game_stubs = 0;
    char names[300] = "";
    for (int i = nb; i < na && i < 256; i++) {
        char b[24];
        snprintf(b, sizeof b, " 0x%08X", after[i]);
        if (strlen(names) + strlen(b) < sizeof names) strcat(names, b);
        if (is_game_callee(after[i])) game_stubs++;
        else if (after[i] < 0x80086A50u) lib_stubs++;      /* static image = library */
        else game_stubs += 1000;                            /* undocumented game callee */
    }
    printf("chain %-24s @%-18s %5ld port calls, %4ld shim calls (%ld hardware), %4ld loud-stub calls%s%s | RDRAM changed %ld B%s%s\n",
           c->name, strrchr(path, '/') + 1, pp_port_calls - pc0, pp_shim_calls, pp_shim_hw_calls,
           pp_shim_unported_calls, names[0] ? " ->" : "", names, changed,
           fault ? " | FAULT: " : "", fault ? pp_fault_msg : "");
    CHECK(!fault, "chain %s faulted: %s", c->name, pp_fault_msg);
    CHECK(lib_stubs == 0, "chain %s hit %d library stub(s)", c->name, lib_stubs);
    CHECK(c->allow_game ? game_stubs < 1000 : game_stubs == 0, "chain %s hit undocumented stub(s):%s", c->name, names);
    CHECK(changed > 0, "chain %s changed no RDRAM (vacuous)", c->name);
    free(d);
    return 1;
}

int main(void)
{
    /* repo root: $GC_REPO_ROOT, else derived from this file's path (the
     * Makefile compiles it by absolute path); not $ROOT, which make exports */
    static char rootbuf[1024];
    const char *root = getenv("GC_REPO_ROOT");
    if (!root) {
        snprintf(rootbuf, sizeof rootbuf, "%s", __FILE__);
        char *k = strstr(rootbuf, "/gamecore/ported/shims/");
        if (k) *k = 0; else snprintf(rootbuf, sizeof rootbuf, ".");
        root = rootbuf;
    }
    pp_rt_init();

    /* 1. table */
    CHECK(pp_shim_count > 0, "empty shim table");
    for (int i = 1; i < pp_shim_count; i++)
        CHECK(pp_shim_table[i - 1].addr < pp_shim_table[i].addr, "shim table not sorted at %d", i);
    for (int i = 0; i < pp_shim_count; i++) {
        const PPShim *s = &pp_shim_table[i];
        CHECK(s->info || s->vfn, "shim %s has no entry", s->name);
        if (s->info) CHECK(s->info->addr == s->addr, "shim %s: entry addr 0x%08X != 0x%08X", s->name, s->info->addr, s->addr);
        CHECK(pp_lookup(s->addr) == NULL, "shim %s 0x%08X shadows a registered port", s->name, s->addr);
    }

    /* 2. functional spot checks (fresh mirror + a dump for the static data the
     *    formatter reads: blanks/zeroes/"NaN"/hex digits at 0x8002D4D0..) */
    char rp[1024];
    snprintf(rp, sizeof rp, "%s/gamecore/battle/fixtures/race_t1.bin.gz", root);
    u8 *d = load_dump(rp);
    if (!d) printf("SKIP functional checks + chains: %s missing\n", rp);
    else {
        memcpy(gc_rdram, d, GC_RDRAM_SIZE);
        long sc = pp_shim_calls;
        const u32 B = 0x807F0000u, F = 0x807F0100u, S = 0x807F0200u;
        put_str(F, "PLAYER %d");
        u32 n = pp_call_i(0x80004990u, "iii", "sprintf", 3, pp_ai(B), pp_ai(F), pp_ai(3));
        CHECK(n == 8 && str_eq(B, "PLAYER 3"), "sprintf PLAYER %%d -> %u", n);
        put_str(F, "%d:%02d.%03d");
        pp_call_i(0x80004990u, "iiiii", "sprintf", 5, pp_ai(B), pp_ai(F), pp_ai(1), pp_ai(7), pp_ai(42));
        CHECK(str_eq(B, "1:07.042"), "sprintf lap time");
        put_str(F, "%s%s"); put_str(S, "CAR"); put_str(S + 0x20, "-07");
        pp_call_i(0x80004990u, "iiii", "sprintf", 4, pp_ai(B), pp_ai(F), pp_ai(S), pp_ai(S + 0x20));
        CHECK(str_eq(B, "CAR-07"), "sprintf %%s%%s");
        CHECK(pp_call_i(0x80007C40u, "i", "strlen", 1, pp_ai(B)) == 6, "strlen");
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(B), pp_ai(0xAB), pp_ai(5));
        CHECK(pp_ld_u32(B) == 0xABABABABu && pp_ld_u8(B + 4) == 0xAB && pp_ld_u8(B + 5) == '7', "memset");
        f32 s = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(0.5f));
        CHECK(s > 0.4794f && s < 0.4795f, "sinf(0.5) = %g", (double)s);
        f32 q = pp_call_f(0x8000E3C0u, "f", "sqrtf", 1, pp_af(2.25f));
        CHECK(q == 1.5f, "sqrtf(2.25) = %g", (double)q);
        /* queues: send (0x800075E0) x2, jam (0x80007440), recv order = jam, send1, send2 */
        const u32 Q = 0x807F0400u, MB = 0x807F0440u, MSG = 0x807F0480u;
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(Q), pp_ai(MB), pp_ai(4));
        pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(Q), pp_ai(11), pp_ai(0));
        pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(Q), pp_ai(22), pp_ai(0));
        pp_call_i(0x80007440u, "iii", "osSendMesg", 3, pp_ai(Q), pp_ai(33), pp_ai(0));
        u32 got[3];
        for (int i = 0; i < 3; i++) {
            pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(Q), pp_ai(MSG), pp_ai(0));
            got[i] = pp_ld_u32(MSG);
        }
        CHECK(got[0] == 33 && got[1] == 11 && got[2] == 22, "queue order %u %u %u", got[0], got[1], got[2]);
        CHECK((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(Q), pp_ai(MSG), pp_ai(0)) == -1, "recv empty NOBLOCK");
        /* events: osSetEventMesg (0x80006E10) + host adapter post */
        pp_call_v(0x80006E10u, "iii", "osSetEventMesgAlt", 3, pp_ai(7), pp_ai(Q), pp_ai(0x77));
        CHECK(pp_shim_post_event(7) == 0, "post VI event");
        pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(Q), pp_ai(MSG), pp_ai(0));
        CHECK(pp_ld_u32(MSG) == 0x77, "event message delivered");
        /* PI DMA bound to core: map a host file at a fake ROM range */
        char tmp[256];
        snprintf(tmp, sizeof tmp, "%s/ppshim_pi_test.bin", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp");
        FILE *tf = fopen(tmp, "wb");
        for (int i = 0; i < 64; i++) fputc(i * 3, tf);
        fclose(tf);
        CHECK(gc_pi_map_file(0x00B00000u, 64, tmp, 0) == 0, "map PI file");
        u32 mgr = pp_ld_u32(PPS_osPiMgrState);
        if (!mgr) pp_st_u32(PPS_osPiMgrState, 1);
        const u32 IOM = 0x807F0500u, DST = 0x807F0600u;
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(Q), pp_ai(MB), pp_ai(4));
        s32 rr = (s32)pp_call_i(0x80008630u, "iiiiiii", "__osPiRawStartDma", 7, pp_ai(IOM), pp_ai(0), pp_ai(0),
                                pp_ai(0x00B00000u), pp_ai(DST), pp_ai(64), pp_ai(Q));
        CHECK(rr == 0 && pp_ld_u8(DST + 10) == 30 && pp_ld_u8(DST + 63) == (u8)189, "PI DMA bytes");
        pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(Q), pp_ai(MSG), pp_ai(0));
        CHECK(pp_ld_u32(MSG) == IOM && pp_ld_u16(IOM) == 0xB && pp_ld_u32(IOM + 0x10) == 64, "PI completion message");
        /* docs/073 sec. 6: a KSEG1 cartridge address (the MusyX sample
         * streamer's form) reads the same cartridge bytes: PI_CART_ADDR =
         * (0xB0000000 | dev) & 0x1FFFFFFF (ROM 0x8000DF08..DF24), ROM offset =
         * dev & 0x0FFFFFFF; the message keeps the caller's address */
        pp_zero(DST, 64);
        rr = (s32)pp_call_i(0x80008630u, "iiiiiii", "__osPiRawStartDma", 7, pp_ai(IOM), pp_ai(0), pp_ai(0),
                            pp_ai(0xB0B00010u), pp_ai(DST), pp_ai(16), pp_ai(Q));
        CHECK(rr == 0 && pp_ld_u8(DST) == 48 && pp_ld_u8(DST + 15) == 93, "PI DMA from cartridge address 0xB0B00010 = ROM 0x00B00010");
        CHECK(pp_ld_u32(IOM + 0xC) == 0xB0B00010u, "PI message keeps devAddr 0xB0B00010");
        pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(Q), pp_ai(MSG), pp_ai(0));
        CHECK(pp_ld_u32(MSG) == IOM, "PI completion message (0xB0xxxxxx)");
        gc_pi_unmap_all();
        remove(tmp);
        CHECK(pp_shim_calls - sc >= 15, "spot checks did not go through the shim table");
        free(d);

        /* 3. chains (native, production dispatch) */
        static const Chain chains[] = {
            { "race_init",     "gamecore/battle/fixtures/race_t1.bin.gz", 0 },
            { "physics_collision_test", "gamecore/battle/fixtures/race_t1.bin.gz", 0 },
            { "players_race_update",    "gamecore/battle/fixtures/race_t1.bin.gz", 0 },
            { "players_frame_update",   "gamecore/battle/fixtures/race_t1.bin.gz", 0 },
            { "hud_render",             "gamecore/battle/fixtures/race_t1.bin.gz", 0 },
            { "MP_TargetSpeed",         "gamecore/battle/fixtures/race_t1.bin.gz", 0 },
            { "player_cleanup_slots",   "gamecore/frontend/fixtures/car.bin.gz",   0 },
            { "menu_save_options",      "gamecore/frontend/fixtures/mainmenu.bin.gz", 1 },
        };
        for (size_t i = 0; i < sizeof chains / sizeof chains[0]; i++) run_chain(&chains[i], root);
    }

    u32 all[256];
    int nu = pp_shim_unported_list(all, 256);
    printf("loud-stub addresses hit in this run: %d (all must be documented game-code callees)\n", nu);
    printf("%s ported shims production smoke test: %d/%d checks (%d shims)\n",
           g_fail ? "FAIL" : "PASS", g_checks - g_fail, g_checks, pp_shim_count);
    return g_fail ? 1 : 0;
}
