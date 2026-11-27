/* game/unlocks/test/oracle.c — ROM differential oracle for game/unlocks.
 *
 * REF  = the ROM's own machine code (main segment + ovl1, resident in the
 *        car-select RDRAM image fixtures/base_carselect.gcfx.gz) executed by
 *        the mipsi R4300 interpreter (copied from game/physics/test).
 * CAND = the decompiled C on the core RDRAM mirror.
 * Both start from the same 8 MB state. PASS iff, for every case, the whole
 * 8 MB RDRAM is byte-identical afterwards, return values match, and the
 * sequence of calls into other subsystems (sound / UI / screen state: hooked
 * on the ROM side, unl_call seam on the C side) is identical.
 * Every listed ROM branch target must be executed at least once (coverage).
 *
 * usage: oracle <fixtures-dir>
 */
#include "unlocks.h"
#include "mipsi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

#define RAM 0x800000u
static u8 *g_base;           /* pristine image */
static int g_fail, g_cases;

/* ---- RNG ---- */
static u64 g_rng = 0x2049C0DEull;
static u32 rnd(void) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 7; g_rng ^= g_rng << 17; return (u32)(g_rng >> 11); }
static u32 rn(u32 n) { return n ? rnd() % n : 0; }

/* ---- fixture ---- */
static int load_gcfx_gz(const char *path)
{
    gzFile f = gzopen(path, "rb");
    if (!f) return -1;
    u8 hdr[12];
    if (gzread(f, hdr, 12) != 12 || memcmp(hdr, "GCFX", 4)) { gzclose(f); return -1; }
    u32 n = gc_be32(hdr + 8);
    for (u32 i = 0; i < n; i++) {
        u8 h[8];
        if (gzread(f, h, 8) != 8) { gzclose(f); return -1; }
        u32 a = gc_be32(h), len = gc_be32(h + 4);
        if (gzread(f, gc_ptr(a, len), len) != (int)len) { gzclose(f); return -1; }
    }
    gzclose(f);
    return (int)n;
}

/* ---- callee recording ---- */
typedef struct { u32 fn, a0, a1, a2, a3; } Call;
static Call g_lr[256], g_lc[256];
static int g_nr, g_nc;
static u32 ret_for(u32 fn) { return fn == 0x800B37E8u ? 0x80ABCDE0u : 0; }
/* number of argument registers the ROM caller actually sets per callee
 * (the rest hold leftovers and are not part of the contract) */
static int nargs(u32 fn)
{
    switch (fn) {
    case 0x80092360u: case 0x800B37E8u: return 4;
    case 0x800B358Cu: case 0x800B5570u: return 1;
    default: return 0;
    }
}
static Call mk(u32 fn, u32 a0, u32 a1, u32 a2, u32 a3)
{
    int n = nargs(fn);
    return (Call){ fn, n > 0 ? a0 : 0, n > 1 ? a1 : 0, n > 2 ? a2 : 0, n > 3 ? a3 : 0 };
}
static int hook_callee(MipsCpu *c, uint32_t addr, void *u)
{
    (void)u;
    if (g_nr < 256) g_lr[g_nr++] = mk(addr, (u32)c->r[4], (u32)c->r[5], (u32)c->r[6], (u32)c->r[7]);
    c->r[2] = (uint64_t)(int64_t)(int32_t)ret_for(addr);
    return 1;
}
static u32 c_callee(u32 fn, u32 a0, u32 a1, u32 a2, u32 a3)
{
    if (g_nc < 256) g_lc[g_nc++] = mk(fn, a0, a1, a2, a3);
    return ret_for(fn);
}
static const u32 k_callees[] = { 0x800B8374u, 0x800B37E8u, 0x80092360u, 0x800B5F88u,
                                 0x800B358Cu, 0x800B557Cu, 0x800B5570u };

