/* game/physics/test/oracle_physai.c — ROM-vs-C differential oracle for the
 * physai hand ports: physics pipeline phases A-G, their callees,
 * and the AI driver / path search, all on the RDRAM mirror.
 *
 * Method = game/race/test/oracle_hand.c = the shared driver
 * game/runtime/test/oracle.c, reduced to what these need, plus
 * entry captures and argument words:
 *   - one memory: gc_rdram == mipsi_mem, pp_scratch right above it;
 *   - state = a real emulator RDRAM dump (dumps/), optionally perturbed
 *     (poke=), optionally advanced to a REAL call of the target: cap=PARENT
 *     runs PARENT (ROM, in mipsi) with the case's args and stops at the k-th
 *     entry of the target, keeping the registers / caller stack frame there;
 *     post-capture pokes (ppoke=) and register overrides (reg=) follow;
 *   - REF  = the ROM function in mipsi on that state;
 *   - CAND = the C hand port on the same state, every callee through pp_call
 *            with pp_prefer_ports = 0 = the ROM callee in mipsi (isolation);
 *   - compared: all 8 MB of RDRAM, the caller's stack frames (scratch from
 *     the call's sp up to the stack top: stack-local outputs of captured
 *     calls) and the return value (v0, or f0 for float functions);
 *   - VALIDATED needs ROM-written bytes in some differential
 *     or (store/call-free leaf with a float/int return) a varying return;
 *   - ROM branch-outcome coverage of the target's own range, REF runs only.
 *
 * Case line:  NAME DUMP [opt ...]   (# comment)
 *   a=W0,W1,..     argument words (hex; a0..a3 then sp+16..) ; car:N = the
 *                  address of car N (0x8014A250 + N*0x808)
 *   cap=ADDR[:K]   run ROM ADDR with a=... and stop at the K-th (default 1)
 *                  entry of NAME's address; its args/frame become the case
 *   poke=A:S:H,..  bytes poked before the (parent) run, S = 1/2/4
 *   ppoke=A:S:H,.. bytes poked after the capture
 *   pokef=A:F,..   float poked before the run;  ppokef= after the capture
 *   rep=A:N:ST:S:H[:INC]/..  N values (S bytes, H, +INC each) every ST bytes
 *                  from A, before the run (synthetic tables: rep, then poke)
 *   bits=A:N:ST:S:AND:OR/..  v = (v & AND) | OR on N S-byte values every ST
 *                  bytes from A, before the run (after rep, before poke)
 *   spoke=O:S:H,.. bytes at the captured sp + O after the capture (e.g. the
 *                  caller's home slots sp+0..15, which the ROM writes first)
 *   reg=aN:H,..    override argument register N (0..3) after the capture
 *   apoke=N+O:S:H,.. bytes at argument N's value + O (hex) after the capture
 *                  (e.g. a field of the face 0x800C5644 is called with)
 *   abits=N+O:S:AND:OR,.. v = (v & AND) | OR on the S-byte value there
 *   preg=rN:H,..   parent registers before the capture run (IPA, e.g. s4:2)
 *   xfail=TAG      expected disagreement (not evidence), see 
 * Usage: oracle_physai CASEFILE [-f NAME] [-v] [-c covreport] [-D] [-m ipa_maps]
 *   -m: IPA argument maps of ROM callees (game/tests/oracle/test/capture_maps.txt)
 * Exit 1 on any FAIL. */
#include "runtime/pp_rt.h"
#include "runtime/pp_mem.h"
#include "runtime/test/mipsi.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];

typedef u32 (*RunFn)(const u32 *a);
typedef struct {
    const char *name; u32 addr; u32 size; char ret; RunFn run;
    const char *regs;   /* IPA argument registers ("a0,s5,s6"); NULL = o32 a0-a3 + stack */
    int pass, fail, invalid, writes, xfail, rets_varied; long changed;
    u32 first_ret; int have_ret;
    u8 *cov;
} Target;

static u32 F2U(f32 f) { u32 u; memcpy(&u, &f, 4); return u; }
static f32 U2F(u32 u) { f32 f; memcpy(&f, &u, 4); return f; }

