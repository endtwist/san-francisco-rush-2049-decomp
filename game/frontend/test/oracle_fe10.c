/* game/frontend/test/oracle_fe10.c — ROM-vs-C differential oracle for lane
 * fe10's hand ports (SELECT TRACK / car select, references/front-end-screens.md). Driver copied from
 * game/boot/test/oracle_boot.c, Method and case format as the race lane's
 * game/race/test/oracle_hand.c (this file is that driver with the boot
 * target table): REF = the ROM function in mipsi on a real (optionally
 * perturbed) emulator state; CAND = the C hand port on the same state with
 * every callee run as ROM code in mipsi (pp_prefer_ports = 0); all 8 MB of
 * RDRAM + the return value compared; VALIDATED needs ROM writes (or a varying
 * return of a pure function); ROM branch-outcome coverage per function.
 *
 * Case lines:  NAME DUMP [poke=ADDR:SIZE:HEX,..] [args=HEX,..] [stub=ADDR[:V0],..] [spin=N]
 *   spin: the gfx-task count s16 0x8002EB70 (poked nonzero by the case) drops to 0 at its N-th
 *         read (REF: mipsi read observer) / at the first host spin-hook call (CAND:
 *         race_load_spin_hook, as game/race/test/oracle_load.c, references/race-rules.md): the ROM's busy-wait
 *         runs (both outcomes) instead of being excluded (HWONLY rule, : force the
 *         status where cheap; batch 12 integration).
 *   args: o32 words a0..a3 then stack words sp+16..; a word written f:HEX
 *         is a float argument (REF: f12 / f14 for the first two FP-class
 *         args, as o32 passes floats when the first argument is a float).
 *   port: ADDR,..: in CAND these callees run as their PRODUCTION C ports (the production registry's
 *         entry, the file runtime/ports.mk links; g_prod_ports below) instead of ROM code, so a caller's case
 *         also checks the interface the production dispatcher gives it (a return the port declares void is 0
 *         there: scene_node_create_for_views 0x800AB70C, references/race-rules.md).
 * Usage: oracle_boot CASEFILE [-f NAME,..] [-v] [-x] [-c covreport]
 */
#include "../tools/native/harness/n64_ser.h"
#include "runtime/pp_rt.h"
#include "runtime/test/mipsi.h"
#include <setjmp.h>
#include <zlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

/* the hand ports are not registered here: pp_prefer_ports = 0, every callee
 * is ROM code. Empty generated registry for pp_registry.c. */
const PPPortInfo *const pp_registry[] = { 0 };
const int pp_registry_count = 0;
/* port=ADDR,.. (see the header): the production ports a case can opt into; test_fe10.sh links each one's
 * production source (the file runtime/ports.mk lists) */
extern const PPPortInfo pp_info_scene_node_create_for_views, pp_info_sign_extend_call;
static const PPPortInfo *const g_prod_ports[] = { &pp_info_scene_node_create_for_views, &pp_info_sign_extend_call };
static const PPPortInfo *g_case_ports[8];
static int set_ports(const char *spec)
{
    int n = 0;
    memset(g_case_ports, 0, sizeof g_case_ports);
    if (!spec) return 0;
    char b[256]; snprintf(b, sizeof b, "%s", spec);
    for (char *q = strtok(b, ","); q && n < 7; q = strtok(NULL, ",")) {
        u32 a = (u32)strtoul(q, NULL, 16) | 0x80000000u, k;
        for (k = 0; k < sizeof g_prod_ports / sizeof g_prod_ports[0]; k++)
            if (g_prod_ports[k]->addr == a) { g_case_ports[n++] = g_prod_ports[k]; break; }
        if (k == sizeof g_prod_ports / sizeof g_prod_ports[0]) { fprintf(stderr, "oracle_fe10: port=%08X is not in g_prod_ports\n", a); exit(2); }
    }
    return n;
}
extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];