/* ---- coverage ---- */
typedef struct { u32 pc; const char *what; long hits; } Cov;
static Cov g_cov[] = {
    /* unl_recompute 0x800F2A28 */
    {0x800F2A64, "rc cars cheat"}, {0x800F2B40, "rc cars profile"}, {0x800F2C30, "rc car6"},
    {0x800F2C60, "rc car7"}, {0x800F2C7C, "rc car8"}, {0x800F2C98, "rc car9"},
    {0x800F2CB4, "rc car10"}, {0x800F2CD0, "rc car11"}, {0x800F2D04, "rc car12"},
    {0x800F2D98, "rc parts cheat"}, {0x800F2EFC, "rc parts miles"},
    {0x800F308C, "rc tracks cheat"}, {0x800F3118, "rc tracks off"}, {0x800F31B4, "rc tracks profile"},
    {0x800F32A0, "rc circ cheat"}, {0x800F3300, "rc circ cheat no-exp quirk"},
    {0x800F3360, "rc circ profile"}, {0x800F33BC, "rc circ1"}, {0x800F33D8, "rc circ no-exp"},
    {0x800F3408, "rc circ3 no-exp"}, {0x800F3414, "rc circ exp"}, {0x800F3440, "rc circ2"},
    {0x800F3458, "rc circ3 check"}, {0x800F3484, "rc circ3 via session"},
    /* code step 0x8038F648 */
    {0x8038F660, "cs null"}, {0x8038F694, "cs timeout"}, {0x8038F6C4, "cs wrong press"},
    {0x8038F6E8, "cs held+press ok"}, {0x8038F6F0, "cs advance"}, {0x8038F720, "cs complete"},
    /* cheats screen 0x8039C910 */
    {0x8039C928, "scr init"}, {0x8039CA08, "scr init fog>=9"}, {0x8039CA18, "scr init fog<0"},
    {0x8039CAC0, "scr start/b"}, {0x8039CB1C, "scr up"}, {0x8039CB48, "scr up wrap"},
    {0x8039CB54, "scr down"}, {0x8039CB80, "scr down wrap"}, {0x8039CBD8, "scr l/r"},
    {0x8039CC00, "scr l/r revealed"},
    {0x8039CC48, "case0"}, {0x8039CC68, "case1"}, {0x8039CC88, "case2"}, {0x8039CCA8, "case3"},
    {0x8039CCB8, "case4"}, {0x8039CCD8, "case5"}, {0x8039CCF8, "case6"}, {0x8039CD18, "case7"},
    {0x8039CD38, "case8"}, {0x8039CD58, "case9"}, {0x8039CD78, "case10"}, {0x8039CDAC, "case11"},
    {0x8039CDD0, "case11 wrap hi"}, {0x8039CDE4, "case11 wrap lo"},
    {0x8039CDF4, "case12"}, {0x8039CE3C, "case13"}, {0x8039CE4C, "case14"}, {0x8039CE5C, "case15"},
    {0x8039CE6C, "case16"}, {0x8039CE7C, "case17"}, {0x8039CE9C, "case18"}, {0x8039CEC0, "case18 wrap hi"},
    {0x8039CEE4, "case19"}, {0x8039CF04, "case20"}, {0x8039CF20, "case20 fog>=19"}, {0x8039CF14, "case20 fog<19"},
    {0x8039CF40, "case20 wrap hi"}, {0x8039CF54, "case20 wrap lo"}, {0x8039CF64, "case20 store+18"},
    {0x8039CF80, "scr code step"}, {0x8039CFB0, "scr abort exit"}, {0x8039D000, "scr exit"},
    /* circuit progress 0x8039B120 */
    {0x8039B150, "cp first"}, {0x8039B184, "cp circ1"}, {0x8039B1CC, "cp circ2"},
    {0x8039B1E8, "cp circ3"}, {0x8039B208, "cp clear"},
    /* name backdoor block */
    {0x800CCFE4, "name match"},
    /* diff block */
    {0x800F6294, "diff cars"}, {0x800F63B4, "diff store"}, {0x800F63CC, "diff any"},
};
#define NCOV ((int)(sizeof g_cov / sizeof g_cov[0]))
static int hook_cov(MipsCpu *c, uint32_t addr, void *u) { (void)c; (void)addr; ((Cov *)u)->hits++; return 0; }
static int hook_stop(MipsCpu *c, uint32_t addr, void *u) { (void)c; (void)addr; (void)u; return 2; }

