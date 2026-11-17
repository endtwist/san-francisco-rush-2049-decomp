/* ============================================================================
 * dm_diff — validation of game/debugmenu against the ROM's own code.
 *
 * 1. Differential scenarios: the same emulator RDRAM dump is loaded twice;
 *    the ROM machine code runs in the vendored mipsi interpreter on one copy,
 *    the C port runs on the game/core mirror (gc_rdram) on the other.
 *    Every call to a function outside the ported set is intercepted on both
 *    sides and logged with the argument registers / stack slots the callee
 *    consumes (signature table below, from the call sites). PASS requires
 *    identical call logs, identical return values and identical 8 MB RDRAM.
 * 2. Emulator replays: the button script of a real mupen64plus run
 *    (fixtures/emu_run1_*) is replayed through the port from the dump taken in
 *    that run; selection / next-state / cheat-unlock must equal the
 *    emulator's per-frame trace.
 * 3. ROM checks: ovl1 code in every fixture equals ovl1 inflated from the ROM;
 *    the item table and build-stamp strings come from the ROM.
 *
 * usage: dm_diff FIXTURE_DIR ROM_PATH
 * ==========================================================================*/
#include "../debugmenu.h"
#include "mipsi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

static FeMem *orc;
static int npass, nfail;
static char fixdir[1024];

/* ---------------------------------------------------------------- calls */
typedef struct { u32 fn; int nint, nstack, nf; u32 ret; } Sig;
#define MSG_MODEL 0x80400000u   /* model return of the message-pool alloc */
static const Sig sigs[] = {
    { 0x8038FFD8, 0, 0, 0, 0 }, { 0x8038F79C, 0, 0, 0, 0 },
    { 0x800B5FC4, 0, 0, 0, 0 }, { 0x800B5F88, 0, 0, 0, 0 }, { 0x800B5F4C, 0, 0, 0, 0 },
    { 0x800C92DC, 0, 0, 2, 0 }, { 0x800C9194, 2, 0, 0, 0 },
    { 0x800B358C, 1, 0, 0, 0 }, { 0x800B557C, 0, 0, 0, 0 }, { 0x80090254, 1, 0, 0, 0 },
    { 0x800C87F4, 0, 0, 0, 0 }, { 0x800C878C, 0, 0, 0, 0 }, { 0x800EE7AC, 0, 0, 0, 0 },
    { 0x80007270, 3, 0, 0, 0 }, { 0x80091B00, 0, 0, 0, MSG_MODEL }, { 0x800075E0, 3, 0, 0, 0 },
    { 0x800B65B4, 0, 0, 1, 0 }, { 0x800B42F0, 1, 0, 0, 0 }, { 0x800B41C0, 1, 0, 0, 0 },
    { 0x800ED764, 1, 0, 0, 0 }, { 0x800B669C, 2, 0, 0, 0 }, { 0x800B74A0, 1, 0, 0, 0 },
    { 0x800BE078, 4, 3, 0, 0 }, { 0x800BE9E8, 4, 1, 0, 0 }, { 0x800B71D4, 3, 0, 0, 0 },
};
/* ported functions: the oracle executes the ROM code for these */
static const u32 internal_fns[] = { 0x8038F744, 0x800B5570, 0x8038F648 };

typedef struct { u32 fn; u32 a[8]; int na; u32 f[2]; int nf; } Call;
typedef struct { Call c[256]; int n; int bad; char why[160]; } Log;
static Log lo, lp;   /* oracle, port */

