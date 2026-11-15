/* gamecore/race/test/oracle_hand.c — ROM-vs-C differential oracle for the
 * racebattle hand ports that have no generated port (docs/064).
 *
 * Same method as the shared driver gamecore/ported/rt/oracle.c (docs/059),
 * reduced to what these functions need:
 *   - one memory: gc_rdram == mipsi_mem, pp_scratch right above it;
 *   - REF  = the ROM function in mipsi on the (perturbed) real state;
 *   - CAND = the C hand port on the same state, every callee dispatched to
 *            pp_unported_call = the ROM callee in mipsi (pp_prefer_ports 0),
 *            so a difference isolates the function under test;
 *   - compare all 8 MB of RDRAM (+ return value); the ROM must have written
 *     > 0 bytes in some differential for the function to count (VALIDATED vs
 *     VACUOUS, docs/059 sec. 2);
 *   - ROM branch-outcome coverage of the function's own range (mipsi_cov),
 *     accumulated over REF runs; unexecuted outcomes listed.
 *
 * Case file lines:  NAME DUMP [poke=ADDR:SIZE:HEX[,...]] [args=HEX[,...]] [stub=ADDR[:V0][,...]] [# comment]
 *   NAME  hand-port target (table below); DUMP  path (${DUMPS} expanded);
 *   poke  bytes written into the state before the snapshot (designed
 *         perturbations), SIZE 1/2/4;
 *   args  o32 integer arguments (a0..a3, then caller stack words sp+16..)
 *         for REF and the same values for CAND; the return value (v0, or
 *         f0 for a float function) is compared too (docs/066).
 * Usage: oracle_hand CASEFILE [-f NAME[,NAME...]] [-v] [-x] [-c covreport]   (-x: stop at the first FAIL)
 * Exit 1 on any FAIL.
 */
#include "ported/rt/pp_rt.h"
#include "ported/rt/mipsi.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void race_sim_step(void);

/* the hand ports are not registered here: pp_prefer_ports = 0, every callee
 * is ROM code. Empty generated registry for pp_registry.c. */
const PPPortInfo *const pp_registry[] = { 0 };
const int pp_registry_count = 0;
void pp_hand_install(void) {}
extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];

typedef struct {
    const char *name; u32 addr; u32 size; u32 (*run)(const u32 *a);
    const char *ipa;              /* callee IPA maps "ADDR=MAP;..." */
    int retcmp;                   /* compare v0 (1) or the f32 in f0 (2) */
    /* stats */
    int pass, fail, invalid, writes; long changed;
    u32 ret0; int nret, rvary;    /* return-value evidence (docs/059 sec. 2) */
    u8 *cov;
} Target;

static u32 run_sim_step(const u32 *a) { (void)a; race_sim_step(); return 0; }
#include "race_hand_targets.inc"     /* docs/066 hand ports: run_* wrappers */

static Target T[] = {
    { "sim_step", 0x800E6AF8u, 0x538u, run_sim_step, "800E56F8=s4" },
    RACE_HAND_TARGETS
};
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

static u32 g_args[12]; static int g_nargs;

/* stub=ADDR[:V0][,...] (docs/066): the ROM callee at ADDR is replaced by the
 * same stub on BOTH sides (REF runs it in mipsi; CAND reaches it through
 * pp_call -> mipsi): it returns at once with v0 = V0. Used for callees that
 * mipsi cannot run (libultra message queues -> eret) so the function under
 * test is still compared; the callee itself is not under test. */
static u32 g_stub_v0[16], g_stub_addr[16]; static int g_nstub;
static int stub_hook(MipsCpu *c, u32 addr, void *user)
{
    (void)addr;
    c->r[2] = (u64)(s64)(s32)g_stub_v0[(int)(intptr_t)user];
    return 1;
}
static void set_stubs(const char *spec)
{
    for (int i = 0; i < g_nstub; i++) mipsi_del_hook(g_stub_addr[i]);
    g_nstub = 0;
    if (!spec) return;
    char b[512]; snprintf(b, sizeof b, "%s", spec);
    for (char *q = strtok(b, ","); q && g_nstub < 16; q = strtok(NULL, ",")) {
        u32 a = (u32)strtoul(q, NULL, 16) | 0x80000000u;
        char *c = strchr(q, ':');
        g_stub_addr[g_nstub] = a; g_stub_v0[g_nstub] = c ? (u32)strtoul(c + 1, NULL, 16) : 0;
        mipsi_set_hook(a, stub_hook, (void *)(intptr_t)g_nstub);
        g_nstub++;
    }
}