/* ---- case machinery ---- */
static void begin(void) { g_nr = g_nc = 0; mipsi_wlo = 0xFFFFFFFFu; mipsi_whi = 0; }
static void sync_to_rom(void) { memcpy(mipsi_mem, gc_rdram, RAM); }

static int compare(const char *name, int rom_ok, s64 vr, s64 vc)
{
    g_cases++;
    int bad = 0;
    if (!rom_ok) bad = 1;
    else if (vr != vc) bad = 2;
    else if (g_nr != g_nc || memcmp(g_lr, g_lc, sizeof(Call) * (size_t)g_nr)) bad = 3;
    else if (memcmp(mipsi_mem, gc_rdram, RAM)) bad = 4;
    if (bad) {
        if (g_fail < 12) {
            fprintf(stderr, "MISMATCH %s (kind %d) ret rom=%lld c=%lld calls %d/%d\n", name, bad,
                     vr, vc, g_nr, g_nc);
            if (bad == 4)
                for (u32 i = 0, shown = 0; i < RAM && shown < 8; i++)
                    if (mipsi_mem[i] != gc_rdram[i]) {
                        fprintf(stderr, "   0x%08X rom %02X c %02X\n", 0x80000000u + i, mipsi_mem[i], gc_rdram[i]);
                        shown++;
                    }
        }
        g_fail++;
    }
    return bad == 0;
}

/* run whole ROM function fn(a0,a1); returns v0 or sets *ok=0 */
static s64 rom_fn(u32 fn, u32 a0, u32 a1, int *ok)
{
    MipsCpu c;
    mipsi_init(&c);
    c.r[4] = (uint64_t)(int64_t)(int32_t)a0;
    c.r[5] = (uint64_t)(int64_t)(int32_t)a1;
    int r = mipsi_call(&c, fn, 2000000);
    *ok = r == 0;
    if (!*ok) fprintf(stderr, "rom fault: %s\n", c.fault_msg);
    return (s32)c.r[2];
}

static void reset_base(void) { memcpy(gc_rdram, g_base, RAM); }