/* The targets are native functions with typed parameters (physics/physai.h, ai/ai.h): the oracle calls each through its registry entry (pp_lookup of the
 * ROM address), whose thunk converts the N64 words of the case to the typed arguments. The o32 words are read by the port's signature. */
static u32 w_port(const u32 *a, u32 addr, char ret)
{
    const PPPortInfo *p = pp_lookup(addr);
    PPArg args[12];
    int n = 0, w = 0;
    const char *g;
    PPRet r;

    if (!p) pp_fault("oracle: target not registered", addr);
    for (g = p->sig; *g && n < 12; g++, n++) {
        if (*g == 'f') { f32 f; memcpy(&f, &a[w++], 4); args[n] = pp_af(f); }
        else if (*g == 'l') { args[n] = pp_al((u64)a[w] << 32 | a[w + 1]); w += 2; }
        else args[n] = pp_ai(a[w++]);
    }
    r = pp_run_port(p, args);
    return ret == 'f' ? F2U(r.f) : r.i;
}
#define PORT(nm, addr, ret) static u32 w_##nm(const u32 *a) { return w_port(a, addr, ret); }
PORT(phase_a, 0x800CF06Cu, 'v') PORT(phase_b, 0x800E23A4u, 'v') PORT(phase_c, 0x800E1C30u, 'v') PORT(phase_d, 0x800E1AA0u, 'v')
PORT(phase_e, 0x800E15A0u, 'v') PORT(phase_f, 0x800E1540u, 'v') PORT(phase_g, 0x800E114Cu, 'v') PORT(wheel_pre_pass, 0x800C6404u, 'v')
PORT(wheel_force, 0x800C6AA0u, 'v') PORT(contact_impulse, 0x800BCEE4u, 'v') PORT(input_smooth, 0x800E2F00u, 'v') PORT(pre_sub, 0x800E31D4u, 'v')
PORT(flag_reset, 0x800CF290u, 'v') PORT(ground_speed, 0x8008B3C8u, 'f') PORT(phase_a_tail, 0x800CED3Cu, 'v') PORT(face_contact, 0x800C5644u, 'v')
PORT(ai_drive, 0x800E4B58u, 'v') PORT(ai_steer_target, 0x800E398Cu, 'v') PORT(ai_path_search, 0x800E451Cu, 'v') PORT(ai_path_nearest, 0x800E4300u, 'i')

static Target T[] = {
    { "phase_a",        0x800CF06Cu, 548,  'v', w_phase_a },
    { "phase_b",        0x800E23A4u, 1688, 'v', w_phase_b },
    { "phase_c",        0x800E1C30u, 848,  'v', w_phase_c },
    { "phase_d",        0x800E1AA0u, 400,  'v', w_phase_d },
    { "phase_e",        0x800E15A0u, 1280, 'v', w_phase_e },
    { "phase_f",        0x800E1540u, 96,   'v', w_phase_f },
    { "phase_g",        0x800E114Cu, 948,  'v', w_phase_g },
    { "wheel_pre_pass", 0x800C6404u, 1468, 'v', w_wheel_pre_pass },
    { "wheel_force",    0x800C6AA0u, 1564, 'v', w_wheel_force },
    { "contact_impulse",0x800BCEE4u, 412,  'v', w_contact_impulse },
    { "input_smooth",   0x800E2F00u, 428,  'v', w_input_smooth },
    { "pre_sub",        0x800E31D4u, 248,  'v', w_pre_sub },
    { "flag_reset",     0x800CF290u, 228,  'v', w_flag_reset },
    { "ground_speed",   0x8008B3C8u, 44,   'f', w_ground_speed },
    { "phase_a_tail",   0x800CED3Cu, 816,  'v', w_phase_a_tail },
    { "face_contact",   0x800C5644u, 3520, 'v', w_face_contact },
    { "ai_drive",       0x800E4B58u, 2268, 'v', w_ai_drive },
    { "ai_steer_target",0x800E398Cu, 2396, 'v', w_ai_steer_target, "s7" },
    { "ai_path_search", 0x800E451Cu, 1588, 'v', w_ai_path_search, "a0,s5,s6" },
    { "ai_path_nearest",0x800E4300u, 540,  'i', w_ai_path_nearest, "a2,t2,t5,a1,t0" },
};
#define NT (int)(sizeof T / sizeof T[0])