static const Sig* find_sig(u32 fn)
{
    for (size_t i = 0; i < sizeof sigs / sizeof sigs[0]; i++) if (sigs[i].fn == fn) return &sigs[i];
    return 0;
}
static void log_add(Log* L, const Call* c)
{
    if (L->n < 256) L->c[L->n++] = *c; else L->bad = 1;
}
static int orc_hook(u32 target, Cpu* c, void* ud)
{
    (void)ud;
    for (size_t i = 0; i < sizeof internal_fns / sizeof internal_fns[0]; i++)
        if (internal_fns[i] == target) return 0;
    const Sig* s = find_sig(target);
    if (!s) { lo.bad = 1; snprintf(lo.why, sizeof lo.why, "unmodelled callee 0x%08X", target); c->r[2] = 0; return 1; }
    Call k; memset(&k, 0, sizeof k); k.fn = target;
    for (int i = 0; i < s->nint; i++) k.a[k.na++] = c->r[4 + i];
    for (int i = 0; i < s->nstack; i++) k.a[k.na++] = fe_r32(c->r[29] + 0x10 + 4u * (u32)i);
    for (int i = 0; i < s->nf; i++) k.f[k.nf++] = c->f[12 + 2 * i];
    log_add(&lo, &k);
    c->r[2] = s->ret;
    return 1;
}
static u32 port_hook(u32 fn, const u32* a, int na, const f32* f, int nf)
{
    const Sig* s = find_sig(fn);
    if (!s) { lp.bad = 1; snprintf(lp.why, sizeof lp.why, "port called unmodelled 0x%08X", fn); return 0; }
    if (na != s->nint + s->nstack || nf != s->nf) {
        lp.bad = 1; snprintf(lp.why, sizeof lp.why, "port arg count for 0x%08X", fn);
    }
    Call k; memset(&k, 0, sizeof k); k.fn = fn;
    for (int i = 0; i < na && i < 8; i++) k.a[k.na++] = a[i];
    for (int i = 0; i < nf && i < 2; i++) k.f[k.nf++] = gc_bits_from_f32(f[i]);
    log_add(&lp, &k);
    return s->ret;
}

/* ------------------------------------------------------------ coverage */
typedef struct { u32 lo, hi; const char* name; u8 hit[2048]; } Cov;
static Cov cov[] = {
    { 0x8038F744, 0x8038F79C, "main_item_active 0x8038F744", {0} },
    { 0x8038F648, 0x8038F734, "cheat_seq_step 0x8038F648", {0} },
    { 0x80390418, 0x80390A28, "main_menu_handler 0x80390418", {0} },
    { 0x800C878C, 0x800C885C, "snd_cmd7/1 0x800C878C+0x800C87F4", {0} },
    { 0x803A6A28, 0x803A6B50, "midway_screen_draw 0x803A6A28", {0} },
    { 0x800B5570, 0x800B557C, "set_next_state 0x800B5570", {0} },
};
static void trace_pc(u32 pc)
{
    for (size_t i = 0; i < sizeof cov / sizeof cov[0]; i++)
        if (pc >= cov[i].lo && pc < cov[i].hi) cov[i].hit[(pc - cov[i].lo) >> 2] = 1;
}

/* ------------------------------------------------------------- memories */
static long load_both(const char* name)
{
    char p[1200]; snprintf(p, sizeof p, "%s/%s", fixdir, name);
    if (fe_mem_load_dump(orc, p) < 0) { fprintf(stderr, "cannot load %s\n", p); return -1; }
    fe_mem_select(orc);
    orc->sp = FE_STACK_TOP;
    memcpy(gc_rdram, orc->rdram, GC_RDRAM_SIZE);
    return 0;
}
static void P8(u32 a, u32 v)  { fe_mem_select(orc); fe_w8(a, v);  gc_w8(a, (u8)v); }
static void P32(u32 a, u32 v) { fe_mem_select(orc); fe_w32(a, v); gc_w32(a, v); }
static void PF(u32 a, f32 v)  { fe_mem_select(orc); fe_wf32(a, v); gc_wf32(a, v); }

static int calls_equal(char* why, size_t wn)
{
    if (lo.bad) { snprintf(why, wn, "oracle: %s", lo.why[0] ? lo.why : "log overflow"); return 0; }
    if (lp.bad) { snprintf(why, wn, "port: %s", lp.why[0] ? lp.why : "log overflow"); return 0; }
    int n = lo.n > lp.n ? lo.n : lp.n;
    for (int i = 0; i < n; i++) {
        if (i >= lo.n || i >= lp.n) { snprintf(why, wn, "call count %d (ROM) vs %d (port)", lo.n, lp.n); return 0; }
        const Call *x = &lo.c[i], *y = &lp.c[i];
        if (x->fn != y->fn || x->na != y->na || x->nf != y->nf ||
            memcmp(x->a, y->a, sizeof x->a) || memcmp(x->f, y->f, sizeof x->f)) {
            snprintf(why, wn, "call #%d: ROM 0x%08X(%08X,%08X,%08X,%08X) port 0x%08X(%08X,%08X,%08X,%08X)",
                     i, x->fn, x->a[0], x->a[1], x->a[2], x->a[3], y->fn, y->a[0], y->a[1], y->a[2], y->a[3]);
            return 0;
        }
    }
    return 1;
}
static int mem_equal(char* why, size_t wn)
{
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++)
        if (orc->rdram[i] != gc_rdram[i]) {
            snprintf(why, wn, "RDRAM differs at 0x%08X: ROM %02X port %02X", 0x80000000u + i, orc->rdram[i], gc_rdram[i]);
            return 0;
        }
    return 1;
}