/* ---- profile / slot setup ---- */
#define FAKE 0x807FF000u
static void setup_players(s32 n, int allow_missing)
{
    gc_w16(UNL_NPLAYERS, (u16)n);
    for (s32 p = 0; p < 4; p++) {
        u32 x = FAKE + (u32)p * 0x40u, y = x + 0x10u, z = x + 0x38u;
        u32 prof = 0x8013A028u + (u32)p * 0x810u;
        gc_w32(UNL_SLOT_BASE + (u32)p * UNL_SLOT_STRIDE + UNL_SLOT_HANDLE, x);
        gc_w32(x, y);
        int missing = allow_missing && rn(6) == 0;
        gc_w32(y + 0x2C, missing ? 0 : z);
        gc_w32(z, prof);
    }
}
static u32 pick_threshold(const u32 *t, int n, u32 scale)
{
    u32 b = t[rn((u32)n)] * scale;
    switch (rn(4)) { case 0: return b; case 1: return b - 1 - rn(3); case 2: return b + rn(50); default: return rn(t[n - 1] * scale * 2); }
}
static void random_profile(u32 r)
{
    static const u32 miles[] = { 100, 150, 200, 250, 300, 400, 500, 600, 700, 800, 1200, 1600, 2000 };
    static const u32 stunt[] = { 100000, 250000, 500000, 1000000 };
    static const u32 battle[] = { 100, 250, 500, 1000 };
    /* coin bytes: mostly full or empty so the 24/36/48 thresholds are reachable */
    int mode = (int)rn(4);
    for (u32 t = 0; t < 6; t++) {
        u32 lo = mode == 0 ? 0xFF : mode == 1 ? 0 : rnd() & 0xFF;
        u32 hi = mode == 0 ? 0xFF : mode == 1 ? (rn(2) ? 0xFF : 0) : rnd() & 0xFF;
        if (mode == 3 && t >= 3) { lo = 0xFF; hi = rn(2) ? 0xFF : 0x0F; }
        gc_w16(r + UNL_PR_RACE_COINS + t * 0x60u, (u16)(hi << 8 | lo));
    }
    int smode = (int)rn(4);
    for (u32 t = 0; t < 4; t++) {
        u32 lo = smode == 0 ? 0xFF : smode == 1 ? 0 : rnd() & 0xFF;
        u32 hi = smode == 0 ? 0xFF : smode == 1 ? (t < 2 ? 0xFF : 0) : (smode == 2 ? (t < 3 ? 0xFF : 0) : rnd() & 0xFF);
        gc_w16(r + UNL_PR_STUNT_COINS + t * 0x40u, (u16)(hi << 8 | lo));
    }
    u32 m = pick_threshold(miles, 13, 10);
    for (u32 k = 0; k < 12; k++) {
        u32 part = k == 11 ? m : rn(m / 12 + 1);
        m -= k == 11 ? 0 : part;
        gc_w32(r + UNL_PR_RACE_MILES + k * 0x60u, k == 11 ? m : part);
    }
    if (rn(20) == 0) gc_w32(r + UNL_PR_RACE_MILES, 0x80000000u + rnd()); /* negative sums */
    u32 s = pick_threshold(stunt, 4, 1);
    gc_w32(r + 0x518, s / 2); gc_w32(r + 0x558, s / 4); gc_w32(r + 0x598, s / 8); gc_w32(r + 0x5D8, s - s / 2 - s / 4 - s / 8);
    u32 b = pick_threshold(battle, 4, 1);
    for (u32 k = 0; k < 8; k++) gc_w16(r + UNL_PR_BATTLE_POINTS + k * 0xCu, (u16)(k == 7 ? b - 7 * (b / 8) : b / 8));
    for (u32 o = 0x68A; o < 0x6C8; o += 2) gc_w16(r + o, 0);
    for (int c = 0; c < 3; c++)
        if (rn(2)) gc_w16(r + 0x68Au + (u32)c * 0x1Cu + 2u * rn(3), (u16)(1 + rn(3)));
}

/* ======================================================================== */
static void t_bitcount(void)
{
    for (int i = 0; i < 400; i++) {
        reset_base(); sync_to_rom(); begin();
        u32 v = rnd() ^ (rnd() << 16), n = i < 40 ? (u32)i : rnd() & 0x1FF;
        int ok; s64 r = rom_fn(0x800B78A4u, v, n, &ok);
        compare("bitcount", ok, r, unl_bitcount(v, n));
    }
}

static void t_recompute(void)
{
    for (int i = 0; i < 1500; i++) {
        reset_base();
        s32 n = (s32)(1 + rn(4));
        if (rn(40) == 0) n = 0;
        setup_players(n, 1);
        for (s32 p = 0; p < 4; p++) random_profile(0x8013A028u + (u32)p * 0x810u);
        gc_w16(UNL_CHEAT_ALLCARS, (u16)(rn(3) == 0 ? 1 : rn(4) == 0 ? 2 : 0));
        gc_w16(UNL_CHEAT_ALLTRACKS, (u16)(rn(3) == 0 ? 1 : 0));
        gc_w16(UNL_CHEAT_ALLPARTS, (u16)(rn(3) == 0 ? 1 : 0));
        gc_w8(UNL_EXPANSION, (u8)rn(2));
        for (int k = 0; k < 4; k++) gc_w8(UNL_CIRC_SESSION + (u32)k, rn(5) == 0);
        for (u32 k = 0; k < 0x1A8; k++) gc_w8(UNL_TRACKS + k, (u8)rn(2)); /* garbage in */
        sync_to_rom(); begin();
        int ok; rom_fn(0x800F2A28u, 0, 0, &ok);
        unl_recompute();
        compare("recompute", ok, 0, 0);
    }
}