typedef struct {
    const char *name; u32 addr; u32 size; u32 (*run)(const u32 *a);
    const char *ipa;              /* callee IPA maps "ADDR=MAP;..." */
    int retcmp;                   /* compare v0 (1) or the f32 in f0 (2) */
    const char *argregs;          /* implicit interface of the target itself (front-end statics,
                                   * references/boot-and-threads.md): where REF gets args[i], comma list of
                                   * registers (s0, s1, s3, fp, a1, ...) or sp+N (the caller's
                                   * outgoing word at the callee's entry sp + N); NULL: o32 */
    /* stats */
    int pass, fail, invalid, writes; long changed;
    u32 ret0; int nret, rvary;    /* return-value evidence */
    u8 *cov;
    u8 *code;                     /* the ROM code bytes, copied from the first case's dump (coverage decode) */
} Target;

/* the fe10 hand ports under test (game/frontend/fe10_*.c) */
/* the native objects of the typed ports: the N64 words of a case become host pointers */
void *n64_ptr(u32 n64);
void *n64_map_host(u32 n64);
#include "fe10_targets.inc"
static f32 F(u32 w) { f32 f; memcpy(&f, &w, 4); return f; }
#define NT (int)(sizeof T / sizeof T[0])
static u8 *g_snap, *g_ref;
static int g_verbose, g_failfast;

/* -f takes a comma-separated list of target names */
static int selected(const char *only, const char *n)
{
    if (!only) return 1;
    size_t l = strlen(n);
    for (const char *q = only; (q = strstr(q, n)); q += l)
        if ((q == only || q[-1] == ',') && (q[l] == 0 || q[l] == ',')) return 1;
    return 0;
}

static Target *find(const char *n)
{
    for (int i = 0; i < NT; i++) if (!strcmp(T[i].name, n)) return &T[i];
    return NULL;
}

static void expand(const char *in, char *out, size_t n)
{
    const char *d = getenv("DUMPS");
    if (!d) d = "dumps";
    const char *p = strstr(in, "${DUMPS}");
    if (p) snprintf(out, n, "%.*s%s%s", (int)(p - in), in, d, p + 8);
    else snprintf(out, n, "%s", in);
}

static int apply_pokes(const char *spec)
{
    char buf[4096]; snprintf(buf, sizeof buf, "%s", spec);
    for (char *t = strtok(buf, ","); t; t = strtok(NULL, ",")) {
        unsigned a, s; unsigned long long v;
        if (sscanf(t, "%x:%u:%llx", &a, &s, &v) != 3) { fprintf(stderr, "bad poke %s\n", t); return -1; }
        u32 p = a & 0x1FFFFFFFu;
        for (unsigned b = 0; b < s; b++) mipsi_mem[p + b] = (u8)(v >> (8 * (s - 1 - b)));
    }
    return 0;
}

static u32 g_args[12]; static int g_nargs, g_isf[12];

/* stub=ADDR[:V0][,...]: the ROM callee at ADDR is replaced by the
 * same stub on BOTH sides (REF runs it in mipsi; CAND reaches it through
 * pp_call -> mipsi): it returns at once with v0 = V0. Used for callees that
 * mipsi cannot run (libultra message queues -> eret) so the function under
 * test is still compared; the callee itself is not under test. */
#define MAXSTUB 40
static u32 g_stub_v0[MAXSTUB], g_stub_addr[MAXSTUB]; static u32 g_stub_after[MAXSTUB], g_stub_v1[MAXSTUB], g_stub_calls[MAXSTUB]; static int g_nstub, g_stub_nargs[MAXSTUB], g_stub_f12[MAXSTUB], g_stub_f14[MAXSTUB], g_stub_noa0[MAXSTUB], g_stub_sregs[MAXSTUB];
/* every stubbed call is logged into RDRAM (0x807FC000.., count at
 * 0x807FBFFC; a page that is zero in every archived dump) on both sides:
 * callee, a0..a3, f12, the first two stack words. The 8 MB compare then
 * also compares the call sequence and arguments of the function under test
 * (its observable behaviour when its only effects are calls). */