/* Run fn once on both sides; returns 1 if identical. */
static int RUN(const char* name, u32 fn, u32 a0)
{
    lo.n = lp.n = 0; lo.bad = lp.bad = 0; lo.why[0] = lp.why[0] = 0;
    fe_mem_select(orc);
    Cpu c; memset(&c, 0, sizeof c);
    c.r[29] = FE_STACK_TOP; c.r[4] = a0;
    mipsi_trace = trace_pc;
    int rc = mipsi_call(&c, fn, orc_hook, 0, 2000000);
    mipsi_trace = 0;
    u32 rv_o = c.r[2], rv_p = 0; int has_rv = 0;
    switch (fn) {
    case 0x8038F744: rv_p = (u32)dm_main_item_active((s32)a0); has_rv = 1; break;
    case 0x8038F648: rv_p = (u32)dm_cheat_seq_step(); has_rv = 1; break;
    case 0x80390418: dm_main_menu_handler(); break;
    case 0x800C87F4: dm_snd_cmd1(); break;
    case 0x800C878C: dm_snd_cmd7(); break;
    case 0x803A6A28: rv_p = (u32)dm_midway_screen_draw(a0); has_rv = 1; break;
    default: fprintf(stderr, "no port for %08X\n", fn); exit(2);
    }
    char why[300] = "";
    int ok = rc == 0 && orc->bad_access == 0;
    if (!ok) snprintf(why, sizeof why, "oracle rc=%d bad_access=%u @%08X", rc, orc->bad_access, orc->last_bad);
    if (ok && has_rv && rv_o != rv_p) { ok = 0; snprintf(why, sizeof why, "return ROM %08X port %08X", rv_o, rv_p); }
    if (ok) ok = calls_equal(why, sizeof why);
    if (ok) ok = mem_equal(why, sizeof why);
    if (ok) { npass++; printf("  ok   %-44s calls=%d%s\n", name, lo.n, has_rv ? "" : ""); }
    else    { nfail++; printf("  FAIL %-44s %s\n", name, why); }
    orc->bad_access = 0;
    return ok;
}

/* ------------------------------------------------------------ scenarios */
static void scn_item_active(void)
{
    printf("[item_active 0x8038F744] mainmenu_rom.bin (ROM item table)\n");
    if (load_both("mainmenu_rom.bin")) return;
    char nm[80];
    /* ROM table must be 1 1 1 1 1 0 0 0 0 0 */
    static const u8 rom_tab[10] = { 1, 1, 1, 1, 1, 0, 0, 0, 0, 0 };
    int tab_ok = 1;
    for (int i = 0; i < 10; i++) if (gc_r8(DM_ITEM_TABLE + (u32)i) != rom_tab[i]) tab_ok = 0;
    if (tab_ok) { npass++; printf("  ok   item table @0x803B65E4 == 01x5 00x5 (ROM data)\n"); }
    else { nfail++; printf("  FAIL item table in dump != ROM expectation\n"); }
    for (int held = 0; held < 2; held++)
        for (int unl = 0; unl < 2; unl++) {
            P32(DM_ANY_CUR, held ? 0x100 : 0); P8(DM_CHEATS_UNLOCK, (u32)unl);
            for (int i = 0; i < 10; i++) {
                snprintf(nm, sizeof nm, "item %d L=%d unlock=%d", i, held, unl);
                RUN(nm, 0x8038F744, (u32)i);
            }
        }
    /* all items enabled in the table (what a patched ROM would see) */
    for (int i = 0; i < 10; i++) P8(DM_ITEM_TABLE + (u32)i, 1);
    P32(DM_ANY_CUR, 0x100 | 0x200); P8(DM_CHEATS_UNLOCK, 0xFF);
    for (int i = 0; i < 10; i++) { snprintf(nm, sizeof nm, "patched item %d L+R unlock=-1", i); RUN(nm, 0x8038F744, (u32)i); }
    P32(DM_ANY_CUR, 0xFFFFFEFF);
    RUN("patched item 7 all-but-L held", 0x8038F744, 7);
}

static void cheat_inputs(u32 held, u32 edge, f32 now)
{
    P32(DM_ANY_CUR, held); P32(DM_ANY_EDGE, edge); PF(DM_TIME_NOW, now);
}
/* arm sequence `idx` on both sides: the three words the ROM's 0x8038FF90 writes. That function is dead in the ROM
 * (the cheat menu inlines it); its standalone port was removed (docs/141) */