static long ndiff(const u8 *a, const u8 *b, u32 lo, u32 hi, u32 *first);
static u8 *g_snap, *g_ref, *g_base;
static char g_base_path[1024];
static int g_verbose, g_diag, g_stop_first;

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
    char *save = NULL;
    for (char *t = strtok_r(buf, ",", &save); t; t = strtok_r(NULL, ",", &save)) {
        unsigned a, s; unsigned long long v;
        if (sscanf(t, "%x:%u:%llx", &a, &s, &v) != 3) { fprintf(stderr, "bad poke %s\n", t); return -1; }
        u32 p = a & 0x1FFFFFFFu;
        for (unsigned b = 0; b < s; b++) mipsi_mem[p + b] = (u8)(v >> (8 * (s - 1 - b)));
    }
    return 0;
}
static int apply_pokef(const char *spec)
{
    char buf[4096]; snprintf(buf, sizeof buf, "%s", spec);
    char *save = NULL;
    for (char *t = strtok_r(buf, ",", &save); t; t = strtok_r(NULL, ",", &save)) {
        unsigned a; float f;
        if (sscanf(t, "%x:%f", &a, &f) != 2) { fprintf(stderr, "bad pokef %s\n", t); return -1; }
        u32 u = F2U(f), p = a & 0x1FFFFFFFu;
        for (int b = 0; b < 4; b++) mipsi_mem[p + b] = (u8)(u >> (8 * (3 - b)));
    }
    return 0;
}

/* rep=ADDR:N:STRIDE:S:H[:INC]/... : N values of S bytes, the first H, each
 * next one +INC, every STRIDE bytes from ADDR (synthetic tables, e.g. a path
 * of points); '/' separates several */
static int apply_rep(const char *spec)
{
    char buf[4096]; snprintf(buf, sizeof buf, "%s", spec);
    char *save = NULL;
    for (char *t = strtok_r(buf, "/", &save); t; t = strtok_r(NULL, "/", &save)) {
        unsigned a, n, st, s; long long v, inc = 0;
        if (sscanf(t, "%x:%u:%x:%u:%llx:%lld", &a, &n, &st, &s, &v, &inc) < 5) { fprintf(stderr, "bad rep %s\n", t); return -1; }
        for (unsigned i = 0; i < n; i++, v += inc) {
            u32 p = (a + i * st) & 0x1FFFFFFFu;
            for (unsigned b = 0; b < s; b++) mipsi_mem[p + b] = (u8)((unsigned long long)v >> (8 * (s - 1 - b)));
        }
    }
    return 0;
}

/* bits=ADDR:N:STRIDE:S:AND:OR/... : v = (v & AND) | OR on N S-byte values
 * every STRIDE bytes (e.g. surface-type bits of every collision poly) */
static int apply_bits(const char *spec)
{
    char buf[4096]; snprintf(buf, sizeof buf, "%s", spec);
    char *save = NULL;
    for (char *t = strtok_r(buf, "/", &save); t; t = strtok_r(NULL, "/", &save)) {
        unsigned a, n, st, s; unsigned long long am, om;
        if (sscanf(t, "%x:%u:%x:%u:%llx:%llx", &a, &n, &st, &s, &am, &om) != 6) { fprintf(stderr, "bad bits %s\n", t); return -1; }
        for (unsigned i = 0; i < n; i++) {
            u32 p = (a + i * st) & 0x1FFFFFFFu;
            unsigned long long v = 0;
            for (unsigned b = 0; b < s; b++) v = v << 8 | mipsi_mem[p + b];
            v = (v & am) | om;
            for (unsigned b = 0; b < s; b++) mipsi_mem[p + b] = (u8)(v >> (8 * (s - 1 - b)));
        }
    }
    return 0;
}

static int parse_args(const char *spec, u32 *w)
{
    char buf[1024]; snprintf(buf, sizeof buf, "%s", spec);
    int n = 0; char *save = NULL;
    for (char *t = strtok_r(buf, ",", &save); t && n < 12; t = strtok_r(NULL, ",", &save)) {
        if (!strncmp(t, "car:", 4)) w[n++] = 0x8014A250u + 0x808u * (u32)atoi(t + 4);
        else w[n++] = (u32)strtoul(t, NULL, 16);
    }
    return n;
}