#define CALLLOG 0x007FC000u
static void put32(u32 p, u32 v) { mipsi_mem[p] = (u8)(v >> 24); mipsi_mem[p + 1] = (u8)(v >> 16); mipsi_mem[p + 2] = (u8)(v >> 8); mipsi_mem[p + 3] = (u8)v; }
static u32 get32(u32 p) { return (u32)mipsi_mem[p] << 24 | (u32)mipsi_mem[p + 1] << 16 | (u32)mipsi_mem[p + 2] << 8 | mipsi_mem[p + 3]; }
static int stub_hook(MipsCpu *c, u32 addr, void *user)
{
    u32 n = get32(CALLLOG - 4);
    if (n < 0x1FF) {
        int k = (int)(intptr_t)user, na = g_stub_nargs[k];
        u32 e = CALLLOG + n * 32u, sp = (u32)c->r[29] & 0x1FFFFFFFu;
        put32(e, addr);
        for (int i = g_stub_noa0[k]; i < na && i < 4; i++) put32(e + 4 + 4 * (u32)i, (u32)c->r[4 + i]);
        if (g_stub_f12[k]) put32(e + 20, c->f[12]);
        for (int i = 4; i < na && i < 6; i++) put32(e + 24 + 4 * (u32)(i - 4), sp + 24 <= 0x840000u ? get32(sp + 16 + 4 * (u32)(i - 4)) : 0);
        if (g_stub_f14[k]) put32(e + 28, c->f[14]);   /* flag g: f14 (second float argument) in the last slot */
        put32(CALLLOG - 4, n + 1);
        /* front-end statics: their implicit interface in a
         * second entry, ADDR|1 then s0 (flag a), s1 (b), s3 (c), the caller's
         * outgoing word sp+0 (k); only the flagged ones (the others are
         * whatever the caller's registers held, not an argument) */
        int sr = g_stub_sregs[k];
        if (sr && n + 1 < 0x1FF) {
            u32 e2 = e + 32;
            put32(e2, addr | 1u);
            if (sr & 1) put32(e2 + 4, (u32)c->r[16]);
            if (sr & 2) put32(e2 + 8, (u32)c->r[17]);
            if (sr & 4) put32(e2 + 12, (u32)c->r[19]);
            if (sr & 8) put32(e2 + 16, sp + 4 <= 0x840000u ? get32(sp) : 0);
            if (sr & 16) put32(e2 + 20, sp + 8 <= 0x840000u ? get32(sp + 4) : 0);
            put32(CALLLOG - 4, n + 2);
        }
    }
    {   /* ~N=V1 (batch 15 final lane F, references/front-end-screens.md): the first N calls (per side) return V0, the later ones V1 */
        int k = (int)(intptr_t)user;
        u32 v = g_stub_v0[k];
        if (g_stub_after[k] && g_stub_calls[k]++ >= g_stub_after[k]) v = g_stub_v1[k];
        c->r[2] = (u64)(s64)(s32)v;
    }
    c->r[3] = 0;   /* v1 too: a stubbed 64-bit return (osGetTime) is V0:0 on both sides */
    return 1;
}
static void set_stubs(const char *spec)
{
    for (int i = 0; i < g_nstub; i++) mipsi_del_hook(g_stub_addr[i]);
    g_nstub = 0;
    if (!spec) return;
    char b[512]; snprintf(b, sizeof b, "%s", spec);
    for (char *q = strtok(b, ","); q && g_nstub < MAXSTUB; q = strtok(NULL, ",")) {
        /* ADDR:V0~N=V1[/..] (batch 15 final lane F, references/front-end-screens.md): after N calls on a side the stub returns V1 (a polled
         * status that changes while the caller waits, e.g. a resource becoming resident); the same on both sides */
        char *tl = strchr(q, '~');
        g_stub_after[g_nstub] = 0; g_stub_v1[g_nstub] = 0; g_stub_calls[g_nstub] = 0;
        if (tl) {
            unsigned na_, v1_;
            if (sscanf(tl + 1, "%u=%x", &na_, &v1_) == 2) { g_stub_after[g_nstub] = na_; g_stub_v1[g_nstub] = v1_; }
            char *sl_ = strchr(tl, '/');
            if (sl_) memmove(tl, sl_, strlen(sl_) + 1); else *tl = 0;
        }
        u32 a = (u32)strtoul(q, NULL, 16) | 0x80000000u;
        char *c = strchr(q, ':');
        if (c && strchr(q, '/') && strchr(q, '/') < c) c = NULL;
        g_stub_addr[g_nstub] = a; g_stub_v0[g_nstub] = c ? (u32)strtoul(c + 1, NULL, 16) : 0;
        /* ADDR[:V0][/N][f][g][x]: log N argument words (a0.., then sp+16, sp+20; x: from a1), f12 (f) and f14 (g) */
        char *sl = strchr(q, '/');
        g_stub_nargs[g_nstub] = sl ? (int)strtoul(sl + 1, NULL, 10) : 0;
        g_stub_f12[g_nstub] = sl && strchr(sl, 'f') != NULL;
        g_stub_f14[g_nstub] = sl && strchr(sl, 'g') != NULL;
        g_stub_noa0[g_nstub] = sl && strchr(sl, 'x') != NULL;   /* x: a0 is not an argument (float first): not logged */
        if (sl && strchr(sl, 'z')) g_stub_noa0[g_nstub] = 2;   /* z: neither a0 nor a1 is an argument (references/hud-and-minimap.md: 0x800A1F18) */
        /* a / b / c / k: also log s0 / s1 / s3 / the caller's word sp+0 (implicit interfaces) */
        g_stub_sregs[g_nstub] = !sl ? 0 : (strchr(sl, 'a') ? 1 : 0) | (strchr(sl, 'b') ? 2 : 0) | (strchr(sl, 'c') ? 4 : 0) | (strchr(sl, 'k') ? 8 : 0) | (strchr(sl, 'w') ? 16 : 0);   /* w: the caller's word sp+4 */
        mipsi_set_hook(a, stub_hook, (void *)(intptr_t)g_nstub);
        g_nstub++;
    }
}