static void t_queries(void)
{
    static const struct { u32 fn; int two; s32 (*c1)(s32); s32 (*c2)(s32, s32); u32 n; } q[] = {
        { 0x800F7564u, 0, pp_unl_any_circuit, 0, 4 }, { 0x800F7644u, 0, pp_unl_any_track, 0, 19 },
        { 0x800F75B0u, 1, 0, unl_frame_unlocked, 6 }, { 0x800F75D0u, 1, 0, unl_tire_unlocked, 5 },
        { 0x800F75ECu, 1, 0, unl_trans_unlocked, 8 }, { 0x800F7604u, 1, 0, unl_engine_unlocked, 9 },
        { 0x800F7620u, 1, 0, unl_car_unlocked, 13 },
    };
    for (int i = 0; i < 700; i++) {
        reset_base();
        gc_w16(UNL_NPLAYERS, (u16)(rn(6) - 1));
        for (u32 k = 0; k < 0x1A8; k++) gc_w8(UNL_TRACKS + k, rn(3) == 0 ? (u8)(rnd() | 1) : 0);
        sync_to_rom(); begin();
        int j = i % 7;
        s32 p = (s32)rn(4), it = (s32)rn(q[j].n);
        int ok;
        s64 r = q[j].two ? rom_fn(q[j].fn, (u32)p, (u32)it, &ok) : rom_fn(q[j].fn, (u32)it, 0, &ok);
        s64 c = q[j].two ? q[j].c2(p, it) : q[j].c1(it);
        compare("query", ok, r, c);
    }
}

/* code record helpers (records live in the ovl1 data of the fixture) */
static u32 rec_len(u32 rec) { return gc_r8(rec); }
static u32 rec_hold(u32 rec, u32 i) { return gc_r32(rec + 4 + i * 4); }
static u32 rec_press(u32 rec, u32 i) { return gc_r32(rec + 0x54 + i * 4); }

static void t_code_step(void)
{
    for (int i = 0; i < 3000; i++) {
        reset_base();
        u32 rec = rn(30) == 0 ? 0 : (rn(10) == 0 ? UNL_CODE_MAINMENU : UNL_CODE_TABLE + rn(21) * UNL_CODE_STRIDE);
        gc_w32(UNL_CODE_CUR, rec);
        u32 idx = rec ? rn(rec_len(rec)) : 0;
        gc_w32(UNL_CODE_IDX, idx);
        f32 now = (f32)rn(100000) / 64.0f;
        gc_wf32(UNL_TIMER_SEC, now);
        gc_wf32(UNL_CODE_DEADLINE, rn(4) == 0 ? now - 0.01f : rn(8) == 0 ? now : now + 0.5f);
        u32 e = 0, h = 0;
        if (rec) {
            u32 hd = rec_hold(rec, idx), pr = rec_press(rec, idx);
            e = pr; h = hd | pr;
            switch (rn(6)) {
            case 0: e |= 1u << rn(18); break;          /* stray press */
            case 1: h |= 1u << rn(18); break;          /* stray hold */
            case 2: h &= ~(1u << rn(18)); break;       /* missing hold */
            case 3: e = 0; break;                       /* waiting */
            default: break;                             /* exact */
            }
        } else { e = rnd(); h = rnd(); }
        gc_w32(UNL_IN_EDGE, e);
        gc_w32(UNL_IN_HELD, h);
        sync_to_rom(); begin();
        int ok; s64 r = rom_fn(0x8038F648u, 0, 0, &ok);
        compare("code_step", ok, r, unl_cheat_code_step());
    }
}