static const char *GPRN[32] = { "zero","at","v0","v1","a0","a1","a2","a3","t0","t1","t2","t3","t4","t5","t6","t7",
                                "s0","s1","s2","s3","s4","s5","s6","s7","t8","t9","k0","k1","gp","sp","fp","ra" };
/* IPA map -> argument words from a CPU state (and back) */
static int map_regs(const char *map, MipsCpu *c, u32 *args, int to_cpu)
{
    char buf[128]; snprintf(buf, sizeof buf, "%s", map); char *sv = NULL; int n = 0;
    for (char *tk = strtok_r(buf, ",", &sv); tk && n < 12; tk = strtok_r(NULL, ",", &sv), n++) {
        if (tk[0] == 'f' && tk[1] >= '0' && tk[1] <= '9') {
            int r = atoi(tk + 1);
            if (to_cpu) c->f[r] = args[n]; else args[n] = c->f[r];
            continue;
        }
        for (int r = 0; r < 32; r++)
            if (!strcmp(tk, GPRN[r])) { if (to_cpu) c->r[r] = (u64)(s64)(s32)args[n]; else args[n] = (u32)c->r[r]; }
    }
    return n;
}

/* entry capture */
typedef struct { u32 target; int want, seen; MipsCpu cpu; int hit; } Cap;
static int cap_hook(MipsCpu *cpu, uint32_t addr, void *user)
{
    Cap *c = user; (void)addr;
    if (++c->seen < c->want) return 0;
    c->cpu = *cpu; c->hit = 1;
    return 2;
}

typedef struct {
    char dump[1024], args[1024], cap[64], preg[256], poke[4096], ppoke[4096], pokef[2048], ppokef[2048], reg[256], xfail[64], rep[4096], bits[1024], spoke[512], apoke[1024], abits[1024];
} Case;

static int load_state(const char *dump)
{
    char path[1024]; expand(dump, path, sizeof path);
    if (strcmp(path, g_base_path)) {
        memset(mipsi_mem, 0, PP_MEM_SIZE);
        if (gc_rdram_load_dump(path) != (long)GC_RDRAM_SIZE) { g_base_path[0] = 0; return -1; }
        memcpy(g_base, mipsi_mem, GC_RDRAM_SIZE);
        snprintf(g_base_path, sizeof g_base_path, "%s", path);
    }
    memcpy(mipsi_mem, g_base, GC_RDRAM_SIZE);
    memset(mipsi_mem + GC_RDRAM_SIZE, 0, PP_MEM_SIZE - GC_RDRAM_SIZE);
    return 0;
}