/* spin=N (see the header) */
#define GFXCNT 0x0002EB70u
extern void (*race_load_spin_hook)(void);
static int g_spin_n, g_spin_reads, g_spin_calls;
static void spin_rd(uint32_t phys, int sz, int fp)
{
    (void)fp;
    if (phys <= GFXCNT + 1 && phys + (u32)sz > GFXCNT && ++g_spin_reads >= g_spin_n) { mipsi_mem[GFXCNT] = 0; mipsi_mem[GFXCNT + 1] = 0; }
}
static void spin_host(void)
{
    if (++g_spin_calls > 1000) pp_fault("spin: the gfx-task wait does not end after the count dropped to 0", 0x8002EB70u);
    mipsi_mem[GFXCNT] = 0; mipsi_mem[GFXCNT + 1] = 0;
}

static void case_run(Target *t, const char *dump, const char *pokes, int lineno)
{
    char path[1024]; expand(dump, path, sizeof path);
    memset(mipsi_mem, 0, PP_MEM_SIZE);
    if (strlen(path) > 3 && !strcmp(path + strlen(path) - 3, ".gz")) {
        /* gzip'd emulator dump (game/frontend/fixtures): unpack once next to the oracle binary */
        static char cache[1100];
        const char *b = strrchr(path, '/');
        snprintf(cache, sizeof cache, "%s/%s", getenv("BOOT_ORACLE_CACHE") ? getenv("BOOT_ORACLE_CACHE") : "/tmp", b ? b + 1 : path);
        cache[strlen(cache) - 3] = 0;
        FILE *cf = fopen(cache, "rb");
        if (!cf) {
            gzFile z = gzopen(path, "rb");
            if (z) {
                u8 *buf = malloc(GC_RDRAM_SIZE);
                int got = gzread(z, buf, GC_RDRAM_SIZE);
                gzclose(z);
                FILE *o = fopen(cache, "wb");
                if (o && got == (int)GC_RDRAM_SIZE) fwrite(buf, 1, GC_RDRAM_SIZE, o);
                if (o) fclose(o);
                free(buf);
            }
        } else fclose(cf);
        snprintf(path, sizeof path, "%s", cache);
    }
    if (gc_rdram_load_dump(path) != (long)GC_RDRAM_SIZE) { printf("SKIP %s line %d: %s missing\n", t->name, lineno, path); return; }
    if (pokes && apply_pokes(pokes)) return;
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);
    if (!t->code) { t->code = malloc(t->size); memcpy(t->code, g_snap + (t->addr & 0x1FFFFFFFu), t->size); }

    /* REF */
    MipsCpu c; mipsi_init(&c);
    u32 sp = PP_STACK_TOP - 0x800;
    c.r[29] = (u64)(s64)(s32)sp;
    for (int i = 0; i < g_nargs; i++) {
        if (i == 0 && g_isf[0]) c.f[12] = g_args[0];
        else if (i == 1 && g_isf[0] && g_isf[1]) c.f[14] = g_args[1];
        if (i < 4) c.r[4 + i] = (u64)(s64)(s32)g_args[i];
        else { u32 o = (sp & 0x1FFFFFFFu) + 16 + 4 * (u32)(i - 4);
               mipsi_mem[o] = (u8)(g_args[i] >> 24); mipsi_mem[o + 1] = (u8)(g_args[i] >> 16);
               mipsi_mem[o + 2] = (u8)(g_args[i] >> 8); mipsi_mem[o + 3] = (u8)g_args[i]; }
    }
    if (t->argregs) {
        static const char *RN[32] = { "zero","at","v0","v1","a0","a1","a2","a3","t0","t1","t2","t3","t4","t5","t6","t7",
                                      "s0","s1","s2","s3","s4","s5","s6","s7","t8","t9","k0","k1","gp","sp","fp","ra" };
        for (int r = 4; r < 8; r++) c.r[r] = 0;
        char m[200]; snprintf(m, sizeof m, "%s", t->argregs);
        int i = 0;
        for (char *tok = strtok(m, ","); tok && i < g_nargs; tok = strtok(NULL, ","), i++) {
            if (!strncmp(tok, "sp+", 3)) { put32((sp & 0x1FFFFFFFu) + (u32)strtoul(tok + 3, 0, 0), g_args[i]); continue; }
            /* batch 15: an implicit float input (0x803AC330 takes f12 after an int a0) */
            if (!strcmp(tok, "f12")) { c.f[12] = g_args[i]; continue; }
            if (!strcmp(tok, "f14")) { c.f[14] = g_args[i]; continue; }
            for (int r = 0; r < 32; r++) if (!strcmp(tok, RN[r])) c.r[r] = (u64)(s64)(s32)g_args[i];
        }
    }
    mipsi_cov = t->cov; mipsi_cov_lo = t->addr; mipsi_cov_n = t->size;  /* bytes */
    g_spin_reads = 0; memset(g_stub_calls, 0, sizeof g_stub_calls);
    mipsi_rd_hook = g_spin_n ? spin_rd : NULL;
    int rr = mipsi_call(&c, t->addr, 400000000ull);
    mipsi_rd_hook = NULL;
    mipsi_cov = NULL; mipsi_cov_n = 0;
    if (rr) { t->invalid++; printf("INVALID %s line %d: REF fault %s\n", t->name, lineno, c.fault_msg); return; }
    memcpy(g_ref, mipsi_mem, PP_MEM_SIZE);
    u32 ref_v0 = t->retcmp == 2 ? c.f[0] : (u32)c.r[2];   /* retcmp 2: f32 result in f0 */
    long changed = 0;
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++) changed += g_ref[i] != g_snap[i];

    /* CAND */
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    pp_sp = PP_STACK_TOP - 0x800;
    void (*spin_saved)(void) = race_load_spin_hook;
    if (g_spin_n) { race_load_spin_hook = spin_host; g_spin_calls = 0; }
    memset(g_stub_calls, 0, sizeof g_stub_calls);
    jmp_buf jb; pp_fault_jmp = &jb;
    int cf = 0;
    volatile u32 c_v0 = 0;
    if (g_case_ports[0]) { pp_hand_table = g_case_ports; pp_prefer_ports = 1; }   /* port=: only these run as C */
    if (setjmp(jb) == 0) c_v0 = t->run(g_args); else cf = 1;
    pp_hand_table = NULL; pp_prefer_ports = 0;
    pp_fault_jmp = NULL;
    race_load_spin_hook = spin_saved;
    long nd = 0; u32 first = 0;
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++) if (mipsi_mem[i] != g_ref[i]) { if (!nd) first = i; nd++; }
    int rvd = !cf && g_nargs >= 0 && t->retcmp && c_v0 != ref_v0;
    if (!cf && nd == 0 && !rvd) {
        t->pass++; t->changed += changed; if (changed) t->writes++;
        if (t->retcmp) { if (t->nret++ && ref_v0 != t->ret0) t->rvary = 1; if (t->nret == 1) t->ret0 = ref_v0; }
        if (g_verbose) printf("  ok   %s line %d: ROM changed %ld bytes, %llu ROM insns\n", t->name, lineno, changed, c.icount);
    } else {
        t->fail++;
        if (rvd) printf("FAIL %s line %d: return value ref 0x%08X c 0x%08X\n", t->name, lineno, ref_v0, c_v0);
        if (!nd && !cf) return;
        printf("FAIL %s line %d (%s%s%s): %s%ld bytes differ, first 0x%08X snap/ref/c %02X/%02X/%02X\n", t->name, lineno, dump,
               pokes ? " " : "", pokes ? pokes : "", cf ? "C fault: " : "", nd, 0x80000000u | first,
               g_snap[first], g_ref[first], mipsi_mem[first]);
        if (cf) printf("    %s\n", pp_fault_msg);
        int shown = 0; u32 last = 0xFFFFFFFF;
        for (u32 i = 0; i < GC_RDRAM_SIZE && shown < 12; i++)
            if (mipsi_mem[i] != g_ref[i] && (i & ~3u) != last) {
                last = i & ~3u;
                printf("    %08X snap %02X%02X%02X%02X ref %02X%02X%02X%02X c %02X%02X%02X%02X\n", 0x80000000u | last,
                       g_snap[last], g_snap[last + 1], g_snap[last + 2], g_snap[last + 3],
                       g_ref[last], g_ref[last + 1], g_ref[last + 2], g_ref[last + 3],
                       mipsi_mem[last], mipsi_mem[last + 1], mipsi_mem[last + 2], mipsi_mem[last + 3]);
                shown++;
            }
    }
}