static void select_seq(s32 idx)
{
    P32(DM_CHEAT_SEQ, DM_CHEAT_SEQS + (u32)(idx * 0xA4)); PF(DM_CHEAT_DEADL, 0.0f); P32(DM_CHEAT_STEP, 0);
}
static void scn_cheat(void)
{
    printf("[cheat_seq 0x8038F648]\n");
    if (load_both("mainmenu_rom.bin")) return;
    select_seq(0);
    select_seq(21);
    select_seq(3);
    /* seq 3 = 5 steps: hold L+R, press CR, CL, CU, CD, Z */
    const u32 LR = DM_B_L | DM_B_R;
    cheat_inputs(0, 0, 10.0f);              RUN("seq3 idle", 0x8038F648, 0);
    cheat_inputs(LR, DM_B_CR, 10.0f);       RUN("seq3 step1", 0x8038F648, 0);
    cheat_inputs(LR, 0, 10.2f);             RUN("seq3 no press", 0x8038F648, 0);
    cheat_inputs(LR, DM_B_CL, 10.4f);       RUN("seq3 step2", 0x8038F648, 0);
    cheat_inputs(LR, DM_B_CU, 10.8f);       RUN("seq3 step3", 0x8038F648, 0);
    cheat_inputs(LR, DM_B_CD, 11.7f);       RUN("seq3 step4", 0x8038F648, 0);
    cheat_inputs(LR, DM_B_Z, 12.5f);        RUN("seq3 step5 -> complete (1)", 0x8038F648, 0);
    select_seq(3);
    cheat_inputs(LR, DM_B_CR, 20.0f);       RUN("seq3 restart step1", 0x8038F648, 0);
    cheat_inputs(LR, DM_B_CL, 21.0f);       RUN("seq3 step2 exactly at deadline (timeout)", 0x8038F648, 0);
    cheat_inputs(LR, DM_B_CR, 30.0f);       RUN("seq3 step1 again", 0x8038F648, 0);
    cheat_inputs(LR, DM_B_A, 30.1f);        RUN("seq3 foreign press resets", 0x8038F648, 0);
    cheat_inputs(LR | DM_B_Z, DM_B_CR, 31.0f); RUN("seq3 extra held button rejected", 0x8038F648, 0);
    cheat_inputs(DM_B_L, DM_B_CR, 31.1f);   RUN("seq3 missing held button rejected", 0x8038F648, 0);
    cheat_inputs(LR, DM_B_CR | DM_B_CL, 31.2f); RUN("seq3 extra edge resets", 0x8038F648, 0);
    select_seq(21);
    cheat_inputs(LR | DM_B_CU | DM_B_CR, DM_B_Z, 40.0f); RUN("main unlock L+R+CU+CR, Z -> 1", 0x8038F648, 0);
    P32(DM_CHEAT_SEQ, 0);                   RUN("no active sequence -> 0", 0x8038F648, 0);
}

static void menu_frame_inputs(u32 held, u32 edge) { P32(DM_ANY_CUR, held); P32(DM_ANY_EDGE, edge); }