static void case_run(Target *t, const Case *k, int lineno)
{
    if (load_state(k->dump)) { printf("SKIP %s line %d: %s missing\n", t->name, lineno, k->dump); return; }
    if (k->rep[0] && apply_rep(k->rep)) return;
    if (k->bits[0] && apply_bits(k->bits)) return;
    if (k->poke[0] && apply_pokes(k->poke)) return;
    if (k->pokef[0] && apply_pokef(k->pokef)) return;
    u32 args[12] = { 0 };
    int na = k->args[0] ? parse_args(k->args, args) : 0;
    u32 sp = PP_STACK_TOP - 0x800;
    static MipsCpu capcpu; int have_cap = 0;

    if (k->cap[0]) {
        unsigned pa = 0; int want = 1;
        sscanf(k->cap, "%x:%d", &pa, &want);
        Cap c = { t->addr, want, 0, { { 0 } }, 0 };
        MipsCpu p; mipsi_init(&p);
        p.r[29] = (u64)(s64)(s32)sp;
        for (int i = 0; i < 4 && i < na; i++) p.r[4 + i] = (u64)(s64)(s32)args[i];
        for (int i = 4; i < na; i++) pp_st_u32(sp + 4 * (u32)i, args[i]);
        if (k->preg[0]) {   /* parent IPA registers, e.g. preg=s4:2 */
            const char *const *RN = GPRN;
            char buf[256]; snprintf(buf, sizeof buf, "%s", k->preg); char *sv = NULL;
            for (char *tk = strtok_r(buf, ",", &sv); tk; tk = strtok_r(NULL, ",", &sv)) {
                char rn[8]; unsigned v;
                if (sscanf(tk, "%7[^:]:%x", rn, &v) != 2) continue;
                for (int r = 0; r < 32; r++) if (!strcmp(rn, RN[r])) p.r[r] = (u64)(s64)(s32)v;
            }
        }
        mipsi_set_hook(t->addr, cap_hook, &c);
        mipsi_call(&p, 0x80000000u | pa, 400000000ull);
        mipsi_del_hook(t->addr);
        if (!c.hit) { t->invalid++; if (g_verbose) printf("NOHIT %s line %d (cap %s)\n", t->name, lineno, k->cap); return; }
        sp = (u32)c.cpu.r[29];
        capcpu = c.cpu; have_cap = 1;
        if (t->regs) map_regs(t->regs, &capcpu, args, 0);
        else {
            for (int i = 0; i < 4; i++) args[i] = (u32)c.cpu.r[4 + i];
            for (int i = 4; i < 12; i++) args[i] = pp_ld_u32(sp + 4 * (u32)i);
        }
        na = 12;
    } else {
        for (int i = 4; i < na; i++) pp_st_u32(sp + 4 * (u32)i, args[i]);
    }
    if (k->ppoke[0] && apply_pokes(k->ppoke)) return;
    if (k->spoke[0]) {   /* spoke=OFF:S:H,.. : bytes at the captured sp + OFF */
        char buf[512]; snprintf(buf, sizeof buf, "%s", k->spoke); char *sv = NULL;
        for (char *tk = strtok_r(buf, ",", &sv); tk; tk = strtok_r(NULL, ",", &sv)) {
            unsigned o, sz; unsigned long long v;
            if (sscanf(tk, "%x:%u:%llx", &o, &sz, &v) != 3) { fprintf(stderr, "bad spoke %s\n", tk); return; }
            u32 a = (sp + o) & 0x1FFFFFFFu;
            for (unsigned b = 0; b < sz; b++) mipsi_mem[a + b] = (u8)(v >> (8 * (sz - 1 - b)));
        }
    }
    if (k->ppokef[0] && apply_pokef(k->ppokef)) return;
    for (int pass = 0; pass < 2; pass++) {   /* apoke= / abits=: argument-relative, after the capture */
        const char *sp_ = pass ? k->abits : k->apoke;
        if (!sp_[0]) continue;
        char buf[1024]; snprintf(buf, sizeof buf, "%s", sp_); char *sv = NULL;
        for (char *tk = strtok_r(buf, ",", &sv); tk; tk = strtok_r(NULL, ",", &sv)) {
            unsigned an, o, sz; unsigned long long v, om = 0;
            int ok = pass ? sscanf(tk, "%u+%x:%u:%llx:%llx", &an, &o, &sz, &v, &om) == 5
                          : sscanf(tk, "%u+%x:%u:%llx", &an, &o, &sz, &v) == 4;
            if (!ok || an >= 12 || sz > 8) { fprintf(stderr, "bad apoke/abits %s\n", tk); return; }
            u32 a = (args[an] + o) & 0x1FFFFFFFu;
            if (pass) {
                unsigned long long x = 0;
                for (unsigned b = 0; b < sz; b++) x = x << 8 | mipsi_mem[a + b];
                v = (x & v) | om;
            }
            for (unsigned b = 0; b < sz; b++) mipsi_mem[a + b] = (u8)(v >> (8 * (sz - 1 - b)));
        }
    }
    if (k->reg[0]) {   /* override argument N (index into the target's argument list) */
        char buf[256]; snprintf(buf, sizeof buf, "%s", k->reg); char *save = NULL;
        for (char *tk = strtok_r(buf, ",", &save); tk; tk = strtok_r(NULL, ",", &save)) {
            int r; unsigned v;
            if (sscanf(tk, "a%d:%x", &r, &v) == 2 && r >= 0 && r < 12) args[r] = v;
        }
    }
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);
    u32 cmp_lo = (sp + 16) & 0x1FFFFFFFu;   /* caller frames from sp+16 (scratch) */
    u32 cmp_hi = PP_STACK_TOP & 0x1FFFFFFFu;

    /* REF */
    MipsCpu c;
    if (have_cap) { c = capcpu; c.icount = 0; c.fault = 0; }   /* full captured register file */
    else mipsi_init(&c);
    c.r[29] = (u64)(s64)(s32)sp;
    if (t->regs) map_regs(t->regs, &c, args, 1);
    else for (int i = 0; i < 4; i++) c.r[4 + i] = (u64)(s64)(s32)args[i];
    mipsi_cov = t->cov; mipsi_cov_lo = t->addr; mipsi_cov_n = t->size;
    int rr = mipsi_call(&c, t->addr, 400000000ull);
    mipsi_cov = NULL; mipsi_cov_n = 0;
    if (rr) { t->invalid++; if (g_verbose) printf("INVALID %s line %d: REF fault %s\n", t->name, lineno, c.fault_msg); return; }
    memcpy(g_ref, mipsi_mem, PP_MEM_SIZE);
    u32 ref_ret = t->ret == 'f' ? c.f[0] : (u32)c.r[2];
    long changed = ndiff(g_ref, g_snap, 0, GC_RDRAM_SIZE, NULL) + ndiff(g_ref, g_snap, cmp_lo, cmp_hi, NULL);

    /* CAND */
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    pp_sp = sp;
    jmp_buf jb; pp_fault_jmp = &jb;
    int cf = 0; u32 cand_ret = 0;
    if (setjmp(jb) == 0) cand_ret = t->run(args); else cf = 1;
    pp_fault_jmp = NULL;
    u32 first = 0, first2 = 0;
    long nd = ndiff(mipsi_mem, g_ref, 0, GC_RDRAM_SIZE, &first);
    long nd2 = ndiff(mipsi_mem, g_ref, cmp_lo, cmp_hi, &first2);
    if (!nd && nd2) first = first2;
    nd += nd2;
    int retbad = t->ret != 'v' && cand_ret != ref_ret;
    if (k->xfail[0]) {
        t->xfail++;
        if (g_verbose) printf("  xfail %s line %d (%s): %s\n", t->name, lineno, k->xfail, !cf && !nd && !retbad ? "agrees" : "disagrees");
        return;
    }
    if (!cf && nd == 0 && !retbad) {
        t->pass++; t->changed += changed; if (changed) t->writes++;
        if (t->ret != 'v') {
            if (!t->have_ret) { t->first_ret = ref_ret; t->have_ret = 1; }
            else if (ref_ret != t->first_ret) t->rets_varied = 1;
        }
        if (g_verbose) printf("  ok   %s line %d: ROM changed %ld bytes, %llu ROM insns\n", t->name, lineno, changed, c.icount);
    } else {
        t->fail++;
        printf("FAIL %s line %d (%s %s %s %s): %s%ld bytes differ%s, first 0x%08X snap/ref/c %02X/%02X/%02X\n", t->name, lineno,
               k->dump, k->args, k->cap, k->poke, cf ? "C fault: " : "", nd, retbad ? " +RETURN" : "", 0x80000000u | first,
               g_snap[first], g_ref[first], mipsi_mem[first]);
        if (retbad) printf("    return ref %08X (%g) c %08X (%g)\n", ref_ret, U2F(ref_ret), cand_ret, U2F(cand_ret));
        if (cf) printf("    %s\n", pp_fault_msg);
        int shown = 0; u32 last = 0xFFFFFFFF;
        for (u32 i = 0; i < PP_MEM_SIZE && shown < (g_diag ? 64 : 12); i++) {
            if (i >= GC_RDRAM_SIZE && (i < cmp_lo || i >= cmp_hi)) continue;
            if (mipsi_mem[i] != g_ref[i] && (i & ~3u) != last) {
                last = i & ~3u;
                u32 sw = (u32)g_snap[last] << 24 | g_snap[last + 1] << 16 | g_snap[last + 2] << 8 | g_snap[last + 3];
                u32 rw = (u32)g_ref[last] << 24 | g_ref[last + 1] << 16 | g_ref[last + 2] << 8 | g_ref[last + 3];
                u32 cw = (u32)mipsi_mem[last] << 24 | mipsi_mem[last + 1] << 16 | mipsi_mem[last + 2] << 8 | mipsi_mem[last + 3];
                printf("    %08X snap %08X ref %08X [%g] c %08X [%g]\n", 0x80000000u | last, sw, rw, U2F(rw), cw, U2F(cw));
                shown++;
            }
        }
    }
}