/* no store outside the stack and no call in [addr, addr+size) */
/* batch 15 final lane F: a jal target that is a straight-line leaf (no branch, no jump, no call, no
 * store except sp-relative, ends in jr ra within 32 instructions; e.g. the channel-record byte readers 0x800A361C /
 * 0x800A35F8) keeps the caller pure: its only output is v0 */
static int is_cond_branch(u32 w);
static int pure_leaf(u32 tg)
{
    for (u32 o = tg & 0x1FFFFFFFu, n = 0; n < 32 && o + 8 <= GC_RDRAM_SIZE; o += 4, n++) {
        const u8 *b = g_snap + o;
        u32 w = (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3];
        u32 op = w >> 26, base = (w >> 21) & 31;
        if (op == 0 && (w & 0x3F) == 8 && ((w >> 21) & 31) == 31) {     /* jr ra: check the delay slot, done */
            const u8 *d = g_snap + o + 4;
            u32 dw = (u32)d[0] << 24 | (u32)d[1] << 16 | (u32)d[2] << 8 | d[3], dop = dw >> 26;
            if (((dop >= 0x28 && dop <= 0x2F) || dop == 0x38 || dop == 0x39 || dop == 0x3C || dop == 0x3D || dop == 0x3F) &&
                ((dw >> 21) & 31) != 29) return 0;
            return !(dop == 2 || dop == 3 || is_cond_branch(dw) || (dop == 0 && ((dw & 0x3F) == 8 || (dw & 0x3F) == 9)));
        }
        if ((op >= 0x28 && op <= 0x2F) || op == 0x38 || op == 0x39 || op == 0x3C || op == 0x3D || op == 0x3F)
            if (base != 29) return 0;
        if (op == 2 || op == 3 || is_cond_branch(w) || (op == 0 && ((w & 0x3F) == 8 || (w & 0x3F) == 9))) return 0;
    }
    return 0;
}
static int pure_rom(const Target *t)
{
    for (u32 o = t->addr & 0x1FFFFFFFu, e = o + t->size; o < e; o += 4) {
        const u8 *b = t->code ? t->code + (o - (t->addr & 0x1FFFFFFFu)) : g_snap + o;
        u32 w = (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3];
        u32 op = w >> 26, base = (w >> 21) & 31;
        if ((op >= 0x28 && op <= 0x2F) || op == 0x38 || op == 0x39 || op == 0x3C || op == 0x3D || op == 0x3F)
            if (base != 29) return 0;                                   /* store, not sp-relative */
        if (op == 3 && pure_leaf(0x80000000u | (o & 0xF0000000u) | ((w & 0x03FFFFFFu) << 2))) continue;   /* pure leaf callee */
        if (op == 3 || (op == 0 && (w & 0x3F) == 9)) return 0;          /* jal / jalr */
        if (op == 2) { u32 tg = 0x80000000u | (o & 0xF0000000u) | ((w & 0x03FFFFFFu) << 2);
                       if (tg < t->addr || tg >= t->addr + t->size) return 0; }   /* j out */
    }
    return 1;
}