static void scn_handler(void)
{
    printf("[main_menu_handler 0x80390418] mainmenu_rom.bin\n");
    char nm[96];
    if (load_both("mainmenu_rom.bin")) return;
    menu_frame_inputs(0, 0); RUN("idle frame", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_DD); RUN("DOWN 0->1", 0x80390418, 0);
    menu_frame_inputs(0, 0); RUN("idle after DOWN", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_DU); RUN("UP 1->0", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_DU); RUN("UP 0 -> wraps, skips 9..5 -> 4", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_DD); RUN("DOWN 4 -> skips 5..9 -> 0", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_DR); RUN("DR on PLAYERS (count+1)", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_DR); RUN("DR again (wrap to 1)", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_DL); RUN("DL on PLAYERS (count-1, wrap)", 0x80390418, 0);
    P8(DM_PADS + 0x10, 1); P8(DM_PADS + 0x20, 1);
    menu_frame_inputs(0, DM_B_DR); RUN("DR with 3 pads", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_DR); RUN("DR with 3 pads (2->3)", 0x80390418, 0);
    P8(DM_PADS + 0x20, 0);
    menu_frame_inputs(0, 0); RUN("pad removed: count clamps", 0x80390418, 0);
    P8(DM_PADS, 0); P8(DM_PADS + 0x10, 0);
    menu_frame_inputs(0, 0); RUN("no pads: count clamps to 1", 0x80390418, 0);
    P8(DM_PADS, 1);
    menu_frame_inputs(0, DM_B_DD); RUN("DOWN -> RECORDS", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_DR); RUN("DR off PLAYERS: no count change", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_DL); RUN("DL off PLAYERS", 0x80390418, 0);

    static const char* items[10] = { "PLAYERS", "RECORDS", "OPTIONS", "AUDIO", "VIDEO",
                                     "WEB SITE", "CHEATS", "DEBUG", "PATH EDITOR", "EXIT GAME" };
    for (int i = 0; i < 5; i++) {
        if (load_both("mainmenu_rom.bin")) return;
        P32(DM_MENU_SEL, (u32)i);
        menu_frame_inputs(0, DM_B_A);
        snprintf(nm, sizeof nm, "A on %s (ROM table)", items[i]); RUN(nm, 0x80390418, 0);
    }
    if (load_both("mainmenu_rom.bin")) return;
    P32(DM_MENU_SEL, 3); menu_frame_inputs(0, DM_B_START); RUN("START on AUDIO -> PLAYERS", 0x80390418, 0);
    if (load_both("mainmenu_rom.bin")) return;
    menu_frame_inputs(0, DM_B_B); RUN("B -> state 4", 0x80390418, 0);
    if (load_both("mainmenu_rom.bin")) return;
    P32(DM_MENU_SEL, 7); menu_frame_inputs(0, 0); RUN("sel on hidden DEBUG -> walks to next", 0x80390418, 0);
    if (load_both("mainmenu_rom.bin")) return;
    P8(0x80157244u, 1); RUN("forced exit flag 0x80157244", 0x80390418, 0);
    if (load_both("mainmenu_rom.bin")) return;
    P8(DM_MENU_READY, 0); RUN("setup not done -> 0x8038FFD8", 0x80390418, 0);
    if (load_both("mainmenu_rom.bin")) return;
    P32(DM_MENU_ACTION, 2); RUN("pending action 2", 0x80390418, 0);
    if (load_both("mainmenu_rom.bin")) return;
    P32(DM_MENU_ACTION, 3); RUN("pending action 3 (neither 1 nor 2)", 0x80390418, 0);
    if (load_both("mainmenu_rom.bin")) return;
    P32(DM_MENU_ACTION, 1); P32(DM_MENU_SEL, 12); P8(DM_ITEM_TABLE + 12, 1);
    RUN("action 1 with sel 12 (out of table)", 0x80390418, 0);
    if (load_both("mainmenu_rom.bin")) return;
    P32(DM_MENU_OBJ, 0); RUN("no extra UI object", 0x80390418, 0);
    /* entry latch paths */
    if (load_both("mainmenu_rom.bin")) return;
    P32(DM_GSTATE_LATCH, 0x10); RUN("latch == state -> latch 1, run", 0x80390418, 0);
    if (load_both("mainmenu_rom.bin")) return;
    P32(DM_GSTATE_LATCH, 0x40000); RUN("latch 0x40000 -> bounce 0x20", 0x80390418, 0);
    if (load_both("mainmenu_rom.bin")) return;
    P32(DM_GSTATE_LATCH, 0x20); P8(0x80146116u, 3); P8(0x80146114u, 7);
    RUN("latch 0x20 -> volume refresh + bounce", 0x80390418, 0);
    if (load_both("mainmenu_rom.bin")) return;
    P32(DM_GSTATE_LATCH, 0x20); P8(0x80146116u, 0x20);
    RUN("latch 0x20, 0x80146116>=0xD -> bounce only", 0x80390418, 0);
    /* cheat unlock via the handler (main sequence active in this dump) */
    if (load_both("mainmenu_rom.bin")) return;
    menu_frame_inputs(DM_B_L | DM_B_R | DM_B_CU | DM_B_CR, 0); RUN("hold L+R+CU+CR", 0x80390418, 0);
    menu_frame_inputs(DM_B_L | DM_B_R | DM_B_CU | DM_B_CR | DM_B_Z, DM_B_Z); RUN("press Z -> CHEATS unlocked", 0x80390418, 0);
    menu_frame_inputs(0, 0); RUN("unlocked: idle (detector skipped)", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_DU); RUN("UP 0 -> wraps to CHEATS (6)", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_A); RUN("A on CHEATS -> 0x08000000", 0x80390418, 0);

    printf("[main_menu_handler 0x80390418] mainmenu_patched_L.bin (table all 1, L held, cheats unlocked)\n");
    for (int i = 0; i < 10; i++) {
        if (load_both("mainmenu_patched_L.bin")) return;
        P32(DM_MENU_SEL, (u32)i);
        menu_frame_inputs(DM_B_L, DM_B_A);
        snprintf(nm, sizeof nm, "A on %s", items[i]); RUN(nm, 0x80390418, 0);
    }
    if (load_both("mainmenu_patched_L.bin")) return;
    P32(DM_MENU_SEL, 6); menu_frame_inputs(0, DM_B_DD); RUN("DOWN 6 without L skips DEBUG", 0x80390418, 0);
    menu_frame_inputs(0, DM_B_DU); RUN("UP 8 without L skips DEBUG", 0x80390418, 0);
    menu_frame_inputs(DM_B_L, DM_B_DD); RUN("DOWN with L -> DEBUG reachable", 0x80390418, 0);
    for (int k = 0; k < 4; k++) { menu_frame_inputs(DM_B_L, DM_B_DD); snprintf(nm, sizeof nm, "DOWN with L #%d", k); RUN(nm, 0x80390418, 0); }
}