/* Frame-by-frame CHEATS screen sessions. Inputs per frame are generated from
 * the code records (enter the highlighted cheat's code, with mistakes),
 * navigation, toggles and exits. Each frame: ROM and C from the same state. */
static void cs_frame(const char *name)
{
    sync_to_rom(); begin();
    int ok; rom_fn(0x8039C910u, 0, 0, &ok);
    unl_cheats_screen();
    compare(name, ok, 0, 0);
}
static void set_in(u32 edge, u32 held, u32 updn)
{
    gc_w32(UNL_IN_EDGE, edge); gc_w32(UNL_IN_HELD, held); gc_w32(UNL_IN_UPDN, updn);
    gc_wf32(UNL_TIMER_SEC, gc_rf32(UNL_TIMER_SEC) + 1.0f / 60.0f);
}
static void t_cheats_screen(void)
{
    for (int s = 0; s < 200; s++) {
        reset_base();
        gc_w8(UNL_CS_INIT, 0);
        gc_w8(UNL_ABORT_FLAG, 0);
        for (u32 k = 0; k < 21; k++) gc_w8(UNL_CHEAT_REVEALED + k, rn(2) == 0);
        /* odd starting values for the stepped / special switches */
        gc_w8(0x801427A0u, (u8)(rn(3) == 0 ? rn(30) : (rn(2) ? 0xFF : 0)));
        gc_w8(0x80143F1Cu, (u8)(rn(5) - 1));
        gc_w8(0x8017A634u, (u8)rn(4));
        gc_w8(0x801613ABu, (u8)(rn(6) - 1));
        gc_w8(0x80142DB0u, (u8)rn(3));
        gc_wf32(UNL_TIMER_SEC, 100.0f + (f32)s);
        set_in(0, 0, 0);
        cs_frame("screen init");
        {   /* start each session on a random item (a state the screen reaches by navigation) */
            u32 sel0 = (u32)s % 21u;
            gc_w32(UNL_CS_SEL, sel0);
            gc_w32(UNL_CODE_CUR, UNL_CODE_TABLE + sel0 * UNL_CODE_STRIDE);
            gc_w32(UNL_CODE_IDX, 0);
        }
        for (int f = 0; f < 160; f++) {
            u32 sel = gc_r32(UNL_CS_SEL);
            u32 rec = UNL_CODE_TABLE + sel * UNL_CODE_STRIDE;
            u32 roll = rn(100);
            if (roll < 55 && !gc_rs8(UNL_CHEAT_REVEALED + sel)) {
                u32 idx = gc_r32(UNL_CODE_IDX);
                if (idx >= rec_len(rec)) idx = 0;
                u32 hd = rec_hold(rec, idx), pr = rec_press(rec, idx);
                if (rn(12) == 0) pr |= 1u << (7 + rn(11));     /* mistake */
                if (rn(25) == 0) gc_wf32(UNL_TIMER_SEC, gc_rf32(UNL_TIMER_SEC) + 1.5f); /* too slow */
                set_in(0, hd, 0); cs_frame("screen hold");
                set_in(pr, hd | pr, 0); cs_frame("screen press");
                set_in(0, 0, 0); cs_frame("screen release");
            } else if (roll < 75) {
                set_in(rn(2) ? UNL_B_DL : UNL_B_DR, 0, 0); cs_frame("screen lr");
            } else if (roll < 93) {
                set_in(0, 0, rn(2) ? UNL_B_DU : UNL_B_DD); cs_frame("screen updn");
            } else if (roll < 96) {
                set_in(rn(2) ? UNL_B_START : UNL_B_B, 0, 0); cs_frame("screen exit");
            } else if (roll < 98) {
                gc_w8(UNL_ABORT_FLAG, 1); set_in(0, 0, 0); cs_frame("screen abort");
                gc_w8(UNL_ABORT_FLAG, 0);
            } else {
                set_in(rnd() & 0x3FFFF, rnd() & 0x3FFFF, rnd() & 0xC00); cs_frame("screen noise");
            }
        }
    }
}