/* bytes that differ between a and b in [lo, hi), skipping identical 4 KB pages */
static long ndiff(const u8 *a, const u8 *b, u32 lo, u32 hi, u32 *first)
{
    long n = 0;
    for (u32 p = lo; p < hi;) {
        u32 e = (p | 0xFFFu) + 1; if (e > hi) e = hi;
        if (memcmp(a + p, b + p, e - p)) {
            for (u32 i = p; i < e; i++) if (a[i] != b[i]) { if (!n && first) *first = i; n++; }
        }
        p = e;
    }
    return n;
}

static int is_cond_branch(u32 w)
{
    u32 op = w >> 26, rt = (w >> 16) & 31;
    if (op == 1) return rt <= 3 || (rt >= 16 && rt <= 19);
    if (op == 4 && ((w >> 21) & 31) == 0 && rt == 0) return 0;
    if (op >= 4 && op <= 7) return 1;
    if (op >= 20 && op <= 23) return 1;
    if (op == 17 && ((w >> 21) & 31) == 8) return 1;
    return 0;
}
/* static scan: does the ROM code store outside the stack or call? */
static void scan_code(Target *t, int *stores, int *calls)
{
    *stores = *calls = 0;
    for (u32 a = t->addr; a < t->addr + t->size; a += 4) {
        u32 o = a & 0x1FFFFFFFu;
        u32 w = (u32)g_base[o] << 24 | g_base[o + 1] << 16 | g_base[o + 2] << 8 | g_base[o + 3];
        u32 op = w >> 26, rs = (w >> 21) & 31;
        if ((op == 0x28 || op == 0x29 || op == 0x2B || op == 0x39 || op == 0x3D) && rs != 29) (*stores)++;
        if (op == 3 || (op == 0 && (w & 63) == 9)) (*calls)++;
    }
}