static void scn_snd(void)
{
    printf("[sound command posts 0x800C87F4 / 0x800C878C]\n");
    if (load_both("mainmenu_rom.bin")) return;
    RUN("snd cmd 1", 0x800C87F4, 0);
    RUN("snd cmd 7", 0x800C878C, 0);
}

static void scn_midway(void)
{
    printf("[midway_screen_draw 0x803A6A28] midway_allC.bin (emulator: all C buttons held)\n");
    if (load_both("midway_allC.bin")) return;
    RUN("all C held (as captured) -> build stamp", 0x803A6A28, 0x803B4280);
    /* the build-stamp call must carry the ROM strings */
    int ok = 0;
    for (int i = 0; i < lp.n; i++) if (lp.c[i].fn == 0x800BE9E8) {
        char a[16] = "", b[16] = "", fmt[16] = "";
        for (int k = 0; k < 15; k++) { fmt[k] = (char)gc_r8(lp.c[i].a[2] + (u32)k); a[k] = (char)gc_r8(lp.c[i].a[3] + (u32)k); b[k] = (char)gc_r8(lp.c[i].a[4] + (u32)k); }
        ok = !strcmp(fmt, "Built %s %s") && !strcmp(a, "07-17-00") && !strcmp(b, "02:26:18");
        printf("  info build stamp call: \"%s\" \"%s\" \"%s\"\n", fmt, a, b);
    }
    if (ok) npass++; else nfail++;
    printf("  %s build stamp = Built 07-17-00 02:26:18 (matches emulator shot s21)\n", ok ? "ok  " : "FAIL");
    P32(DM_P1_CUR, 0);                         RUN("no buttons -> no stamp", 0x803A6A28, 0x803B4280);
    P32(DM_P1_CUR, 0x3C000 | DM_B_A);          RUN("all C + A -> no stamp (exact match)", 0x803A6A28, 0x803B4280);
    P32(DM_P1_CUR, 0x1C000);                   RUN("three C -> no stamp", 0x803A6A28, 0x803B4280);
    P32(DM_P1_CUR, 0x3C000); P8(0x80156994u, 0); RUN("no expansion-pak line", 0x803A6A28, 0x803B4280);
}

/* -------------------------------------------------- emulator replays */
typedef struct { unsigned f, state, next, latch, sel, w64a0, cur, edge; } TL;
static TL tl[4096]; static int ntl;
typedef struct { unsigned f; unsigned btn; } Ev;
static Ev ev[1024]; static int nev;