static void t_main_menu_tail(void)
{
    for (int i = 0; i < 800; i++) {
        reset_base();
        gc_w8(UNL_CHEAT_MENU_ON, rn(5) == 0);
        u32 rec = UNL_CODE_MAINMENU;
        gc_w32(UNL_CODE_CUR, rec);
        gc_w32(UNL_CODE_IDX, 0);
        gc_wf32(UNL_TIMER_SEC, 50.0f);
        u32 hd = rec_hold(rec, 0), pr = rec_press(rec, 0);
        u32 e = pr, h = hd | pr;
        if (rn(3) == 0) e |= 1u << rn(18);
        if (rn(3) == 0) h &= ~(1u << rn(18));
        gc_w32(UNL_IN_EDGE, e); gc_w32(UNL_IN_HELD, h);
        sync_to_rom(); begin();
        MipsCpu c; mipsi_init(&c);
        mipsi_set_hook(0x803909E0u, hook_stop, NULL);
        mipsi_set_hook(0x803909E4u, hook_stop, NULL);
        int r = mipsi_call(&c, 0x803909C0u, 100000);
        int ok = r == 0 || c.fault == 2;
        unl_main_menu_code_tail();
        compare("main_menu_tail", ok, 0, 0);
    }
}

static void t_circuit_progress(void)
{
    for (int i = 0; i < 600; i++) {
        reset_base();
        u32 rec = FAKE + 0x800u;
        gc_w32(0x803BAD90u, rec);
        gc_w8(rec + 4, (u8)(rn(3) == 0 ? 0 : rn(7)));
        gc_w8(rec + 8, (u8)(rn(5) - (rn(6) == 0)));
        gc_w8(rec + 9, (u8)rn(5));
        gc_w8(0x80154640u, (u8)rn(5));
        gc_w8(UNL_EXPANSION, (u8)rn(2));
        sync_to_rom(); begin();
        int ok; rom_fn(0x8039B120u, 0, 0, &ok);
        unl_circuit_progress();
        compare("circuit_progress", ok, 0, 0);
    }
}

static void t_name_cheat(void)
{
    static const char *names[] = { "000F1CC5 EJK", "000F1CC5 EJ", "000F1CC5 EJKL", "PLAYER 1", "ABC", "", "000F1CC5 EJk" };
    for (int i = 0; i < 70; i++) {
        reset_base();
        u32 y = FAKE + 0x400u;
        const char *nm = names[i % 7];
        for (u32 k = 0; k < 13; k++) gc_w8(y + 0x14 + k, k < strlen(nm) ? (u8)nm[k] : 0);
        gc_w8(UNL_CHEAT_MENU_ON, 0); gc_w16(UNL_CHEAT_ALLCARS, 0);
        sync_to_rom(); begin();
        MipsCpu c; mipsi_init(&c);
        u32 sp = (u32)c.r[29] - 0x100u;
        c.r[29] = (uint64_t)(int64_t)(int32_t)sp;
        gc_put_be32(mipsi_mem + (sp & 0x1FFFFFFFu) + 0x54, y);
        mipsi_set_hook(0x800CD01Cu, hook_stop, NULL);
        int r = mipsi_call(&c, 0x800CCFC8u, 100000);
        int ok = r == 0 || c.fault == 2;
        unl_name_cheat(y);
        compare("name_cheat", ok, 0, 0);
    }
}