static int coverage(Target *t, FILE *rep)
{
    int nb = 0, seen = 0, exec = 0, n = (int)(t->size / 4);
    for (int i = 0; i < n; i++) {
        if (t->cov[i] & 1) exec++;
        u32 o = (t->addr & 0x1FFFFFFFu) + 4 * (u32)i;
        u32 w = (u32)g_base[o] << 24 | (u32)g_base[o + 1] << 16 | (u32)g_base[o + 2] << 8 | g_base[o + 3];
        if (!is_cond_branch(w)) continue;
        nb++;
        int tk = (t->cov[i] & 2) != 0, nt = (t->cov[i] & 4) != 0;
        seen += tk + nt;
        if (rep && !(tk && nt))
            fprintf(rep, "%s 0x%08X %s\n", t->name, t->addr + 4 * (u32)i,
                    !(t->cov[i] & 1) ? "unexec" : !tk ? "never-taken" : "never-fallthrough");
    }
    double pct = nb ? 100.0 * seen / (2 * nb) : 100.0;
    printf("COVER %-16s 0x%08X branches %d outcomes %d/%d = %.1f%%  insns %d/%d\n", t->name, t->addr, nb, seen, 2 * nb,
           pct, exec, n);
    return pct >= 80.0;
}

static void getopt_kv(const char *tok, Case *k)
{
#define KV(key, field) if (!strncmp(tok, key "=", sizeof key)) { snprintf(k->field, sizeof k->field, "%s", tok + sizeof key); return; }
    KV("a", args) KV("cap", cap) KV("poke", poke) KV("ppoke", ppoke) KV("pokef", pokef) KV("ppokef", ppokef)
    KV("reg", reg) KV("preg", preg) KV("xfail", xfail) KV("rep", rep) KV("bits", bits) KV("spoke", spoke) KV("apoke", apoke) KV("abits", abits)
#undef KV
    fprintf(stderr, "unknown option %s\n", tok);
}