/* conditional branches in [addr, addr+size): opcode classes of MIPS III */
static int is_cond_branch(u32 w)
{
    u32 op = w >> 26, rt = (w >> 16) & 31;
    if (op == 1) return rt <= 3 || (rt >= 16 && rt <= 19);          /* bltz/bgez(l)(al) */
    if (op == 4 && ((w >> 21) & 31) == 0 && rt == 0) return 0;      /* b (beq $0,$0) */
    if (op >= 4 && op <= 7) return 1;                                /* beq bne blez bgtz */
    if (op >= 20 && op <= 23) return 1;                              /* beql bnel blezl bgtzl */
    if (op == 17 && ((w >> 21) & 31) == 8) return 1;                 /* bc1f/t(l) */
    return 0;
}

static void coverage(Target *t, FILE *rep)
{
    int nb = 0, seen = 0, exec = 0, n = (int)(t->size / 4);
    for (int i = 0; i < n; i++) {
        if (t->cov[i] & 1) exec++;
        /* decoded from the target's own first dump: the last case's snapshot may hold another overlay image */
        const u8 *b = t->code ? t->code + 4 * i : g_snap + (t->addr & 0x1FFFFFFFu) + 4 * (u32)i;
        u32 w = (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3];
        if (!is_cond_branch(w)) continue;
        nb++;
        int tk = (t->cov[i] & 2) != 0, nt = (t->cov[i] & 4) != 0;
        seen += tk + nt;
        if (rep && !(tk && nt))
            fprintf(rep, "%s 0x%08X %s\n", t->name, t->addr + 4 * (u32)i,
                    !(t->cov[i] & 1) ? "unexec" : !tk ? "never-taken" : "never-fallthrough");
    }
    printf("COVER %-10s 0x%08X branches %d outcomes %d/%d = %.1f%%  insns %d/%d\n", t->name, t->addr, nb, seen, 2 * nb,
           nb ? 100.0 * seen / (2 * nb) : 100.0, exec, n);
}