static u32 m64p_to_game(unsigned b)
{
    static const struct { unsigned m, g; } map[] = {
        { 0x0010, DM_B_START }, { 0x0080, DM_B_A }, { 0x0040, DM_B_B }, { 0x0020, DM_B_Z },
        { 0x2000, DM_B_L }, { 0x1000, DM_B_R }, { 0x0008, DM_B_DU }, { 0x0004, DM_B_DD },
        { 0x0002, DM_B_DL }, { 0x0001, DM_B_DR }, { 0x0800, DM_B_CU }, { 0x0400, DM_B_CD },
        { 0x0200, DM_B_CL }, { 0x0100, DM_B_CR } };
    u32 g = 0;
    for (size_t i = 0; i < sizeof map / sizeof map[0]; i++) if (b & map[i].m) g |= map[i].g;
    return g;
}
static int load_emu(const char* script, const char* trace)
{
    char p[1200]; char line[512];
    ntl = nev = 0;
    snprintf(p, sizeof p, "%s/%s", fixdir, trace);
    FILE* f = fopen(p, "r"); if (!f) return -1;
    while (fgets(line, sizeof line, f) && ntl < 4096) {
        TL t; unsigned tbl, uic;
        if (sscanf(line, "F %u %x %x %x %x %x %x %x %x %x", &t.f, &t.state, &t.next, &t.latch, &t.sel,
                   &t.w64a0, &t.cur, &t.edge, &tbl, &uic) == 10) tl[ntl++] = t;
    }
    fclose(f);
    snprintf(p, sizeof p, "%s/%s", fixdir, script);
    f = fopen(p, "r"); if (!f) return -1;
    while (fgets(line, sizeof line, f) && nev < 1024) {
        unsigned fr; char op[16], arg[64];
        if (sscanf(line, "%u %15s %63s", &fr, op, arg) == 3 && !strcmp(op, "btn")) {
            ev[nev].f = fr; ev[nev].btn = (unsigned)strtoul(arg, 0, 16); nev++;
        }
    }
    fclose(f);
    return 0;
}
static const TL* trace_at(unsigned frame)
{
    const TL* r = 0;
    for (int i = 0; i < ntl; i++) { if (tl[i].f <= frame) r = &tl[i]; else break; }
    return r;
}
/* Replay script button events in (from, to) through the port (and the ROM
 * oracle, as a cross-check) starting from `dump`, compare against the trace
 * just before each following event. */
static void replay(const char* dump, unsigned from, unsigned to, int check_unlock)
{
    if (load_both(dump)) return;
    unsigned prev = 0;
    for (int i = 0; i < nev; i++) if (ev[i].f <= from) prev = ev[i].btn;
    int checked = 0, bad = 0, ostop = 0;
    for (int i = 0; i < nev; i++) {
        if (ev[i].f <= from || ev[i].f >= to) continue;
        unsigned now = ev[i].btn;
        u32 held = m64p_to_game(now), edge = m64p_to_game(now & ~prev);
        prev = now;
        P32(DM_ANY_CUR, held); P32(DM_ANY_EDGE, edge);
        if (check_unlock) PF(DM_TIME_NOW, (f32)ev[i].f / 60.0f);
        char nm[96]; snprintf(nm, sizeof nm, "emu f%u btn %04X (ROM vs port)", ev[i].f, now);
        if (gc_r32(DM_GSTATE) == 0x10 && !ostop) RUN(nm, 0x80390418, 0);   /* state 0x10 handler only */
        /* let the state machine take the transition the way 0x800CA3B4 does
         * (next -> current), so later events see the same state as the emulator */
        u32 nx = gc_r32(DM_GSTATE_NEXT);
        if (nx != gc_r32(DM_GSTATE)) { P32(DM_GSTATE, nx); ostop = 1; }
        P32(DM_ANY_EDGE, 0);
        unsigned nextf = i + 1 < nev ? ev[i + 1].f : to;
        const TL* t = trace_at(nextf - 1);
        if (!t) continue;
        checked++;
        u32 sel = gc_r32(DM_MENU_SEL), st = gc_r32(DM_GSTATE_NEXT), un = gc_r8(DM_CHEATS_UNLOCK);
        int ok = sel == t->sel && st == t->next && (!check_unlock || un == ((t->w64a0 >> 16) & 0xFF));
        if (!ok) { bad++; printf("  FAIL emu f%u: port sel=%u next=%08X unlock=%u, emulator sel=%u next=%08X unlock=%u\n",
                                 ev[i].f, sel, st, un, t->sel, t->next, (t->w64a0 >> 16) & 0xFF); }
    }
    if (!bad && checked) { npass++; printf("  ok   %d events: port sel/next%s == emulator trace\n", checked, check_unlock ? "/unlock" : ""); }
    else if (!checked) { nfail++; printf("  FAIL no events replayed\n"); }
    else nfail++;
}
static void scn_emu(void)
{
    printf("[emulator replay] fixtures/emu_run1_script.txt + emu_run1_trace.log\n");
    if (load_emu("emu_run1_script.txt", "emu_run1_trace.log")) { printf("SKIP: emu fixtures missing\n"); return; }
    printf(" ROM ovl1 table, cheat code L+R+CU+CR,Z from the dump at frame 1150:\n");
    replay("mainmenu_rom.bin", 1150, 1260, 1);
    printf(" patched table + L held, from the dump at frame 1380 (WEB SITE, PATH EDITOR, EXIT GAME, DEBUG):\n");
    replay("mainmenu_patched_L.bin", 1380, 2300, 0);
}