static void t_snapshot_diff(void)
{
    for (int i = 0; i < 600; i++) {
        reset_base();
        s32 n = (s32)(1 + rn(4));
        gc_w16(UNL_NPLAYERS, (u16)n);
        for (u32 k = 0; k < 0x1A8; k++) gc_w8(UNL_TRACKS + k, (u8)rn(2));
        /* snapshot (ROM block 0x800F6040..0x800F60E8) */
        sync_to_rom(); begin();
        MipsCpu c; mipsi_init(&c);
        mipsi_set_hook(0x800F60E8u, hook_stop, NULL);
        int r = mipsi_call(&c, 0x800F6040u, 100000);
        unl_snapshot();
        compare("snapshot", r == 0 || c.fault == 2, 0, 0);
        /* perturb some categories, then the diff block 0x800F6234..0x800F63F0 */
        int nch = (int)rn(4);
        for (int k = 0; k < nch; k++) {
            static const u32 base[7] = { UNL_TRACKS, UNL_CARS, UNL_CIRCUITS, UNL_TRANS, UNL_ENGINES, UNL_TIRES, UNL_FRAMES };
            static const u32 len[7] = { 19, 13, 4, 8, 9, 5, 6 };
            int cat = (int)rn(7);
            u32 p = rn(4);
            u32 a = base[cat] + p * len[cat] + rn(len[cat]);
            gc_w8(a, (u8)(gc_r8(a) ^ 1));
        }
        sync_to_rom(); begin();
        mipsi_init(&c);
        u32 sp = (u32)c.r[29] - 0x100u;
        c.r[29] = (uint64_t)(int64_t)(int32_t)sp;
        gc_put_be32(mipsi_mem + (sp & 0x1FFFFFFFu) + 0x68, 0);
        mipsi_set_hook(0x800F63F0u, hook_stop, NULL);
        r = mipsi_call(&c, 0x800F6234u, 1000000);
        s64 vr = gc_be32(mipsi_mem + (sp & 0x1FFFFFFFu) + 0x68);
        s64 vc = unl_diff_new();
        compare("diff_new", r == 0 || c.fault == 2, vr, vc);
    }
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".";
    char path[1024];
    snprintf(path, sizeof path, "%s/base_carselect.gcfx.gz", dir);
    gc_rdram_init();
    gc_rdram_clear();
    if (load_gcfx_gz(path) < 0) { printf("FAIL unlocks_oracle: cannot load %s\n", path); return 1; }
    g_base = malloc(RAM);
    memcpy(g_base, gc_rdram, RAM);
    mipsi_mem = calloc(1, MIPSI_MEM_SIZE);
    for (size_t i = 0; i < sizeof k_callees / sizeof k_callees[0]; i++) mipsi_set_hook(k_callees[i], hook_callee, NULL);
    for (int i = 0; i < NCOV; i++) mipsi_set_hook(g_cov[i].pc, hook_cov, &g_cov[i]);
    unl_call = c_callee;

    struct { const char *name; void (*fn)(void); } suites[] = {
        { "bitcount 0x800B78A4", t_bitcount },
        { "recompute 0x800F2A28", t_recompute },
        { "queries 0x800F7564..0x800F7644", t_queries },
        { "code_step 0x8038F648", t_code_step },
        { "cheats_screen 0x8039C910", t_cheats_screen },
        { "main_menu_tail 0x803909C0", t_main_menu_tail },
        { "circuit_progress 0x8039B120", t_circuit_progress },
        { "name_cheat 0x800CCFC8", t_name_cheat },
        { "snapshot+diff 0x800F6040/0x800F6234", t_snapshot_diff },
    };
    int total_fail = 0;
    for (size_t s = 0; s < sizeof suites / sizeof suites[0]; s++) {
        g_fail = 0; g_cases = 0;
        suites[s].fn();
        printf("%s unlocks_oracle %-40s %d cases, %d mismatches\n", g_fail ? "FAIL" : "PASS", suites[s].name, g_cases, g_fail);
        total_fail += g_fail;
    }
    int miss = 0;
    for (int i = 0; i < NCOV; i++)
        if (!g_cov[i].hits) { printf("  uncovered ROM branch 0x%08X %s\n", g_cov[i].pc, g_cov[i].what); miss++; }
    printf("%s unlocks_oracle coverage: %d/%d listed ROM branch targets executed\n", miss ? "FAIL" : "PASS", NCOV - miss, NCOV);
    return total_fail || miss ? 1 : 0;
}