int main(int argc, char **argv)
{
    const char *cases = NULL, *only = NULL, *covrep = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) g_verbose = 1;
        else if (!strcmp(argv[i], "-x")) g_failfast = 1;   /* exit 1 at the first FAIL (mutation runs) */
        else if (!strcmp(argv[i], "-f") && i + 1 < argc) only = argv[++i];
        else if (!strcmp(argv[i], "-c") && i + 1 < argc) covrep = argv[++i];
        else cases = argv[i];
    }
    if (!cases) { fprintf(stderr, "usage: oracle_hand CASEFILE [-f NAME] [-v] [-c covreport]\n"); return 2; }
#ifdef FE10_IPA_MAPS
    /* callees whose ROM inputs are not a0..a3 (game/tests/oracle/test/ipa_maps.txt): a C call's arguments go into
     * the mapped registers when the ROM copy runs, as in the production dispatcher and the other oracles.
     * Without the maps a caller passing arguments in the wrong order could still pass (batch 14: the ghost
     * setup's heap free 0x80095FD8 (buffer, tag) -> ROM a1, a2). */
    {
        FILE *im = fopen(FE10_IPA_MAPS, "r"); unsigned a; char m[200];
        if (!im) { fprintf(stderr, "oracle_fe10: cannot read %s\n", FE10_IPA_MAPS); return 2; }
        while (fscanf(im, "%x %199s", &a, m) == 2) pp_set_ipa_map(a, m);
        fclose(im);
    }