int main(int argc, char **argv)
{
    const char *cases = NULL, *only = NULL, *covrep = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) g_verbose = 1;
        else if (!strcmp(argv[i], "-D")) g_diag = 1;
        else if (!strcmp(argv[i], "-x")) g_stop_first = 1;   /* stop at the first FAIL (mutation runs) */
        else if (!strcmp(argv[i], "-f") && i + 1 < argc) only = argv[++i];
        else if (!strcmp(argv[i], "-c") && i + 1 < argc) covrep = argv[++i];
        else if (!strcmp(argv[i], "-m") && i + 1 < argc) {   /* IPA maps of ROM callees: "ADDR regs # .." */
            FILE *mf = fopen(argv[++i], "r");
            char ml[512];
            while (mf && fgets(ml, sizeof ml, mf)) {
                unsigned a; char map[200];
                char *h = strchr(ml, '#'); if (h) *h = 0;
                if (sscanf(ml, "%x %199s", &a, map) == 2) pp_set_ipa_map(0x80000000u | a, map);
            }
            if (mf) fclose(mf);
        }
        else cases = argv[i];
    }
    if (!cases) { fprintf(stderr, "usage: oracle_physai CASEFILE [-f NAME[,NAME]] [-v] [-D] [-c covreport]\n"); return 2; }
    g_snap = malloc(PP_MEM_SIZE); g_ref = malloc(PP_MEM_SIZE); g_base = malloc(GC_RDRAM_SIZE);
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem;
    pp_scratch = mipsi_mem + GC_RDRAM_SIZE;
    pp_sp = PP_STACK_TOP;
    pp_prefer_ports = 0;
    for (int i = 0; i < NT; i++) T[i].cov = calloc(T[i].size / 4, 1);
    FILE *f = fopen(cases, "r");
    if (!f) { perror(cases); return 2; }
    char line[16384]; int ln = 0;
    while (fgets(line, sizeof line, f)) {
        ln++;
        char *h = strchr(line, '#'); if (h) *h = 0;
        char *save = NULL;
        char *name = strtok_r(line, " \t\r\n", &save);
        if (!name) continue;
        char *dump = strtok_r(NULL, " \t\r\n", &save);
        if (!dump) continue;
        if (only) {
            char o[512]; snprintf(o, sizeof o, ",%s,", only);
            char nm[80]; snprintf(nm, sizeof nm, ",%s,", name);
            if (!strstr(o, nm)) continue;
        }
        Target *t = find(name);
        if (!t) { printf("FAIL unknown target %s line %d\n", name, ln); continue; }
        static Case k; memset(&k, 0, sizeof k);
        snprintf(k.dump, sizeof k.dump, "%s", dump);
        for (char *tok = strtok_r(NULL, " \t\r\n", &save); tok; tok = strtok_r(NULL, " \t\r\n", &save)) getopt_kv(tok, &k);
        case_run(t, &k, ln);
        if (g_stop_first && t->fail) { printf("FAIL (stopped at first failure)\n"); return 1; }
    }
    fclose(f);
    FILE *rep = covrep ? fopen(covrep, "w") : NULL;
    int bad = 0;
    for (int i = 0; i < NT; i++) {
        Target *t = &T[i];
        if (only) {
            char o[512]; snprintf(o, sizeof o, ",%s,", only);
            char nm[80]; snprintf(nm, sizeof nm, ",%s,", t->name);
            if (!strstr(o, nm)) continue;
        }
        int stores, calls; scan_code(t, &stores, &calls);
        int leaf_ret = t->ret != 'v' && stores == 0 && calls == 0 && t->rets_varied;
        const char *ev = t->fail ? "FAIL" : !t->pass ? "UNTESTED" : t->writes || leaf_ret ? "VALIDATED" : "VACUOUS";
        printf("%-9s %-16s 0x%08X  %d/%d identical, %d invalid, %d xfail, ROM wrote bytes in %d (sum %ld)%s\n", ev,
               t->name, t->addr, t->pass, t->pass + t->fail, t->invalid, t->xfail, t->writes, t->changed,
               leaf_ret ? " [leaf: return varies]" : "");
        coverage(t, rep);
        if (t->fail) bad = 1;
    }
    if (rep) fclose(rep);
    return bad;
}