/* ------------------------------------------------------------ ROM checks */
static void scn_rom(const char* rom_path)
{
    printf("[ROM provenance]\n");
    FILE* f = fopen(rom_path, "rb");
    if (!f) { printf("SKIP: ROM not found at %s\n", rom_path); return; }
    static u8 rom[0xC00000]; size_t n = fread(rom, 1, sizeof rom, f); fclose(f);
    if (n < 0xB5C534 + 0x40000) { printf("SKIP: short ROM\n"); return; }
    static u8 ov[0x40000];
    z_stream z; memset(&z, 0, sizeof z);
    inflateInit2(&z, -15);
    z.next_in = rom + 0xB5C534; z.avail_in = 0x40000; z.next_out = ov; z.avail_out = sizeof ov;
    int zr = inflate(&z, Z_FINISH); u32 olen = (u32)z.total_out; inflateEnd(&z);
    int ok = zr == Z_STREAM_END && olen == 194128;
    printf("  %s ovl1 = raw deflate @ROM 0xB5C534 -> %u bytes\n", ok ? "ok  " : "FAIL", olen);
    ok ? npass++ : nfail++;
    const char* dumps[] = { "mainmenu_rom.bin", "mainmenu_patched_L.bin", "midway_allC.bin" };
    for (int d = 0; d < 3; d++) {
        if (load_both(dumps[d])) continue;
        u32 code_end = 0x803B4278u - 0x8038A400u;   /* first runtime-written ovl1 byte */
        int same = !memcmp(gc_rdram + 0x38A400, ov, code_end);
        printf("  %s %s: ovl1 [0x8038A400,0x803B4278) == ROM-inflated ovl1\n", same ? "ok  " : "FAIL", dumps[d]);
        same ? npass++ : nfail++;
        if (d == 0) {
            int t = !memcmp(gc_rdram + 0x3B65E4, ov + (0x803B65E4u - 0x8038A400u), 10) &&
                    !memcmp(ov + (0x803B65E4u - 0x8038A400u), "\1\1\1\1\1\0\0\0\0\0", 10);
            printf("  %s item table 0x803B65E4 in ROM ovl1 = 01 01 01 01 01 00 00 00 00 00\n", t ? "ok  " : "FAIL");
            t ? npass++ : nfail++;
            int s = !memcmp(rom + 0x2F060, "07-17-00", 9) && !memcmp(rom + 0x2F06C, "02:26:18", 9) &&
                    gc_r32(DM_BUILD_DATE) == 0x8002E460u && gc_r32(DM_BUILD_TIME) == 0x8002E46Cu &&
                    !memcmp(gc_rdram + 0x2E460, rom + 0x2F060, 0x18);
            printf("  %s build strings: ROM 0x2F060 \"07-17-00\", 0x2F06C \"02:26:18\" (= RDRAM 0x8002E460)\n", s ? "ok  " : "FAIL");
            s ? npass++ : nfail++;
        }
    }
}

int main(int argc, char** argv)
{
    if (argc < 3) { fprintf(stderr, "usage: dm_diff FIXTURE_DIR ROM\n"); return 2; }
    snprintf(fixdir, sizeof fixdir, "%s", argv[1]);
    gc_rdram_init();
    orc = fe_mem_new();
    dm_call_hook = port_hook;
    scn_rom(argv[2]);
    scn_item_active();
    scn_cheat();
    scn_handler();
    scn_snd();
    scn_midway();
    scn_emu();
    printf("[ROM instruction coverage by the scenarios]\n");
    for (size_t i = 0; i < sizeof cov / sizeof cov[0]; i++) {
        int tot = (int)((cov[i].hi - cov[i].lo) >> 2), hit = 0;
        for (int k = 0; k < tot; k++) hit += cov[i].hit[k];
        printf("  %-36s %3d/%3d = %5.1f%%", cov[i].name, hit, tot, 100.0 * hit / tot);
        if (hit < tot && tot - hit <= 8) {
            printf("  not run:");
            for (int k = 0; k < tot; k++) if (!cov[i].hit[k]) printf(" %08X", cov[i].lo + 4u * (u32)k);
        }
        printf("\n");
    }
    printf("%s: debugmenu %d passed, %d failed\n", nfail ? "FAIL" : "PASS", npass, nfail);
    return nfail ? 1 : 0;
}