#endif
    g_snap = malloc(PP_MEM_SIZE); g_ref = malloc(PP_MEM_SIZE);
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem;
    pp_scratch = mipsi_mem + GC_RDRAM_SIZE;
    pp_sp = PP_STACK_TOP;
    pp_prefer_ports = 0;
    for (int i = 0; i < NT; i++) {
        T[i].cov = calloc(T[i].size / 4, 1);
        char m[256]; snprintf(m, sizeof m, "%s", T[i].ipa ? T[i].ipa : "");
        for (char *s = strtok(m, ";"); s; s = strtok(NULL, ";")) {
            unsigned a; char map[200];
            if (sscanf(s, "%x=%199s", &a, map) == 2) pp_set_ipa_map(0x80000000u | a, map);
        }
    }
    FILE *f = fopen(cases, "r");
    if (!f) { perror(cases); return 2; }
    char line[8192]; int ln = 0;
    while (fgets(line, sizeof line, f)) {
        ln++;
        /* batch 15 final lane F: an over-long line or field was cut silently (the rest of a poke list became
         * the next field): fail loudly instead */
        if (!strchr(line, '\n') && !feof(f)) { fprintf(stderr, "%s:%d: case line longer than %zu chars\n", cases, ln, sizeof line - 1); return 2; }
        {
            static const int lim[6] = { 63, 1023, 4095, 1023, 1023, 63 };
            char *q = line, *hh = strchr(line, '#');
            for (int t = 0; ; t++) {
                while (*q == ' ' || *q == '\t') q++;
                if (!*q || *q == '\n' || (hh && q >= hh)) break;
                char *e = q; while (*e && *e != ' ' && *e != '\t' && *e != '\n' && !(hh && e >= hh)) e++;
                if (t >= 6 || e - q > lim[t]) { fprintf(stderr, "%s:%d: case field %d too long or too many fields\n", cases, ln, t + 1); return 2; }
                q = e;
            }
        }
        char *h = strchr(line, '#'); if (h) *h = 0;
        char name[64], dump[1024], extra[4096] = "", extra2[1024] = "", extra3[1024] = "", extra4[64] = "";
        int k = sscanf(line, "%63s %1023s %4095s %1023s %1023s %63s", name, dump, extra, extra2, extra3, extra4);
        if (k < 2) continue;
        if (!selected(only, name)) continue;
        Target *t = find(name);
        if (!t) { printf("FAIL unknown target %s line %d\n", name, ln); continue; }
        const char *pk = NULL, *ag = NULL, *sb = NULL, *po = NULL;
        const char *ex[4] = { extra, extra2, extra3, extra4 };
        g_spin_n = 0;
        for (int e = 0; e < 4 && e < k - 2; e++) {
            if (!strncmp(ex[e], "spin=", 5)) g_spin_n = atoi(ex[e] + 5);
            if (!strncmp(ex[e], "poke=", 5)) pk = ex[e] + 5;
            if (!strncmp(ex[e], "args=", 5)) ag = ex[e] + 5;
            if (!strncmp(ex[e], "stub=", 5)) sb = ex[e] + 5;
            if (!strncmp(ex[e], "port=", 5)) po = ex[e] + 5;
        }
        set_stubs(sb);
        set_ports(po);
        g_nargs = 0; memset(g_isf, 0, sizeof g_isf);
        if (ag) { char ab[1024]; snprintf(ab, sizeof ab, "%s", ag);
                  for (char *q = strtok(ab, ","); q && g_nargs < 12; q = strtok(NULL, ","))
                      { int isf = !strncmp(q, "f:", 2); g_isf[g_nargs] = isf; g_args[g_nargs] = (u32)strtoul(q + (isf ? 2 : 0), NULL, 16); g_nargs++; } }
        case_run(t, dump, pk, ln);
        set_stubs(NULL);
        set_ports(NULL);
        if (g_failfast && t->fail) { printf("FAIL (fail-fast) at line %d\n", ln); return 1; }
    }
    fclose(f);
    FILE *rep = covrep ? fopen(covrep, "w") : NULL;
    int bad = 0;
    for (int i = 0; i < NT; i++) {
        Target *t = &T[i];
        if (!selected(only, t->name)) continue;
        /* : no ROM writes still counts when the return value
         * varies across differentials and the ROM code has no non-stack store
         * and no call (a pure function) */
        const char *ev = t->fail ? "FAIL" : !t->pass ? "UNTESTED" : t->writes || (t->rvary && pure_rom(t)) ? "VALIDATED" : "VACUOUS";
        printf("%-9s %-10s 0x%08X  %d/%d differentials identical, %d invalid, ROM wrote bytes in %d (sum %ld)\n", ev,
               t->name, t->addr, t->pass, t->pass + t->fail, t->invalid, t->writes, t->changed);
        coverage(t, rep);
        if (t->fail) bad = 1;
    }
    if (rep) fclose(rep);
    return bad;
}