static void case_run(Target *t, const char *dump, const char *pokes, int lineno)
{
    char path[1024]; expand(dump, path, sizeof path);
    memset(mipsi_mem, 0, PP_MEM_SIZE);
    if (gc_rdram_load_dump(path) != (long)GC_RDRAM_SIZE) { printf("SKIP %s line %d: %s missing\n", t->name, lineno, path); return; }
    if (pokes && apply_pokes(pokes)) return;
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);

    /* REF */
    MipsCpu c; mipsi_init(&c);
    u32 sp = PP_STACK_TOP - 0x800;
    c.r[29] = (u64)(s64)(s32)sp;
    for (int i = 0; i < g_nargs; i++) {
        if (i < 4) c.r[4 + i] = (u64)(s64)(s32)g_args[i];
        else { u32 o = (sp & 0x1FFFFFFFu) + 16 + 4 * (u32)(i - 4);
               mipsi_mem[o] = (u8)(g_args[i] >> 24); mipsi_mem[o + 1] = (u8)(g_args[i] >> 16);
               mipsi_mem[o + 2] = (u8)(g_args[i] >> 8); mipsi_mem[o + 3] = (u8)g_args[i]; }
    }
    mipsi_cov = t->cov; mipsi_cov_lo = t->addr; mipsi_cov_n = t->size;  /* bytes */
    int rr = mipsi_call(&c, t->addr, 400000000ull);
    mipsi_cov = NULL; mipsi_cov_n = 0;
    if (rr) { t->invalid++; printf("INVALID %s line %d: REF fault %s\n", t->name, lineno, c.fault_msg); return; }
    memcpy(g_ref, mipsi_mem, PP_MEM_SIZE);
    u32 ref_v0 = t->retcmp == 2 ? (u32)c.f[0] : (u32)c.r[2];   /* retcmp 2: f32 result in f0 (docs/066) */
    long changed = 0;
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++) changed += g_ref[i] != g_snap[i];

    /* CAND */
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    pp_sp = PP_STACK_TOP - 0x800;
    jmp_buf jb; pp_fault_jmp = &jb;
    int cf = 0;
    volatile u32 c_v0 = 0;
    if (setjmp(jb) == 0) c_v0 = t->run(g_args); else cf = 1;
    pp_fault_jmp = NULL;
    long nd = 0; u32 first = 0;
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++) if (mipsi_mem[i] != g_ref[i]) { if (!nd) first = i; nd++; }
    int rvd = !cf && g_nargs >= 0 && t->retcmp && c_v0 != ref_v0;
    if (!cf && nd == 0 && !rvd) {
        t->pass++; t->changed += changed; if (changed) t->writes++;
        if (t->retcmp) { if (t->nret++ && ref_v0 != t->ret0) t->rvary = 1; if (t->nret == 1) t->ret0 = ref_v0; }
        if (g_verbose) printf("  ok   %s line %d: ROM changed %ld bytes, %llu ROM insns\n", t->name, lineno, changed, (unsigned long long)c.icount);
    } else {
        t->fail++;
        if (rvd) printf("FAIL %s line %d: return value ref 0x%08X c 0x%08X\n", t->name, lineno, ref_v0, (u32)c_v0);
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
static int pure_rom(const Target *t)
{
    for (u32 o = t->addr & 0x1FFFFFFFu, e = o + t->size; o < e; o += 4) {
        u32 w = (u32)g_snap[o] << 24 | (u32)g_snap[o + 1] << 16 | (u32)g_snap[o + 2] << 8 | g_snap[o + 3];
        u32 op = w >> 26, base = (w >> 21) & 31;
        if ((op >= 0x28 && op <= 0x2F) || op == 0x38 || op == 0x39 || op == 0x3C || op == 0x3D || op == 0x3F)
            if (base != 29) return 0;                                   /* store, not sp-relative */
        if (op == 3 || (op == 0 && (w & 0x3F) == 9)) return 0;          /* jal / jalr */
        if (op == 2) { u32 tg = (0x80000000u | (o & 0xF0000000u)) | ((w & 0x03FFFFFFu) << 2);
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
        u32 o = (t->addr & 0x1FFFFFFFu) + 4 * (u32)i;
        u32 w = (u32)g_snap[o] << 24 | (u32)g_snap[o + 1] << 16 | (u32)g_snap[o + 2] << 8 | g_snap[o + 3];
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
        char *h = strchr(line, '#'); if (h) *h = 0;
        char name[64], dump[1024], extra[4096] = "", extra2[1024] = "", extra3[1024] = "";
        int k = sscanf(line, "%63s %1023s %4095s %1023s %1023s", name, dump, extra, extra2, extra3);
        if (k < 2) continue;
        if (!selected(only, name)) continue;
        Target *t = find(name);
        if (!t) { printf("FAIL unknown target %s line %d\n", name, ln); continue; }
        const char *pk = NULL, *ag = NULL, *sb = NULL;
        const char *ex[3] = { extra, extra2, extra3 };
        for (int e = 0; e < 3 && e < k - 2; e++) {
            if (!strncmp(ex[e], "poke=", 5)) pk = ex[e] + 5;
            if (!strncmp(ex[e], "args=", 5)) ag = ex[e] + 5;
            if (!strncmp(ex[e], "stub=", 5)) sb = ex[e] + 5;
        }
        set_stubs(sb);
        g_nargs = 0;
        if (ag) { char ab[1024]; snprintf(ab, sizeof ab, "%s", ag);
                  for (char *q = strtok(ab, ","); q && g_nargs < 12; q = strtok(NULL, ","))
                      g_args[g_nargs++] = (u32)strtoul(q, NULL, 16); }
        case_run(t, dump, pk, ln);
        set_stubs(NULL);
        if (g_failfast && t->fail) { printf("FAIL (fail-fast) at line %d\n", ln); return 1; }
    }
    fclose(f);
    FILE *rep = covrep ? fopen(covrep, "w") : NULL;
    int bad = 0;
    for (int i = 0; i < NT; i++) {
        Target *t = &T[i];
        if (!selected(only, t->name)) continue;
        /* docs/059 sec. 2: no ROM writes still counts when the return value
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
