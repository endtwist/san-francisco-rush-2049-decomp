/* gamecore/ported/rt/oracle.c — ROM-vs-port differential oracle (docs/058,
 * gate rules docs/059). Validation build only. One driver for every case
 * source: wave 1 (test/cases.txt), the coverage passes (coverage/1,2,3: entry
 * captures, perturbed states, IPA maps, bounded loop differentials) and the
 * wave-2 batches (entry/capos/diros/entryos lines, poke=, os=1).
 *
 * Case lines (${ROOT} ${M64CTL} ${W2CAP} expanded from the environment;
 * everything after a '#' that starts a word is a comment):
 *   capture NAME DUMP PARENTHEX MAXHITS [SKIP] [opts]   ROM PARENT runs (zero args,
 *           or pregs=) in mipsi; every REAL entry of NAME is one differential
 *   capos   = capture with the libultra stub set (-s) active (also: os=1)
 *   direct NAME DUMP ARG... [opts]   ARG = int | f:FLOAT | d:DOUBLE | *ADDR (word at ADDR)
 *   diros   = direct with the stub set
 *   entry NAME DUMP REGS [opts]      DUMP = RDRAM captured at a real entry of NAME
 *           (emulator breakpoint), REGS = register file there ("rN hex", "fN hex", hi, lo)
 *   entryos = entry with the stub set
 *   loop NAME DUMP STOPHEX[/N] K [stub=HEX[/N][:V0]].. [poke=HEX:NBYTES:HEX].. [ARG..]
 *           bounded differential of a never-returning function (coverage/1 loopdiff):
 *           both sides answer the first K-1 entries of STOP with v0=0 and stop at the
 *           K-th; PASS = 8 MB identical + identical hooked-call sequence (addr, args)
 * opts (any order):
 *   args=MAP     capture/entry: C parameters read from these entry registers / sp+N
 *                (IPA); direct: REF receives argument i in that register / sp+N
 *   ipa=MAP      direct: same as args= (coverage/3 spelling)
 *   poke=OPS     state perturbation applied to the dump before the case, for REF and C:
 *                ADDR:VAL[:b|h|w|f] (coverage/3)  or  0xADDR:SIZE:VAL[:COUNT:STRIDE] (wave 2)
 *   pre=OPS      w:/h:/b:/f:ADDR:HEX — applied after load, before the parent runs
 *   patch=OPS    same ops; capture: applied at the target's entry; direct: after load
 *   regs=R:HEX,..  capture: perturb the target's entry registers (its real arguments)
 *   pregs=R:V,..   capture: seed the PARENT's entry registers / sp+N words
 *   stopat=ADDR:K  both sides stop at the K-th entry of ROM routine ADDR; RDRAM compared there
 *   inject=ADDR:V1:V2..  first N entries of ADDR (osRecvMesg) = "message Vi arrived", then stop;
 *                a value E = "queue still empty": that entry returns -1 and stores nothing (a NOBLOCK poll)
 *   recvpatch=K:b|h|w:ADDR:VAL,..  applied (both sides) when the K-th injected message is delivered: the
 *                result a DMA left in memory when its completion message arrives (SI / PI response bytes)
 *   ignore=ADDR:LEN,..   exclude RDRAM bytes holding the ADDRESS of a stack local
 *   ret=REG      REF's result is read from REG (e.g. t1) instead of v0: a ROM routine with a
 *                non-standard return register (inflate_io_wait 0x80004A10 returns in t1)
 *   logcall=ADDR/N,..  every entry of ROM routine ADDR (on both sides; it then runs normally) appends
 *                (ADDR, its first N argument words) to a call log in RDRAM (CALLLOG below), so the
 *                8 MB compare also compares calls whose effect is outside RDRAM (osWritebackDCache)
 *   stub=ADDR[/N][:V0],..  direct / entry lines: the ROM routine ADDR is replaced on both sides: it logs
 *                (ADDR | 1, its first N argument words) into the call log and returns V0 (hex) at once
 *                (a callee the oracle cannot run, e.g. a cartridge resource load; the callee is not under test)
 *   mmiolog=1    every KSEG1 (hardware register) store of REF, and every pp_mmio_note() of CAND,
 *                appends (address, value) to the same log: compares hardware-register writes
 *   With inject= / stopat=: both sides stopping at the stop point pass (RDRAM compared there); both
 *   returning normally (every injected message consumed, no further entry) pass on RDRAM + return
 *   value as usual (batch 16 lane A); one side stopping and the other returning is a FAIL.
 *   os=1         libultra stub set active (as capos/diros/entryos)
 *   spin=ADDR:SIZE:N[:VAL],..  a busy-wait ended by another thread: the value becomes VAL (0) at the
 *                N-th ROM read / at the port's pp_spin() call (docs/118; see spin_rdhook)
 *
 * One differential: REF = the ROM machine code of NAME in mipsi; CAND = the
 * ported C (pp_prefer_ports=0: callees outside its file run as ROM code).
 * REF's stack is moved into the scratch area; the caller's frame words the ROM
 * code can read (found per function from the ROM disassembly: o32 stack args,
 * IPA sp+N parameters, sp-relative reads past the frame; the whole 2 KB window
 * if the code takes the address of a caller-frame word) are replicated BEFORE
 * the snapshot, so REF and CAND start from identical memory.
 * PASS iff all 8 MB RDRAM are identical afterwards, the caller stack frames
 * (scratch from the end of the replicated window to the stack top: stack-local
 * outputs of captured calls) are identical (-K0 disables), the return value is
 * identical (v0 masked to the C width, f0, f0:f1) and neither side faulted.
 *
 * Evidence (docs/056 3.1 + docs/059): a function is VALIDATED only if some
 * valid differential had the ROM write >0 compared bytes, or it returns a value
 * that differs across differentials AND its ROM code has no non-stack store
 * (calls allowed since harvest10, docs/080). Otherwise every PASS is VACUOUS: reported, never counted as a pass.
 * Per function the report also carries the ROM-side coverage of REF runs
 * (conditional-branch outcomes, instructions) and the distinct dumps used.
 *
 * usage: oracle CASEFILE [-k known] [-a ipa_maps] [-A capture_maps] [-s os_stubs]
 *          [-z fninfo.tsv] [-r report.tsv] [-f NAME,..] [-x] [-n] [-v] [-q]
 *          [-K0] [-X] [-D] [-S] [-R FILE] [-C covdump]
 * exit: 0 iff no unexpected FAIL. */
#include "mipsi.h"
#include "pp_rt.h"
#include <math.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];

#define SX(v) ((uint64_t)(int64_t)(int32_t)(uint32_t)(v))
#define PHYS(v) ((uint32_t)(v) & 0x1FFFFFFFu)
#define WINDOW_WORDS 512                     /* 0x800: gap between caller sp and REF sp */
static uint8_t *g_snap, *g_ref;
static const PPPortInfo *g_info, *g_hand;
static int g_si;
static int g_nested, g_hits, g_skip, g_max, g_pass, g_fail, g_verbose, g_quiet;
static int g_xcheck, g_native, g_hpass, g_hfail, g_npass, g_nfail, g_invalid;
static int g_stackcmp = 1, g_exitfirst, g_ddump, g_sigs, g_lineno;
static uint64_t g_sigh;
static long g_changed_total;
static const char *g_case, *g_dumpbase;
static uint32_t g_cmp_lo, g_cmp_hi;           /* compared caller-stack window (phys), 0 = none */
static FILE *g_rset;                  /* -R: REF read/write sets + args (coverage/2 pert.py) */
#define RS_CAP 65536
static uint32_t rs_addr[RS_CAP]; static uint8_t rs_sz[RS_CAP], rs_fp[RS_CAP], rs_used[RS_CAP]; static int rs_n;
static void rs_hook(uint32_t phys, int sz, int fp)
{
    if (phys >= PP_MEM_SIZE || rs_n >= RS_CAP / 2) return;
    uint32_t h = (phys * 2654435761u) & (RS_CAP - 1);
    while (rs_used[h] && rs_addr[h] != phys) h = (h + 1) & (RS_CAP - 1);
    if (!rs_used[h]) { rs_used[h] = 1; rs_addr[h] = phys; rs_sz[h] = (uint8_t)sz; rs_fp[h] = (uint8_t)fp; rs_n++; }
}
/* spin=ADDR:SIZE:N[:VAL][,..] (final lane P, docs/118): a busy-wait on a value ANOTHER thread changes (the
 * gfx-task count 0x8002EB70, the load-busy byte 0x8011028C, ...). The single-threaded oracle models that thread:
 * REF: the SIZE-byte value at ADDR becomes VAL (default 0) at its N-th ROM read (read observer, called before the
 * load, so the N-th read sees VAL); CAND: the port's wait loop calls pp_spin() once per iteration (pp_rt.h) and the
 * hook writes the next not-yet-written entry at each call; ROM callees the port runs in mipsi see the same read
 * observer (an entry is written once per run, by whichever comes first). Both sides end with the same memory; N >= 3
 * makes the ROM take both outcomes of its wait-loop branches, as the threaded game does. Without spin= a reached wait
 * stays INVALID (REF: mipsi limit, CAND: pp_spin faults). Applied to the target's runs only (use direct lines). */
#define SPIN_MAX 4
static int g_nspin, g_spin_calls;
static uint32_t g_spin_a[SPIN_MAX], g_spin_v[SPIN_MAX]; static int g_spin_sz[SPIN_MAX], g_spin_n[SPIN_MAX], g_spin_rd[SPIN_MAX], g_spin_done[SPIN_MAX];
static void spin_set(int k)
{
    for (int j = 0; j < g_spin_sz[k]; j++) mipsi_mem[g_spin_a[k] + (uint32_t)j] = (uint8_t)(g_spin_v[k] >> (8 * (g_spin_sz[k] - 1 - j)));
}
static void ws_hook(uint32_t phys, int sz);
static void spin_rdhook(uint32_t phys, int sz, int fp)
{
    if (g_rset && mipsi_wr_hook == ws_hook) rs_hook(phys, sz, fp);   /* REF run with -R only */
    for (int k = 0; k < g_nspin; k++)
        if (!g_spin_done[k] && phys < g_spin_a[k] + (uint32_t)g_spin_sz[k] && phys + (uint32_t)sz > g_spin_a[k] &&
            ++g_spin_rd[k] == g_spin_n[k]) { g_spin_done[k] = 1; spin_set(k); }
}
static void spin_chook(void)
{
    if (++g_spin_calls > 1000) pp_fault("spin=: the wait does not end after the modelled thread wrote its value", 0);
    for (int k = 0; k < g_nspin; k++) if (!g_spin_done[k]) { g_spin_done[k] = 1; spin_set(k); return; }
}
static void spin_parse(const char *b)
{
    char t[512]; snprintf(t, sizeof t, "%s", b);
    char *sv = NULL;
    for (char *e = strtok_r(t, ",", &sv); e && g_nspin < SPIN_MAX; e = strtok_r(NULL, ",", &sv)) {
        unsigned a = 0, v = 0; int sz = 0, n = 0;
        if (sscanf(e, "%x:%d:%d:%x", &a, &sz, &n, &v) < 3 || (sz != 1 && sz != 2 && sz != 4) || n < 1) {
            fprintf(stderr, "oracle: bad spin= entry '%s'\n", e); exit(2); }
        g_spin_a[g_nspin] = a & 0x7FFFFF; g_spin_sz[g_nspin] = sz; g_spin_n[g_nspin] = n; g_spin_v[g_nspin++] = v;
    }
}
#define WS_CAP 16384
static uint32_t ws_addr[WS_CAP]; static uint8_t ws_used[WS_CAP]; static int ws_n;
static void ws_hook(uint32_t phys, int sz)
{
    (void)sz;
    if (phys >= PP_MEM_SIZE || ws_n >= WS_CAP / 2) return;
    phys &= ~3u;
    uint32_t h = (phys * 2654435761u) & (WS_CAP - 1);
    while (ws_used[h] && ws_addr[h] != phys) h = (h + 1) & (WS_CAP - 1);
    if (!ws_used[h]) { ws_used[h] = 1; ws_addr[h] = phys; ws_n++; }
}

static const char *GPR[32] = { "zero","at","v0","v1","a0","a1","a2","a3","t0","t1","t2","t3","t4","t5","t6","t7",
                               "s0","s1","s2","s3","s4","s5","s6","s7","t8","t9","k0","k1","gp","sp","fp","ra" };
static int gpr_index(const char *t) { for (int r = 0; r < 32; r++) if (!strcmp(t, GPR[r])) return r; return -1; }

/* ---- per-function static facts from the ROM code ------------------------- */
typedef struct {
    int done;
    uint32_t addr, size;          /* ROM byte range (fninfo or scan) */
    int sized;                    /* 1 = size from fninfo, 0 = scan */
    int frame;                    /* bytes of the function's own frame */
    int frame_rd;                 /* bytes of caller frame read at entry sp + [0, frame_rd) */
    int addr_taken;               /* caller-frame address escapes -> whole window */
    int words;                    /* caller-frame words replicated for REF */
    int stores, calls;            /* non-stack stores, calls (jal/jalr/bal/tail j) */
    int nbr, ninsn;               /* conditional branches, instructions */
    uint8_t *isbr, *cov;          /* per instruction: conditional branch?, coverage bits */
} FnStatic;

/* ---- per-function aggregate ---------------------------------------------- */
#define MAXDUMPS 64
typedef struct {
    int cases, nohit, skipped, pass, fail, hpass, hfail, npass, nfail, known, invalid;
    long refchg;                  /* compared bytes the ROM changed, summed */
    int wdiffs;                   /* valid differentials with >0 compared bytes written */
    int nret, ret_varies; uint64_t ret0;
    uint32_t dumps[MAXDUMPS]; int ndumps;
    char reason[200];
    char first_fail[240];
    FnStatic st;
} FnStat;
static FnStat *g_stat;
/* per-case known failures (known_failures.txt `NAME@TAG reason`, case line
 * option `xfail=TAG`, docs/059 sec. 8): a tagged line whose tag is listed runs
 * as usual but its differentials are not evidence; a disagreement there is
 * expected (for TAG NAN only if every differing word is a NaN on both sides);
 * an unlisted tag runs as an ordinary gating line. */
#define MAXXK 512
static char g_xk_key[MAXXK][160], g_xk_reason[MAXXK][240]; static int g_nxk;
static char g_xftag[64]; static int g_xf, g_nanonly;
static int g_xfexp, g_xfpass;
typedef struct { int exp, pass, lines; } XfStat;
static XfStat *g_xfs;
static int stat_index(const PPPortInfo *p)
{
    for (int i = 0; i < pp_registry_count; i++) if (pp_registry[i] == p) return i;
    return -1;
}

/* fninfo.tsv: ADDR SIZE NAME ... (tools/port/fninfo.py) */
static uint32_t *g_fa, *g_fs; static int g_nf;
static void load_fninfo(const char *path)
{
    FILE *f = path ? fopen(path, "r") : NULL;
    if (!f) return;
    char ln[512]; int cap = 0;
    while (fgets(ln, sizeof ln, f)) {
        unsigned a, s;
        if (ln[0] == '#' || sscanf(ln, "%x %u", &a, &s) != 2) continue;
        if (g_nf == cap) { cap = cap ? 2 * cap : 2048; g_fa = realloc(g_fa, cap * 4); g_fs = realloc(g_fs, cap * 4); }
        g_fa[g_nf] = a; g_fs[g_nf++] = s;
    }
    fclose(f);
}
static uint32_t fn_size(uint32_t a, int *sized)
{
    for (int i = 0; i < g_nf; i++) if (g_fa[i] == a) { *sized = 1; return g_fs[i]; }
    /* scan: stop at the first `jr ra` (+ delay slot) past every forward branch target */
    *sized = 0;
    uint32_t maxt = a;
    for (uint32_t pc = a; pc < a + 0x10000; pc += 4) {
        if (PHYS(pc) + 8 > GC_RDRAM_SIZE) return pc - a;
        uint32_t ins = pp_ld_u32(pc), op = ins >> 26, rt = (ins >> 16) & 31;
        int br = op == 4 || op == 5 || op == 6 || op == 7 || (op >= 0x14 && op <= 0x17) ||
                 (op == 1 && rt < 4) || (op == 0x11 && ((ins >> 21) & 31) == 8);
        if (br) { uint32_t t = pc + 4 + ((uint32_t)(int32_t)(int16_t)(ins & 0xFFFF) << 2); if (t > maxt) maxt = t; }
        if (ins == 0x03E00008u && pc >= maxt) return pc + 8 - a;
    }
    return 0x10000;
}

static void analyze(FnStatic *st, uint32_t addr)
{
    if (st->done) return;
    st->done = 1;
    st->addr = addr;
    st->size = fn_size(addr, &st->sized);
    if (PHYS(addr) + st->size > GC_RDRAM_SIZE) st->size = GC_RDRAM_SIZE - PHYS(addr);
    st->ninsn = (int)(st->size / 4);
    st->isbr = calloc((size_t)st->ninsn + 1, 1);
    st->cov = calloc((size_t)st->ninsn + 1, 1);
    int frame = 0;
    /* frame-derived base registers (final lane P, docs/118): a callee-saved register (s0..s7, fp) whose every
     * write in the function is `addiu r, sp, imm` (the address of a frame slot) or the reload of its own save
     * slot (`lw r, k(sp)` with the prologue's `sw r, k(sp)`) only ever holds a stack address while the function
     * runs, so a store through it is a stack store, like one through sp (string_copy_format copies its name into
     * a frame buffer through s5 = sp + 68). Calls preserve callee-saved registers. */
    int fbase[32] = {0}, fbad[32] = {0}, fsave[32];
    for (int r = 0; r < 32; r++) fsave[r] = -1;
    for (int k = 0; k < st->ninsn; k++) {
        uint32_t ins = pp_ld_u32(addr + 4 * (uint32_t)k), op = ins >> 26, rs = (ins >> 21) & 31, rt = (ins >> 16) & 31;
        if ((op == 0x2B || op == 0x3F) && rs == 29 && fsave[rt] < 0) fsave[rt] = (int16_t)(ins & 0xFFFF);
    }
    for (int k = 0; k < st->ninsn; k++) {
        uint32_t ins = pp_ld_u32(addr + 4 * (uint32_t)k), op = ins >> 26, rs = (ins >> 21) & 31, rt = (ins >> 16) & 31,
                 rd = (ins >> 11) & 31, fn = ins & 63;
        int dst = -1, ok = 0;
        if (op == 0) { if (fn != 0x08 && !(fn >= 0x18 && fn <= 0x1F) && fn != 0x11 && fn != 0x13 && fn != 0x0C && fn != 0x0D && fn != 0x0F) dst = (int)rd; }
        else if (op >= 0x08 && op <= 0x0F) { dst = (int)rt; ok = (op == 0x09 || op == 0x08 || op == 0x19) && rs == 29; }
        else if ((op >= 0x20 && op <= 0x27) || op == 0x37 || op == 0x1A || op == 0x1B) {
            dst = (int)rt; ok = (op == 0x23 || op == 0x37) && rs == 29 && fsave[rt] == (int16_t)(ins & 0xFFFF); }
        else if (op == 0x19) { dst = (int)rt; ok = rs == 29; }
        else if (op == 0x11 && (rs == 0 || rs == 1 || rs == 2)) dst = (int)rt;
        else if (op == 0x03) dst = 31;
        if (dst > 0) { if (ok && !(op >= 0x20)) fbase[dst] = 1; if (!ok) fbad[dst] = 1; }
    }
    for (int r = 0; r < 32; r++) if (!((r >= 16 && r <= 23) || r == 30) || fbad[r]) fbase[r] = 0;
    for (int k = 0; k < st->ninsn; k++) {
        uint32_t pc = addr + 4 * (uint32_t)k, ins = pp_ld_u32(pc);
        uint32_t op = ins >> 26, rs = (ins >> 21) & 31, rt = (ins >> 16) & 31, rd = (ins >> 11) & 31, fn = ins & 63;
        int32_t simm = (int16_t)(ins & 0xFFFF);
        if ((op == 0x09 || op == 0x08 || op == 0x19) && rs == 29 && rt == 29) {
            if (simm < 0 && frame == 0) frame = -simm;
            continue;
        }
        int ldw = 0, stw = 0;
        switch (op) {
        case 0x20: case 0x24: ldw = 1; break;                    /* lb lbu */
        case 0x21: case 0x25: ldw = 2; break;                    /* lh lhu */
        case 0x22: case 0x23: case 0x26: case 0x27: case 0x30: case 0x31: ldw = 4; break;
        case 0x1A: case 0x1B: case 0x35: case 0x37: ldw = 8; break;
        case 0x28: stw = 1; break;
        case 0x29: stw = 2; break;
        case 0x2A: case 0x2B: case 0x2E: case 0x38: case 0x39: stw = 4; break;
        case 0x2C: case 0x2D: case 0x3D: case 0x3F: stw = 8; break;
        }
        if (ldw && rs == 29) { int off = simm - frame; if (off >= 0 && off + ldw > st->frame_rd) st->frame_rd = off + ldw; }
        if (stw && rs != 29 && !fbase[rs]) st->stores++;
        if ((op == 0x09 || op == 0x08 || op == 0x19) && rs == 29 && rt != 29 && simm - frame >= 0) st->addr_taken = 1;
        if (op == 0 && (fn == 0x21 || fn == 0x25 || fn == 0x2D || fn == 0x20) && (rs == 29 || rt == 29) && rd != 29) st->addr_taken = 1;
        if (op == 0x03 || (op == 0 && fn == 0x09) || (op == 1 && (rt == 0x10 || rt == 0x11))) st->calls++;
        if (op == 0x02) { uint32_t t = (pc & 0xF0000000u) | ((ins & 0x3FFFFFF) << 2); if (t < addr || t >= addr + st->size) st->calls++; }
        int cbr = 0;
        if ((op == 4 || op == 0x14 || op == 5 || op == 0x15) && rs != rt) cbr = 1;
        if ((op == 6 || op == 7 || op == 0x16 || op == 0x17) && rs != 0) cbr = 1;
        if (op == 1 && rt < 4 && rs != 0) cbr = 1;
        if (op == 1 && (rt == 0x10 || rt == 0x11) && rs != 0) cbr = 1;
        if (op == 0x11 && rs == 8) cbr = 1;
        if (cbr) { st->isbr[k] = 1; st->nbr++; }
    }
    st->frame = frame;
    int w = (st->frame_rd + 3) / 4;
    if (w < 16) w = 16;
    if (st->addr_taken || w > WINDOW_WORDS) w = WINDOW_WORDS;
    st->words = w;
}

static uint8_t *load_dump(const char *path)
{
    static char last[1024];
    static uint8_t *cache;
    if (cache && !strcmp(last, path)) return cache;
    gzFile f = gzopen(path, "rb");
    if (!f) return NULL;
    uint8_t *m = calloc(1, PP_MEM_SIZE);
    int n = gzread(f, m, GC_RDRAM_SIZE);
    gzclose(f);
    if (n != (int)GC_RDRAM_SIZE) { free(m); return NULL; }
    /* auto-detect word-swapped mupen dumps by the boot entry word */
    if (!(m[0x400] == 0x3C && m[0x401] == 0x08)) gc_deswap_words(m, GC_RDRAM_SIZE);
    free(cache);
    cache = m;
    snprintf(last, sizeof last, "%s", path);
    return m;
}

/* collect the target's args from a CPU at function entry (o32) */
static void args_from_cpu(const MipsCpu *c, const char *sig, PPArg *a)
{
    int slot = 0, nf = 0, fp_ok = 1;
    uint32_t sp = (uint32_t)c->r[29];
    for (int i = 0; sig[i]; i++) {
        char k = sig[i];
        a[i].k = k;
        if (k == 'd' || k == 'l') slot = (slot + 1) & ~1;
        if ((k == 'f' || k == 'd') && fp_ok && nf < 2) {
            int fr = 12 + 2 * nf;
            if (k == 'f') memcpy(&a[i].v.f, &c->f[fr], 4);
            else { uint64_t u = (uint64_t)c->f[fr + 1] << 32 | c->f[fr]; memcpy(&a[i].v.d, &u, 8); }
            nf++; slot += k == 'd' ? 2 : 1;
            continue;
        }
        fp_ok = 0;
        uint32_t w[2];
        int nw = (k == 'd' || k == 'l') ? 2 : 1;
        for (int j = 0; j < nw; j++, slot++)
            w[j] = slot < 4 ? (uint32_t)c->r[4 + slot] : pp_ld_u32(sp + 4 * slot);
        if (k == 'i') a[i].v.i = w[0];
        else if (k == 'f') memcpy(&a[i].v.f, &w[0], 4);
        else { uint64_t u = (uint64_t)w[0] << 32 | w[1];
               if (k == 'd') memcpy(&a[i].v.d, &u, 8); else a[i].v.l = u; }
    }
    /* docs/073 sec. 5: the words after the signature, as the ROM caller placed
     * them (a vararg callee walks them: text_printf 0x800BE9E8, sprintf
     * 0x800B4360): o32 slots continue in a0..a3, then the caller's outgoing
     * area at sp+16.. Every remaining PPArg is filled ('i' words; a slot past
     * the mirror + scratch stack reads 0), so a port never reads an
     * uninitialised argument. */
    int i = (int)strlen(sig);
    for (; i < PP_MAXARGS; i++, slot++) {
        uint32_t v = 0, at = sp + 4u * (uint32_t)slot;
        if (slot < 4) v = (uint32_t)c->r[4 + slot];
        else if ((at >> 29) == 4 && (at & 0x1FFFFFFFu) + 4 <= PP_MEM_SIZE) v = pp_ld_u32(at);   /* RDRAM or the oracle's stack */
        a[i].k = 'i'; a[i].v.i = v;
    }
}

/* o32 placement for a direct call; register args also go to their home slots
 * (IPA functions such as func_800DD0C0 read their parameters from sp+0/sp+4).
 * Returns the number of stack words used. */
static int g_nargs = -1;   /* direct line: the number of arguments it gives (>= the signature: varargs) */
static int cpu_from_args(MipsCpu *c, const char *sig, const PPArg *a)
{
    int slot = 0, nf = 0, fp_ok = 1;
    uint32_t sp = (uint32_t)c->r[29];
    int ns = (int)strlen(sig), n = g_nargs > ns ? g_nargs : ns;
    if (n > PP_MAXARGS) n = PP_MAXARGS;
    for (int i = 0; i < n; i++) {
        char k = i < ns ? sig[i] : (a[i].k == 'f' ? 'i' : a[i].k);   /* variadic float = its word */
        if (k == 'd' || k == 'l') slot = (slot + 1) & ~1;
        if ((k == 'f' || k == 'd') && fp_ok && nf < 2) {
            int fr = 12 + 2 * nf;
            if (k == 'f') memcpy(&c->f[fr], &a[i].v.f, 4);
            else { uint64_t u; memcpy(&u, &a[i].v.d, 8); c->f[fr] = (uint32_t)u; c->f[fr + 1] = (uint32_t)(u >> 32); }
            nf++; slot += k == 'd' ? 2 : 1;
            continue;
        }
        fp_ok = 0;
        uint32_t w[2]; int nw = 1;
        if (k == 'i') w[0] = a[i].v.i;
        else if (k == 'f') memcpy(&w[0], &a[i].v.f, 4);
        else { uint64_t u; if (k == 'd') memcpy(&u, &a[i].v.d, 8); else u = a[i].v.l;
               w[0] = (uint32_t)(u >> 32); w[1] = (uint32_t)u; nw = 2; }
        for (int j = 0; j < nw; j++, slot++) {
            if (slot < 4) c->r[4 + slot] = SX(w[j]);
            pp_st_u32(sp + 4 * slot, w[j]);
        }
    }
    return slot;
}

/* ---- per-line options ----------------------------------------------------- */
static char g_argmap[256];
typedef struct { char k; uint32_t a; uint32_t v; } POp;
#define MAXPOPS 1024                /* batch 16: was 64, and longer lists were cut silently */
static POp g_pops[MAXPOPS], g_pre[MAXPOPS];
static int g_npops, g_npre;
static char g_regs[512], g_pregs[512];
/* ignore= ranges: tools/harvest/feed.py merges duplicates; more than ORACLE_MAX_IGN (or an
 * ignore= value longer than the option buffer) is a hard error, never a silent truncation */
#define ORACLE_MAX_IGN 64
static uint32_t g_ign_a[ORACLE_MAX_IGN], g_ign_n[ORACLE_MAX_IGN]; static int g_nign;
static uint32_t g_stop_addr; static int g_stop_k, g_stop_n, g_stopped;
#define MAXINJ 256                  /* batch 16 lane A: was 32 (a longer inject= list was cut silently) */
static uint32_t g_inj_v[MAXINJ]; static int g_inj_n, g_inj_empty[MAXINJ];
#define MAXRP 64
static POp g_rp_op[MAXRP]; static int g_rp_k[MAXRP], g_nrp;  /* recvpatch=K:k:ADDR:VAL,.. */
static void apply_ops(const POp *ops, int n);
static int g_ret_reg = 2, g_ref_stopped;          /* ret=REG; REF reached the stop point */
#define MAXLC 8
static uint32_t g_lc_addr[MAXLC]; static int g_lc_n[MAXLC], g_nlc, g_mmiolog;
/* call / MMIO log (logcall=, mmiolog=): 32-byte entries from CALLLOG, count word at CALLLOG - 4,
 * in a page that is zero in every archived dump (the same page oracle_boot.c uses); a case whose
 * dump has data there is skipped, never silently compared */
#define CALLLOG 0x807FC000u
#define CALLLOG_MAX 0x1FFu
static void log_entry(uint32_t tag, const uint32_t *w, int n)
{
    uint32_t k = pp_ld_u32(CALLLOG - 4);
    if (k >= CALLLOG_MAX) return;
    uint32_t e = CALLLOG + 32u * k;
    pp_st_u32(e, tag);
    for (int i = 0; i < n && i < 7; i++) pp_st_u32(e + 4 + 4 * (uint32_t)i, w[i]);
    pp_st_u32(CALLLOG - 4, k + 1);
}
static int log_page_clear(void)
{
    for (uint32_t a = CALLLOG - 4; a < CALLLOG + 32u * CALLLOG_MAX; a += 4) if (pp_ld_u32(a)) return 0;
    return 1;
}
static int lc_hook(MipsCpu *c, uint32_t addr, void *u)
{
    int n = g_lc_n[(int)(intptr_t)u]; uint32_t w[7];
    for (int i = 0; i < n && i < 7; i++)
        w[i] = i < 4 ? (uint32_t)c->r[4 + i] : pp_ld_u32((uint32_t)c->r[29] + 16 + 4 * (uint32_t)(i - 4));
    log_entry(addr, w, n);
    return 0;                                     /* the routine itself still runs */
}
static uint32_t g_st_addr[MAXLC], g_st_v0[MAXLC]; static int g_st_n[MAXLC], g_nst;   /* stub=ADDR[/N][:V0],.. */
static int st_hook(MipsCpu *c, uint32_t addr, void *u)
{
    int k = (int)(intptr_t)u, n = g_st_n[k]; uint32_t w[7];
    for (int i = 0; i < n && i < 7; i++)
        w[i] = i < 4 ? (uint32_t)c->r[4 + i] : pp_ld_u32((uint32_t)c->r[29] + 16 + 4 * (uint32_t)(i - 4));
    log_entry(addr | 1u, w, n);
    c->r[2] = SX(g_st_v0[k]); c->r[3] = 0;
    return 1;                                     /* replaced: returns at once with v0 = V0 */
}
static int g_mmio_on;
static void mmio_hook(uint32_t vaddr, int sz, uint32_t v)
{
    uint32_t w[2] = { (uint32_t)sz, v };
    if (g_mmio_on) log_entry(vaddr, w, 2);
}
/* CAND side of mmiolog=: a port that models a hardware-register store calls this (weak no-op outside the oracle) */
void pp_mmio_note(uint32_t vaddr, uint32_t v)
{
    uint32_t w[2] = { 4, v };
    if (g_mmio_on) log_entry(vaddr, w, 2);
}
static uint32_t g_os_stubs[256]; static int g_nos;
static uint32_t g_cap_addr[256]; static char g_cap_map[256][200]; static int g_ncap;

static int opt(const char *line, const char *key, char *out, size_t cap)
{
    const char *p = line;
    size_t kl = strlen(key);
    while ((p = strstr(p, key))) {
        if (p == line || p[-1] == ' ' || p[-1] == '\t') {
            char fmt[16]; snprintf(fmt, sizeof fmt, "%%%zus", cap - 1);
            out[0] = 0; sscanf(p + kl, fmt, out);
            return 1;
        }
        p += kl;
    }
    out[0] = 0;
    return 0;
}
static int parse_ops(const char *line, const char *key, POp *ops)
{
    static char buf[65536]; int n = 0;
    if (!opt(line, key, buf, sizeof buf)) return 0;
    /* batch 16 (docs/108): a list that does not fit used to be cut silently, so the case tested another state */
    if (strlen(buf) >= sizeof buf - 1) { fprintf(stderr, "oracle: %s list longer than %zu chars: %.80s...\n", key, sizeof buf - 1, line); exit(2); }
    char *save = NULL;
    char *tok;
    for (tok = strtok_r(buf, ",", &save); tok && n < MAXPOPS; tok = strtok_r(NULL, ",", &save)) {
        POp o; o.k = tok[0];
        char *q = strchr(tok, ':'); if (!q) continue;
        o.a = (uint32_t)strtoul(q + 1, &q, 16); if (*q != ':') continue;
        if (o.k == 'f') { float f = strtof(q + 1, 0); memcpy(&o.v, &f, 4); o.k = 'w'; }
        else o.v = (uint32_t)strtoul(q + 1, 0, 16);
        ops[n++] = o;
    }
    if (tok) { fprintf(stderr, "oracle: %s has more than %d edits: %.80s...\n", key, MAXPOPS, line); exit(2); }
    return n;
}
static void apply_ops(const POp *ops, int n)
{
    for (int i = 0; i < n; i++) {
        const POp *o = &ops[i];
        if (o->k == 'w') pp_st_u32(o->a, o->v);
        else if (o->k == 'h') pp_st_u16(o->a, (uint16_t)o->v);
        else if (o->k == 'b') pp_st_u8(o->a, (uint8_t)o->v);
    }
}
/* poke=: coverage/3 ADDR:VAL[:b|h|w|f]  or  wave-2 0xADDR:SIZE:VAL[:COUNT:STRIDE] */
static void apply_poke(const char *line)
{
    static char buf[65536];
    if (!opt(line, "poke=", buf, sizeof buf)) return;
    if (strlen(buf) >= sizeof buf - 1) { fprintf(stderr, "oracle: poke= list longer than %zu chars: %.80s...\n", sizeof buf - 1, line); exit(2); }
    char *save = NULL;
    for (char *t = strtok_r(buf, ",", &save); t; t = strtok_r(NULL, ",", &save)) {
        char f[5][64]; int nf = 0;
        char tmp[256]; snprintf(tmp, sizeof tmp, "%s", t);
        char *s2 = NULL;
        for (char *x = strtok_r(tmp, ":", &s2); x && nf < 5; x = strtok_r(NULL, ":", &s2)) snprintf(f[nf++], 64, "%s", x);
        if (nf < 2) continue;
        int wave2 = nf >= 3 && !(f[2][1] == 0 && strchr("bhwf", f[2][0]));
        if (!wave2) {
            uint32_t a = (uint32_t)strtoul(f[0], 0, 16);
            char k = nf >= 3 ? f[2][0] : 'w';
            if (k == 'f') { float fv = strtof(f[1], 0); uint32_t u; memcpy(&u, &fv, 4); pp_st_u32(a, u); }
            else { uint32_t v = (uint32_t)strtoul(f[1], 0, 0);
                   if (k == 'b') pp_st_u8(a, (uint8_t)v); else if (k == 'h') pp_st_u16(a, (uint16_t)v); else pp_st_u32(a, v); }
        } else {
            unsigned long ad = strtoul(f[0], 0, 0); int sz = (int)strtol(f[1], 0, 0);
            unsigned long v = strtoul(f[2], 0, 0), cnt = nf >= 4 ? strtoul(f[3], 0, 0) : 1, stride = nf >= 5 ? strtoul(f[4], 0, 0) : 0;
            for (unsigned long k = 0; k < cnt; k++, ad += stride) {
                if (sz == 1) pp_st_u8((uint32_t)ad, (u8)v); else if (sz == 2) pp_st_u16((uint32_t)ad, (u16)v);
                else pp_st_u32((uint32_t)ad, (u32)v);
            }
        }
    }
}
static int ignored(uint32_t phys)
{
    for (int k = 0; k < g_nign; k++) if (phys - g_ign_a[k] < g_ign_n[k]) return 1;
    return 0;
}
static int os_stub_hook(MipsCpu *c, uint32_t a, void *u) { (void)a; (void)u; c->r[2] = 0; return 1; }
static void install_os_stubs(void) { for (int i = 0; i < g_nos; i++) mipsi_set_hook(g_os_stubs[i], os_stub_hook, NULL); }

static int stop_hook(MipsCpu *c, uint32_t addr, void *u)
{
    (void)addr; (void)u;
    for (int i = 0; i < g_nrp; i++)        /* recvpatch=: the hardware result that arrives with message K */
        if (g_rp_k[i] == g_stop_n + 1 && g_stop_n < g_inj_n) apply_ops(&g_rp_op[i], 1);
    if (g_stop_n < g_inj_n) {          /* inject=: emulate a message arriving */
        if (g_inj_empty[g_stop_n]) {   /* E: the queue is still empty (OS_MESG_NOBLOCK returns -1, nothing stored) */
            c->r[2] = SX(0xFFFFFFFFu); g_stop_n++;
            return 1;
        }
        uint32_t a1 = (uint32_t)c->r[5];
        if (a1) pp_st_u32(a1, g_inj_v[g_stop_n]);
        c->r[2] = 0; g_stop_n++;
        return 1;
    }
    if (++g_stop_n - g_inj_n >= g_stop_k) { g_stopped = 1; return 2; }
    return 0;
}
static void stop_arm(void)
{
    g_stop_n = 0; g_stopped = 0;
    for (int i = 0; i < g_nlc; i++) mipsi_set_hook(g_lc_addr[i], lc_hook, (void *)(intptr_t)i);
    for (int i = 0; i < g_nst; i++) mipsi_set_hook(g_st_addr[i], st_hook, (void *)(intptr_t)i);
    g_mmio_on = g_mmiolog;
    mipsi_mmio_wr_hook = g_mmiolog ? mmio_hook : NULL;
    if (g_stop_addr) mipsi_set_hook(g_stop_addr, stop_hook, NULL);
}

/* direct case with args=MAP: place C argument i where the ROM expects it */
static int ipa_place(MipsCpu *c, const char *sig, const PPArg *a)
{
    char buf[256]; snprintf(buf, sizeof buf, "%s", g_argmap);
    char *save = NULL; int i = 0, maxoff = 0;
    for (char *tok = strtok_r(buf, ",", &save); tok && sig[i]; tok = strtok_r(NULL, ",", &save), i++) {
        uint32_t w; if (sig[i] == 'f') memcpy(&w, &a[i].v.f, 4); else w = a[i].v.i;
        if (!strncmp(tok, "k:", 2) || !strncmp(tok, "kf:", 3)) continue;
        if (!strncmp(tok, "sp+", 3)) { int o = (int)strtoul(tok + 3, 0, 0); pp_st_u32((uint32_t)c->r[29] + o, w);
                                       if (o + 4 > maxoff) maxoff = o + 4; continue; }
        if (tok[0] == 'f' && tok[1] >= '0' && tok[1] <= '9') { c->f[atoi(tok + 1)] = w; continue; }
        int r = gpr_index(tok); if (r > 0) c->r[r] = SX(w);
    }
    return maxoff;
}

/* IPA argument map for captured/entry calls: one per C parameter: GPR name,
 * f0..f31, sp+N (word at entry sp+N), k:INT, kf:FLOAT */
static void args_from_map(const MipsCpu *c, const char *sig, PPArg *a)
{
    char buf[256]; snprintf(buf, sizeof buf, "%s", g_argmap);
    int i = 0; char *save = NULL;
    for (char *tok = strtok_r(buf, ",", &save); tok && sig[i]; tok = strtok_r(NULL, ",", &save), i++) {
        uint32_t w = 0; int isf = 0; float fv = 0;
        if (!strncmp(tok, "sp+", 3)) w = pp_ld_u32((uint32_t)c->r[29] + (uint32_t)strtoul(tok + 3, 0, 0));
        else if (!strncmp(tok, "kf:", 3)) { fv = strtof(tok + 3, 0); isf = 1; }
        else if (!strncmp(tok, "k:", 2)) w = (uint32_t)strtoll(tok + 2, 0, 0);
        else if (tok[0] == 'f' && tok[1] >= '0' && tok[1] <= '9') { w = c->f[atoi(tok + 1)]; }
        else { int r = gpr_index(tok); if (r >= 0) w = (uint32_t)c->r[r]; }
        a[i].k = sig[i];
        if (sig[i] == 'f') { if (isf) a[i].v.f = fv; else memcpy(&a[i].v.f, &w, 4); }
        else a[i].v.i = isf ? (uint32_t)fv : w;
    }
}

/* run one C implementation from the snapshot; compare with REF */
static int run_c(const PPPortInfo *impl, const PPArg *args, uint32_t sp, const MipsCpu *r,
                 long *ndiff_out, uint32_t *first_out, int *cfault_out, int *retok_out)
{
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    pp_sp = sp;
    stop_arm();
    jmp_buf jb;
    PPRet cr;
    memset(&cr, 0, sizeof cr);
    int cfault = 0;
    pp_fault_jmp = &jb;
    pp_port_reset();
    if (g_nargs > (int)strlen(impl->sig)) pp_call_nargs = g_nargs;   /* direct line with variadic words */
    g_spin_calls = 0; memset(g_spin_done, 0, sizeof g_spin_done); memset(g_spin_rd, 0, sizeof g_spin_rd);
    pp_spin_hook = g_nspin ? spin_chook : NULL;
    if (g_nspin) mipsi_rd_hook = spin_rdhook;
    if (setjmp(jb) == 0) cr = pp_run_port(impl, args);
    else cfault = 1;
    pp_spin_hook = NULL;
    if (g_nspin) mipsi_rd_hook = NULL;
    pp_fault_jmp = NULL;
    int c_stopped = g_stopped;
    if (g_stop_addr && c_stopped && cfault) cfault = 0;   /* reached the stop point */
    long ndiff = 0; uint32_t first = 0;
    for (uint32_t i = 0; i < GC_RDRAM_SIZE; i++)
        if (mipsi_mem[i] != g_ref[i] && !ignored(i)) { if (!ndiff) first = i; ndiff++; }
    for (uint32_t i = g_cmp_lo; i < g_cmp_hi; i++)
        if (mipsi_mem[i] != g_ref[i]) { if (!ndiff) first = i; ndiff++; }
    /* NaN-only: every differing aligned word is an f32 NaN in both REF and
     * CAND (only the NaN encoding differs). Used by xfail=NAN case lines: an
     * R4300 traps (Unimplemented Operation) on NaN/denormal operands, so the
     * NaN bit pattern a host-float emulation and a host-float port produce is
     * not ROM behaviour either side models (docs/059 sec. 8). */
    g_nanonly = ndiff > 0;
    if (ndiff) {
        uint32_t lastw = 0xFFFFFFFFu;
        for (uint32_t i = 0; i < PP_MEM_SIZE && g_nanonly; i++) {
            if (mipsi_mem[i] == g_ref[i] || (i < GC_RDRAM_SIZE ? ignored(i) : !(i >= g_cmp_lo && i < g_cmp_hi))) continue;
            uint32_t w = i & ~3u; if (w == lastw) continue; lastw = w;
            uint32_t a = (uint32_t)g_ref[w] << 24 | g_ref[w + 1] << 16 | g_ref[w + 2] << 8 | g_ref[w + 3];
            uint32_t b = (uint32_t)mipsi_mem[w] << 24 | mipsi_mem[w + 1] << 16 | mipsi_mem[w + 2] << 8 | mipsi_mem[w + 3];
            if (!((a & 0x7F800000u) == 0x7F800000u && (a & 0x7FFFFFu) && (b & 0x7F800000u) == 0x7F800000u && (b & 0x7FFFFFu)))
                g_nanonly = 0;
        }
    }
    int retok = 1;
    if (g_info->ret == 'i') {
        uint32_t m = g_info->rbits == 32 ? 0xFFFFFFFFu : ((1u << g_info->rbits) - 1);
        retok = (((uint32_t)r->r[g_ret_reg] ^ cr.i) & m) == 0;
    } else if (g_info->ret == 'f') { uint32_t v; memcpy(&v, &cr.f, 4); retok = r->f[0] == v;
        if (!retok && isnan(cr.f) && (r->f[0] & 0x7F800000u) == 0x7F800000u && (r->f[0] & 0x7FFFFFu)) { if (!ndiff) g_nanonly = 1; }
        else if (!retok) g_nanonly = 0; }
    else if (g_info->ret == 'd') { uint64_t u = (uint64_t)r->f[1] << 32 | r->f[0], v; memcpy(&v, &cr.d, 8); retok = u == v; }
    if (!retok && g_info->ret != 'f') g_nanonly = 0;
    if (g_stop_addr) {     /* stopped mid-function: no return value; both must stop */
        if (c_stopped && g_ref_stopped) retok = 1;
        else if (!c_stopped && g_ref_stopped) { cfault = 1; snprintf(pp_fault_msg, sizeof pp_fault_msg, "CAND returned before stopat"); }
        else if (c_stopped && !g_ref_stopped) { cfault = 1; snprintf(pp_fault_msg, sizeof pp_fault_msg, "CAND stopped at stopat, REF returned"); }
        /* neither stopped: both returned normally after the injected messages: RDRAM + return compared */
    }
    g_mmio_on = 0; mipsi_mmio_wr_hook = NULL;
    if (g_ddump && ndiff) {
        int shown = 0;
        printf("    sp %08X diffs (addr snap/REF/CAND):", sp);
        for (uint32_t i = 0; i < PP_MEM_SIZE && shown < 16; i++)
            if (mipsi_mem[i] != g_ref[i] && (i < GC_RDRAM_SIZE ? !ignored(i) : (i >= g_cmp_lo && i < g_cmp_hi)))
                { printf(" %08X:%02X/%02X/%02X", 0x80000000u | i, g_snap[i], g_ref[i], mipsi_mem[i]); shown++; }
        printf("\n");
        /* the same as aligned words with their float reading (diagnosis: NaN
         * encodings, saturations, sign) */
        uint32_t lastw = 0xFFFFFFFFu; shown = 0;
        printf("    words (addr snap/REF/CAND as hex[float]):");
        for (uint32_t i = 0; i < PP_MEM_SIZE && shown < 8; i++)
            if (mipsi_mem[i] != g_ref[i] && (i < GC_RDRAM_SIZE ? !ignored(i) : (i >= g_cmp_lo && i < g_cmp_hi)) && (i & ~3u) != lastw) {
                uint32_t w = lastw = i & ~3u, v[3]; const uint8_t *m[3] = { g_snap, g_ref, mipsi_mem };
                for (int k = 0; k < 3; k++) v[k] = (uint32_t)m[k][w] << 24 | m[k][w + 1] << 16 | m[k][w + 2] << 8 | m[k][w + 3];
                printf(" %08X:", 0x80000000u | w);
                for (int k = 0; k < 3; k++) { float f; memcpy(&f, &v[k], 4); printf("%s%08X[%g]", k ? "/" : "", v[k], f); }
                shown++;
            }
        printf("\n");
    }
    if (g_ddump && !retok)
        printf("    ret REF r%d=%08X f0=%08X  CAND i=%08X\n", g_ret_reg, (uint32_t)r->r[g_ret_reg], r->f[0], cr.i);
    *ndiff_out = ndiff; *first_out = first; *cfault_out = cfault; *retok_out = retok;
    return !cfault && ndiff == 0 && retok;
}

static void note_dump(FnStat *s)
{
    uint32_t h = 2166136261u;
    for (const char *p = g_dumpbase; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
    for (int i = 0; i < s->ndumps; i++) if (s->dumps[i] == h) return;
    if (s->ndumps < MAXDUMPS) s->dumps[s->ndumps++] = h;
}

/* evidence of one valid differential */
static void note_evidence(FnStat *s, long written, const MipsCpu *r, int has_ret)
{
    s->refchg += written;
    if (written > 0) s->wdiffs++;
    note_dump(s);
    if (!has_ret || g_info->ret == 'v') return;
    uint64_t v;
    if (g_info->ret == 'i') {
        uint32_t m = g_info->rbits == 32 ? 0xFFFFFFFFu : ((1u << g_info->rbits) - 1);
        v = (uint32_t)r->r[g_ret_reg] & m;
    } else if (g_info->ret == 'f') v = r->f[0];
    else v = (uint64_t)r->f[1] << 32 | r->f[0];
    if (s->nret == 0) s->ret0 = v; else if (v != s->ret0) s->ret_varies = 1;
    s->nret++;
}

/* one differential from the current memory state. `entry` (may be NULL) is the
 * CPU at the target's entry for captured/entry calls: its full register file is
 * given to REF (covers IPA-passed registers too). */
static void differential(const MipsCpu *entry, const PPArg *args, uint32_t below_sp)
{
    char what[200];
    snprintf(what, sizeof what, "%s #%d", g_case, g_hits);
    FnStat *s = &g_stat[g_si];
    analyze(&s->st, g_info->addr);
    uint32_t sp = (below_sp - 0x800) & ~7u;
    MipsCpu r;
    if (entry) r = *entry; else mipsi_init(&r);
    r.r[29] = SX(sp);
    r.icount = 0;
    /* REF stack setup happens BEFORE the snapshot, so CAND starts from the same
     * memory; the replicated window is excluded from the stack comparison */
    int words;
    if (entry) {
        uint32_t esp = (uint32_t)entry->r[29];
        words = s->st.words;
        for (int i = 0; i < words; i++) {
            uint32_t a = esp + 4 * (uint32_t)i;
            if (PHYS(a) + 4 > PP_MEM_SIZE || (a >> 29) != 4) break;
            pp_st_u32(sp + 4 * i, pp_ld_u32(a));
        }
    } else {
        words = cpu_from_args(&r, g_info->sig, args);
        if (g_argmap[0]) { int mo = ipa_place(&r, g_info->sig, args); if ((mo + 3) / 4 > words) words = (mo + 3) / 4; }
        if (words < 16) words = 16;
    }
    g_cmp_lo = g_cmp_hi = 0;
    if (g_stackcmp) { g_cmp_lo = PHYS(sp) + 4 * (uint32_t)words; g_cmp_hi = PHYS(PP_STACK_TOP); if (g_cmp_lo > g_cmp_hi) g_cmp_lo = g_cmp_hi; }
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);
    /* REF */
    stop_arm();
    mipsi_mmio_n = 0;
    /* -S: this differential's own ROM coverage goes to a private buffer (OR-ed
     * into the function's afterwards) so the SIG line can list the branch
     * outcomes THIS state took (docs/059 sec. 12: evidence-directed contexts) */
    uint8_t *covtmp = NULL;
    if (!g_xf) {
        /* batch 16: always a private buffer, OR-ed into the function's coverage only when the REF run did not
         * fault (an INVALID line compared nothing, so its branch outcomes are not evidence; docs/109 sec. 3) */
        if (s->st.ninsn > 0) covtmp = calloc((size_t)s->st.ninsn + 1, 1);
        mipsi_cov = covtmp ? covtmp : s->st.cov; mipsi_cov_lo = s->st.addr; mipsi_cov_n = s->st.size;
    }
    if (g_rset) { memset(rs_used, 0, sizeof rs_used); rs_n = 0; mipsi_rd_hook = rs_hook;
                  memset(ws_used, 0, sizeof ws_used); ws_n = 0; mipsi_wr_hook = ws_hook; }
    if (g_nspin) { memset(g_spin_rd, 0, sizeof g_spin_rd); memset(g_spin_done, 0, sizeof g_spin_done); mipsi_rd_hook = spin_rdhook; }
    int rr = mipsi_call(&r, g_info->addr, 200000000);
    mipsi_rd_hook = NULL; mipsi_wr_hook = NULL;
    mipsi_cov = NULL; mipsi_cov_n = 0;
    if (rr == 0 && g_rset) {
        for (int i = 0; g_info->sig[i] && i < 16; i++) {
            uint32_t v; if (args[i].k == 'f') memcpy(&v, &args[i].v.f, 4); else v = args[i].v.i;
            fprintf(g_rset, "A\t%d\t%d\t%d\t%c\t%08X\n", g_lineno, g_hits, i, g_info->sig[i], v);
        }
        for (int i = 0; i < RS_CAP; i++) if (rs_used[i]) {
            uint32_t p = rs_addr[i], v = 0;
            for (int j = 0; j < rs_sz[i] && p + j < PP_MEM_SIZE; j++) v = v << 8 | g_snap[p + j];
            fprintf(g_rset, "R\t%d\t%d\t%08X\t%d\t%d\t%08X\n", g_lineno, g_hits, 0x80000000u | p, rs_sz[i], rs_fp[i], v);
        }
        for (int i = 0; i < WS_CAP; i++) if (ws_used[i])
            fprintf(g_rset, "W\t%d\t%d\t%08X\n", g_lineno, g_hits, 0x80000000u | ws_addr[i]);
    }
    static char g_brs[4096];
    g_brs[0] = 0;
    if (covtmp) {
        size_t o = 0;
        int ref_ok = rr == 0 || (g_stop_addr && g_stopped);
        for (int k = 0; k < s->st.ninsn; k++) {
            if (ref_ok) s->st.cov[k] |= covtmp[k];
            if (s->st.isbr[k] && (covtmp[k] & 6) && o + 12 < sizeof g_brs)
                o += (size_t)snprintf(g_brs + o, sizeof g_brs - o, "%s%x%s", o ? "," : "", k,
                                      (covtmp[k] & 6) == 6 ? "b" : (covtmp[k] & 2) ? "t" : "f");
        }
        free(covtmp);
    }
    int ref_stopped = g_stopped;
    g_ref_stopped = ref_stopped;
    g_mmio_on = 0; mipsi_mmio_wr_hook = NULL;
    if (g_stop_addr && ref_stopped) rr = 0;
    memcpy(g_ref, mipsi_mem, PP_MEM_SIZE);
    long changed = 0;
    for (uint32_t i = 0; i < GC_RDRAM_SIZE; i++) changed += g_ref[i] != g_snap[i] && !ignored(i);
    for (uint32_t i = g_cmp_lo; i < g_cmp_hi; i++) changed += g_ref[i] != g_snap[i];
    long ndiff; uint32_t first; int cfault, retok;
    if (rr != 0) {
        /* the ROM itself faulted (mipsi limit, or the captured state is not one
         * the real game reaches): no evidence either way -> INVALID */
        g_invalid++;
        if (g_verbose) printf("  INVALID %s: REF fault %s\n", what, r.fault_msg);
        memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
        return;
    }
    if (g_sigs) {
        uint64_t h = 1469598103934665603ull;
        for (uint32_t i = 0; i < PP_MEM_SIZE; i++)
            if (g_ref[i] != g_snap[i] && (i < GC_RDRAM_SIZE ? !ignored(i) : (i >= g_cmp_lo && i < g_cmp_hi))) {
                h = (h ^ i) * 1099511628211ull; h = (h ^ g_ref[i]) * 1099511628211ull; }
        if (g_info->ret == 'i') h = (h ^ (uint32_t)r.r[g_ret_reg]) * 1099511628211ull;
        else if (g_info->ret == 'f' || g_info->ret == 'd') h = (h ^ r.f[0] ^ (g_info->ret == 'd' ? r.f[1] : 0)) * 1099511628211ull;
        g_sigh = h;
    }
    unsigned long ref_mmio = mipsi_mmio_n;
    /* REF return value for -S (harvest10 feed: distinct return values are evidence) */
    unsigned long long ref_ret = g_info->ret == 'i' ? (unsigned long long)((uint32_t)r.r[g_ret_reg] & (g_info->rbits == 32 ? 0xFFFFFFFFu : ((1u << g_info->rbits) - 1)))
                               : g_info->ret == 'f' ? (unsigned long long)r.f[0]
                               : g_info->ret == 'd' ? ((unsigned long long)r.f[1] << 32 | r.f[0]) : 0ull;
    pp_prefer_ports = 0;
    int ok = run_c(g_info, args, sp, &r, &ndiff, &first, &cfault, &retok);
    if (g_sigs) printf("SIG %d %d %016llx %s mmio=%lu chg=%ld br=%s ret=%llx\n", g_lineno, g_hits, (unsigned long long)g_sigh, ok ? "PASS" : "FAIL", ref_mmio,
                       changed, g_brs[0] ? g_brs : "-", ref_ret);
    if (g_xf && (ok || strcmp(g_xftag, "NAN") || g_nanonly)) {
        /* listed per-case known failure: no evidence, no verdict */
        if (ok) g_xfpass++; else g_xfexp++;
        if (g_verbose || g_ddump)
            printf("  %s %s: xfail=%s %s\n", ok ? "XPASS-CASE" : "XFAIL-CASE", what, g_xftag,
                   ok ? "(agrees: the tag can go)" : g_nanonly ? "(NaN-only difference)" : "(listed)");
        if (g_stop_addr) mipsi_del_hook(g_stop_addr);
        memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
        return;
    }
    note_evidence(s, changed, &r, !(g_stop_addr && ref_stopped));
    g_changed_total += changed;
    if (ok) g_pass++; else g_fail++;
    if (!ok && g_exitfirst) { printf("FAIL ported oracle: first failing differential (-X) %s\n", what); fflush(stdout); exit(1); }
    if (!ok || g_verbose)
        printf("  %s %s: REF ok (%llu instr, %ld bytes changed)%s%s; diff %ld bytes%s%06X; ret %s\n",
               ok ? "PASS" : "FAIL", what, (unsigned long long)r.icount, changed,
               cfault ? "; CAND fault: " : "", cfault ? pp_fault_msg : "",
               ndiff, ndiff ? " first @0x80" : "", ndiff ? first : 0, retok ? "same" : "DIFFERENT");
    if (!ok && !s->first_fail[0])
        snprintf(s->first_fail, sizeof s->first_fail, "%s: %s%sdiff %ld B ret %s",
                 what, cfault ? pp_fault_msg : "", cfault ? "; " : "", ndiff, retok ? "same" : "DIFFERENT");
    if (g_xcheck && g_hand) {
        int hok = run_c(g_hand, args, sp, &r, &ndiff, &first, &cfault, &retok);
        if (hok) g_hpass++; else g_hfail++;
        if (!hok && g_verbose)
            printf("    HAND %s differs from REF: diff %ld bytes first @0x80%06X ret %s%s%s\n", g_hand->name,
                   ndiff, first, retok ? "same" : "DIFFERENT", cfault ? " fault: " : "", cfault ? pp_fault_msg : "");
    }
    if (g_native) {
        pp_prefer_ports = 1;
        int nok = run_c(g_info, args, sp, &r, &ndiff, &first, &cfault, &retok);
        pp_prefer_ports = 0;
        if (nok) g_npass++; else g_nfail++;
    }
    if (g_stop_addr) mipsi_del_hook(g_stop_addr);
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
}

/* capture: the target's entry CPU (+ regs= perturbation, patch= state) */
static void capture_diff(const MipsCpu *c0)
{
    MipsCpu c = *c0;
    if (g_regs[0]) {
        char buf[512]; snprintf(buf, sizeof buf, "%s", g_regs); char *sv = NULL;
        for (char *t = strtok_r(buf, ",", &sv); t; t = strtok_r(NULL, ",", &sv)) {
            char *q = strchr(t, ':'); if (!q) continue; *q = 0;
            uint32_t v = (uint32_t)strtoul(q + 1, 0, 16);
            if (t[0] == 'f' && t[1] >= '0' && t[1] <= '9') c.f[atoi(t + 1)] = v;
            else { int r = gpr_index(t); if (r > 0) c.r[r] = SX(v); }
        }
    }
    /* patch= is the perturbed state AT the entry: applied before the C
     * arguments are read, so stack-passed arguments see it on both sides */
    apply_ops(g_pops, g_npops);
    PPArg a[PP_MAXARGS];
    memset(a, 0, sizeof a);
    for (int i = 0; i < PP_MAXARGS; i++) a[i].k = 'i';
    if (g_argmap[0]) args_from_map(&c, g_info->sig, a);
    else args_from_cpu(&c, g_info->sig, a);
    /* REF/CAND stacks always live in the (uncompared) scratch area: an entry
     * capture's sp is the real game stack in RDRAM, so start below the oracle
     * stack top instead (the caller frame is replicated from the real sp) */
    uint32_t esp = (uint32_t)c.r[29];
    differential(&c, a, PHYS(esp) >= GC_RDRAM_SIZE && PHYS(esp) < PP_MEM_SIZE ? esp : PP_STACK_TOP);
}
/* capture entry-state cache: consecutive single-hit capture lines that differ
 * only in patch=/regs= reuse the target-entry state (memory + CPU) */
static char g_ckey[4096], g_chkey[4096];
static uint8_t *g_cmem; static MipsCpu g_ccpu; static int g_chave;
static int capture_hook(MipsCpu *c, uint32_t addr, void *u)
{
    (void)addr; (void)u;
    if (g_nested) return 0;
    if (g_skip > 0) { g_skip--; return 0; }
    g_nested = 1;
    g_hits++;
    if (g_max == 1 && g_ckey[0]) {
        if (!g_cmem) g_cmem = malloc(PP_MEM_SIZE);
        memcpy(g_cmem, mipsi_mem, PP_MEM_SIZE); g_ccpu = *c; g_chave = 1;
        snprintf(g_chkey, sizeof g_chkey, "%s", g_ckey);
    }
    capture_diff(c);
    g_nested = 0;
    return g_hits >= g_max ? 2 : 0;
}

/* ---- loop mode (bounded differential; promoted from coverage/1 loopdiff) ---- */
static uint32_t lp_stop; static int lp_k, lp_hits;
static uint32_t lp_log[2][128][8]; static int lp_nlog[2], lp_side;
static uint32_t lp_hka[20]; static int lp_hkn[20], lp_nhk;
static uint32_t lp_stubv[16], lp_stuba[16]; static int lp_nstub;
static void lp_logcall(MipsCpu *c, uint32_t a)
{
    int n = lp_nlog[lp_side], na = 4;
    for (int i = 0; i < lp_nhk; i++) if (lp_hka[i] == a) na = lp_hkn[i];
    if (n < 128) {
        memset(lp_log[lp_side][n], 0, sizeof lp_log[0][0]);
        lp_log[lp_side][n][0] = a;
        for (int i = 0; i < na && i < 7; i++)
            lp_log[lp_side][n][1 + i] = i < 4 ? (uint32_t)c->r[4 + i] : pp_ld_u32((uint32_t)c->r[29] + 4 * i);
    }
    lp_nlog[lp_side]++;
}
static uint32_t lp_parse_hk(const char *s, char **e)
{
    uint32_t a = (uint32_t)strtoul(s, e, 16); int n = 4;
    if (**e == '/') n = (int)strtol(*e + 1, e, 0);
    if (lp_nhk < 20) { lp_hka[lp_nhk] = a; lp_hkn[lp_nhk] = n; lp_nhk++; }
    return a;
}
static int lp_stop_hook(MipsCpu *c, uint32_t a, void *u)
{
    (void)u; lp_logcall(c, a);
    if (++lp_hits >= lp_k) return 2;
    c->r[2] = 0; return 1;
}
static int lp_stub_hook(MipsCpu *c, uint32_t a, void *u)
{
    (void)u; lp_logcall(c, a);
    for (int i = 0; i < lp_nstub; i++) if (lp_stuba[i] == a) { c->r[2] = SX(lp_stubv[i]); return 1; }
    return 0;
}
/* line after NAME DUMP: STOPHEX[/N] K [stub=..].. [poke=HEX:N:HEX].. [ARG..] */
static void loop_case(char *rest)
{
    FnStat *s = &g_stat[g_si];
    analyze(&s->st, g_info->addr);
    lp_nhk = lp_nstub = 0; lp_nlog[0] = lp_nlog[1] = 0;
    PPArg args[8]; memset(args, 0, sizeof args); int na = 0;
    char *tok, *sv = NULL; int idx = 0;
    mipsi_clear_hooks();
    for (tok = strtok_r(rest, " \t\n", &sv); tok; tok = strtok_r(NULL, " \t\n", &sv), idx++) {
        char *e;
        if (idx == 0) { lp_stop = lp_parse_hk(tok, &e); continue; }
        if (idx == 1) { lp_k = atoi(tok); continue; }
        if (!strncmp(tok, "stub=", 5)) {
            lp_stuba[lp_nstub] = lp_parse_hk(tok + 5, &e);
            lp_stubv[lp_nstub] = *e == ':' ? (uint32_t)strtoul(e + 1, 0, 0) : 0;
            mipsi_set_hook(lp_stuba[lp_nstub], lp_stub_hook, NULL); lp_nstub++;
        } else if (!strncmp(tok, "poke=", 5)) {
            uint32_t a = (uint32_t)strtoul(tok + 5, &e, 16); int n = (int)strtol(e + 1, &e, 0);
            uint64_t v = strtoull(e + 1, 0, 16);
            for (int b = 0; b < n; b++) mipsi_mem[PHYS(a) + b] = (uint8_t)(v >> (8 * (n - 1 - b)));
        } else if (na < 8) { args[na].k = g_info->sig[na] ? g_info->sig[na] : 'i'; args[na].v.i = (uint32_t)strtoul(tok, 0, 0); na++; }
    }
    mipsi_set_hook(lp_stop, lp_stop_hook, NULL);
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);
    MipsCpu r; mipsi_init(&r);
    uint32_t sp = (PP_STACK_TOP - 0x8000) & ~7u;
    r.r[29] = SX(sp);
    for (int i = 0; i < na && i < 4; i++) r.r[4 + i] = SX(args[i].v.i);
    lp_side = 0; lp_hits = 0;
    if (!g_xf) { mipsi_cov = s->st.cov; mipsi_cov_lo = s->st.addr; mipsi_cov_n = s->st.size; }
    int rr = mipsi_call(&r, g_info->addr, 200000000);
    mipsi_cov = NULL; mipsi_cov_n = 0;
    int rhits = lp_hits, rstopped = rr != 0 && r.fault == 2;
    memcpy(g_ref, mipsi_mem, PP_MEM_SIZE);
    long changed = 0; for (uint32_t i = 0; i < GC_RDRAM_SIZE; i++) changed += g_ref[i] != g_snap[i];
    g_hits = 1;
    if (!rstopped) {
        g_invalid++;
        if (g_verbose) printf("  INVALID %s: REF did not stop at K=%d (%s)\n", g_case, lp_k, rr ? r.fault_msg : "returned");
        mipsi_clear_hooks(); memcpy(mipsi_mem, g_snap, PP_MEM_SIZE); return;
    }
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    pp_sp = sp; pp_prefer_ports = 0;
    lp_side = 1; lp_hits = 0;
    jmp_buf jb; int cfault = 0; pp_fault_jmp = &jb;
    pp_port_reset();
    if (setjmp(jb) == 0) pp_run_port(g_info, args); else cfault = 1;
    pp_fault_jmp = NULL;
    int cstopped = cfault && strstr(pp_fault_msg, "stopped at") != NULL;
    long nd = 0; uint32_t first = 0;
    for (uint32_t i = 0; i < GC_RDRAM_SIZE; i++) if (mipsi_mem[i] != g_ref[i]) { if (!nd) first = i; nd++; }
    int nl = lp_nlog[0] < 128 ? lp_nlog[0] : 128;
    int argsok = lp_hits == rhits && lp_nlog[0] == lp_nlog[1] && !memcmp(lp_log[0], lp_log[1], sizeof lp_log[0][0] * nl);
    int ok = cstopped && nd == 0 && argsok;
    /* evidence: bytes written, or a hooked-call sequence carrying data (the
     * sequence is compared, so it is an observable output) */
    note_evidence(s, changed + (nl > 1 ? 1 : 0), &r, 0);
    g_changed_total += changed;
    if (ok) g_pass++; else g_fail++;
    if (!ok && g_exitfirst) { printf("FAIL ported oracle: first failing differential (-X) %s\n", g_case); fflush(stdout); exit(1); }
    if (!ok || g_verbose)
        printf("  %s %s: loop stop=%08X K=%d REF %llu instr, %ld bytes changed; CAND %s; diff %ld bytes%s%06X; hooked calls %d/%d args %s\n",
               ok ? "PASS" : "FAIL", g_case, lp_stop, lp_k, (unsigned long long)r.icount, changed,
               cstopped ? "stopped" : (cfault ? pp_fault_msg : "returned"), nd, nd ? " first @0x80" : "", nd ? first : 0,
               lp_nlog[0], lp_nlog[1], argsok ? "same" : "DIFFERENT");
    if (!ok && !s->first_fail[0])
        snprintf(s->first_fail, sizeof s->first_fail, "%s: loop diff %ld B calls %s", g_case, nd, argsok ? "same" : "DIFFERENT");
    mipsi_clear_hooks();
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
}

/* ${ROOT} / ${M64CTL} / ${W2CAP} expansion */
static void expand(const char *in, char *out, size_t cap)
{
    const char *root = getenv("ROOT"), *m64 = getenv("M64CTL"), *w2c = getenv("W2CAP");
    if (!root) root = ".";
    if (!m64) m64 = "/tmp/m64ctl";
    if (!w2c) w2c = "/tmp/m64-w2/cap";
    size_t o = 0;
    while (*in && o + 1 < cap) {
        const char *rep = NULL; size_t skip = 0;
        if (!strncmp(in, "${ROOT}", 7)) { rep = root; skip = 7; }
        else if (!strncmp(in, "${M64CTL}", 9)) { rep = m64; skip = 9; }
        else if (!strncmp(in, "${W2CAP}", 8)) { rep = w2c; skip = 8; }
        if (rep) { while (*rep && o + 1 < cap) out[o++] = *rep++; in += skip; }
        else out[o++] = *in++;
    }
    out[o] = 0;
}

static int in_filter(const char *filter, const char *name)
{
    if (!filter) return 1;
    size_t n = strlen(name);
    for (const char *p = filter; (p = strstr(p, name)); p += n)
        if ((p == filter || p[-1] == ',') && (p[n] == 0 || p[n] == ',')) return 1;
    return 0;
}

static void load_known(const char *path)
{
    FILE *f = path ? fopen(path, "r") : NULL;
    if (!f) return;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        char name[128]; int off = 0;
        if (sscanf(line, "%127s %n", name, &off) < 1) continue;
        if (strchr(name, '@')) {
            if (g_nxk < MAXXK) {
                snprintf(g_xk_key[g_nxk], sizeof g_xk_key[0], "%s", name);
                snprintf(g_xk_reason[g_nxk], sizeof g_xk_reason[0], "%s", line + off);
                g_xk_reason[g_nxk][strcspn(g_xk_reason[g_nxk], "\n")] = 0;
                g_nxk++;
            }
            continue;
        }
        const PPPortInfo *p = pp_lookup_name(name);
        int si = p ? stat_index(p) : -1;
        if (si < 0) { if (!g_quiet) fprintf(stderr, "known_failures: %s is not a ported function here\n", name); continue; }
        g_stat[si].known = 1;
        snprintf(g_stat[si].reason, sizeof g_stat[si].reason, "%s", line + off);
        g_stat[si].reason[strcspn(g_stat[si].reason, "\n")] = 0;
    }
    fclose(f);
}

static void strip_comment(char *s)
{
    for (char *p = s; *p; p++)
        if (*p == '#' && (p == s || p[-1] == ' ' || p[-1] == '\t')) { *p = 0; break; }
    size_t n = strlen(s);
    while (n && (s[n - 1] == '\n' || s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r')) s[--n] = 0;
}

int main(int argc, char **argv)
{
    const char *casefile = NULL, *known = NULL, *ipa = NULL, *report = NULL, *filter = NULL, *fninfo = NULL, *covdump = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) g_verbose = 1;
        else if (!strcmp(argv[i], "-q")) g_quiet = 1;
        else if (!strcmp(argv[i], "-x")) g_xcheck = 1;
        else if (!strcmp(argv[i], "-n")) g_native = 1;
        else if (!strcmp(argv[i], "-K")) g_stackcmp = 1;
        else if (!strcmp(argv[i], "-K0")) g_stackcmp = 0;
        else if (!strcmp(argv[i], "-X")) g_exitfirst = 1;
        else if (!strcmp(argv[i], "-D")) g_ddump = 1;
        else if (!strcmp(argv[i], "-S")) g_sigs = 1;
        else if (!strcmp(argv[i], "-R") && i + 1 < argc) g_rset = fopen(argv[++i], "w");
        else if (!strcmp(argv[i], "-k") && i + 1 < argc) known = argv[++i];
        else if (!strcmp(argv[i], "-a") && i + 1 < argc) ipa = argv[++i];
        else if (!strcmp(argv[i], "-r") && i + 1 < argc) report = argv[++i];
        else if (!strcmp(argv[i], "-f") && i + 1 < argc) filter = argv[++i];
        else if (!strcmp(argv[i], "-z") && i + 1 < argc) fninfo = argv[++i];
        else if (!strcmp(argv[i], "-C") && i + 1 < argc) covdump = argv[++i];
        else if (!strcmp(argv[i], "-s") && i + 1 < argc) {
            FILE *sf = fopen(argv[++i], "r"); char sl[256]; unsigned sa;
            while (sf && fgets(sl, sizeof sl, sf)) if (sl[0] != '#' && sscanf(sl, "%x", &sa) == 1 && g_nos < 256) g_os_stubs[g_nos++] = sa;
            if (sf) fclose(sf);
        }
        else if (!strcmp(argv[i], "-A") && i + 1 < argc) {
            FILE *cm = fopen(argv[++i], "r"); char ln[512]; unsigned ca; char mp[200];
            while (cm && fgets(ln, sizeof ln, cm))
                if (ln[0] != '#' && sscanf(ln, "%x %199s", &ca, mp) == 2 && g_ncap < 256) { g_cap_addr[g_ncap] = ca; snprintf(g_cap_map[g_ncap++], 200, "%s", mp); }
            if (cm) fclose(cm);
        }
        else if (!casefile) casefile = argv[i];
        else { fprintf(stderr, "unknown argument %s\n", argv[i]); return 2; }
    }
    if (!casefile) {
        fprintf(stderr, "usage: oracle CASEFILE [-k known] [-a ipa_maps] [-A capture_maps] [-s os_stubs] [-z fninfo] "
                        "[-r report.tsv] [-f names] [-x] [-n] [-v] [-q] [-K0] [-X] [-D] [-S] [-R file] [-C covdump]\n");
        return 2;
    }
    g_snap = malloc(PP_MEM_SIZE);
    g_ref = calloc(1, PP_MEM_SIZE);
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem;                     /* one memory: ROM code, C ports, core accessors */
    pp_scratch = mipsi_mem + GC_RDRAM_SIZE;
    pp_sp = PP_STACK_TOP;
    pp_prefer_ports = 0;
    pp_hand_install();                        /* hand adapters: -x cross-check, -n dispatch */
    g_stat = calloc((size_t)pp_registry_count + 1, sizeof *g_stat);
    g_xfs = calloc((size_t)pp_registry_count + 1, sizeof *g_xfs);
    load_known(known);
    load_fninfo(fninfo);
    if (ipa) {
        FILE *im = fopen(ipa, "r");
        unsigned a; char m[200];
        while (im && fscanf(im, "%x %199s", &a, m) == 2) pp_set_ipa_map(a, m);
        if (im) fclose(im);
    }
    FILE *cf = fopen(casefile, "r");
    if (!cf) { fprintf(stderr, "cannot open %s\n", casefile); return 2; }
    static char raw[131072], line[131072];
    int cases = 0, skipped = 0;
    long tot_pass = 0, tot_fail = 0, tot_invalid = 0;
    while (fgets(raw, sizeof raw, cf)) {
        g_lineno++;
        if (!strchr(raw, '\n') && !feof(cf)) {   /* batch 16: a longer line used to be split into two cases */
            fprintf(stderr, "oracle: %s line %d longer than %zu chars\n", casefile, g_lineno, sizeof raw - 2); return 2;
        }
        if (raw[0] == '#' || raw[0] == '\n') continue;
        expand(raw, line, sizeof line);
        strip_comment(line);
        char mode[16], name[128], dump[1024];
        int off = 0;
        if (sscanf(line, "%15s %127s %1023s %n", mode, name, dump, &off) < 3) continue;
        if (!in_filter(filter, name)) continue;
        g_info = pp_lookup_name(name);
        if (!g_info) { if (!g_quiet) printf("CASE %s: not in the registry (ignored)\n", name); continue; }
        int si = stat_index(g_info);
        g_si = si;
        g_hand = g_xcheck ? pp_lookup_hand(g_info->addr) : NULL;
        uint8_t *d = load_dump(dump);
        if (!d) { g_stat[si].skipped++; skipped++; if (g_verbose) printf("SKIP line %d: dump %s missing\n", g_lineno, dump); continue; }
        static char cname[1300];
        const char *base = strrchr(dump, '/') ? strrchr(dump, '/') + 1 : dump;
        g_dumpbase = base;
        g_pass = g_fail = g_hits = g_hpass = g_hfail = g_npass = g_nfail = g_invalid = 0; g_changed_total = 0;
        memcpy(mipsi_mem, d, GC_RDRAM_SIZE);
        memset(mipsi_mem + GC_RDRAM_SIZE, 0, PP_SCRATCH_SIZE);
        int osm = !strcmp(mode, "capos") || !strcmp(mode, "diros") || !strcmp(mode, "entryos") || strstr(line, " os=1") != NULL;
        if (osm && !g_nos) { fprintf(stderr, "line %d: OS-stub case needs -s OS_STUBS\n", g_lineno); return 2; }
        mipsi_clear_hooks();
        if (osm) install_os_stubs();
        int is_cap = !strcmp(mode, "capture") || !strcmp(mode, "capos");
        int is_entry = !strncmp(mode, "entry", 5);
        int poked = strstr(line, " poke=") != NULL, patched = strstr(line, " patch=") != NULL || strstr(line, " pre=") != NULL;
        const char *tag = poked || patched ? (osm ? "+pert+os" : "+pert") : (osm ? "+os" : "");
        if (!strcmp(mode, "loop")) {
            snprintf(cname, sizeof cname, "%s(loop)@%s", name, base);
            g_case = cname;
            loop_case(line + off);
            goto case_done;
        }
        g_xfexp = g_xfpass = 0; g_xf = 0; g_xftag[0] = 0;
        if (opt(line, "xfail=", g_xftag, sizeof g_xftag)) {
            char key[200]; snprintf(key, sizeof key, "%s@%s", name, g_xftag);
            for (int k = 0; k < g_nxk; k++) if (!strcmp(g_xk_key[k], key)) g_xf = 1;
            if (!g_xf) printf("XFAIL-TAG line %d: %s not in known_failures.txt: the line gates as usual\n", g_lineno, key);
        }
        apply_poke(line);
        g_npops = parse_ops(line, "patch=", g_pops);
        g_npre = parse_ops(line, "pre=", g_pre);
        apply_ops(g_pre, g_npre);
        opt(line, "args=", g_argmap, sizeof g_argmap);
        if (!g_argmap[0] && !is_cap && !is_entry) opt(line, "ipa=", g_argmap, sizeof g_argmap);
        /* the -A map (the function's ROM argument registers, by address) applies to
         * EVERY line without args=/ipa=: a direct line's numbers are the C parameters,
         * so an IPA function must receive them in its ROM registers too (gatefix: the
         * func_800DCCE0 direct lines put (a0,a1) where the ROM reads (a1,a2)). */
        if (!g_argmap[0])
            for (int k = 0; k < g_ncap; k++) if (g_cap_addr[k] == g_info->addr) { snprintf(g_argmap, sizeof g_argmap, "%s", g_cap_map[k]); break; }
        opt(line, "regs=", g_regs, sizeof g_regs);
        {   /* ret= / logcall= / mmiolog= (batch 16 lane A, docs/119) */
            char b[512];
            g_ret_reg = 2;
            if (opt(line, "ret=", b, sizeof b)) { int rg = gpr_index(b); if (rg <= 0) { fprintf(stderr, "oracle: bad ret=%s line %d\n", b, g_lineno); exit(2); } g_ret_reg = rg; }
            g_nlc = 0;
            if (opt(line, "logcall=", b, sizeof b)) { char *sv = NULL;
                for (char *t = strtok_r(b, ",", &sv); t && g_nlc < MAXLC; t = strtok_r(NULL, ",", &sv)) {
                    g_lc_addr[g_nlc] = (uint32_t)strtoul(t, 0, 16) | 0x80000000u;
                    char *sl = strchr(t, '/'); g_lc_n[g_nlc++] = sl ? atoi(sl + 1) : 4; } }
            g_nst = 0;
            if (opt(line, "stub=", b, sizeof b)) { char *sv = NULL;
                for (char *t = strtok_r(b, ",", &sv); t && g_nst < MAXLC; t = strtok_r(NULL, ",", &sv)) {
                    char *e = NULL;
                    g_st_addr[g_nst] = (uint32_t)strtoul(t, &e, 16) | 0x80000000u;
                    g_st_n[g_nst] = 0; g_st_v0[g_nst] = 0;
                    if (*e == '/') g_st_n[g_nst] = (int)strtol(e + 1, &e, 10);
                    if (*e == ':') g_st_v0[g_nst] = (uint32_t)strtoul(e + 1, 0, 16);
                    g_nst++; } }
            g_mmiolog = opt(line, "mmiolog=", b, sizeof b) && atoi(b) != 0;
            g_nrp = 0;
            if (opt(line, "recvpatch=", b, sizeof b)) { char *sv = NULL;
                for (char *t = strtok_r(b, ",", &sv); t; t = strtok_r(NULL, ",", &sv)) {
                    char k; unsigned kk, a, v;
                    if (sscanf(t, "%u:%c:%x:%x", &kk, &k, &a, &v) != 4 || !strchr("bhw", k) || g_nrp >= MAXRP) {
                        fprintf(stderr, "oracle: bad recvpatch= op '%s' line %d\n", t, g_lineno); exit(2); }
                    g_rp_k[g_nrp] = (int)kk; g_rp_op[g_nrp].k = k; g_rp_op[g_nrp].a = a; g_rp_op[g_nrp].v = v; g_nrp++; } }
            if ((g_nlc || g_nst || g_mmiolog) && !log_page_clear()) {
                g_stat[si].skipped++; skipped++;
                printf("SKIP line %d: call-log page 0x%08X.. not zero in this dump\n", g_lineno, CALLLOG);
                mipsi_clear_hooks(); continue;
            }
        }
        opt(line, "pregs=", g_pregs, sizeof g_pregs);
        { char b[4096]; g_stop_addr = 0; g_stop_k = 1; g_inj_n = 0;
          g_nspin = 0; if (opt(line, "spin=", b, sizeof b)) spin_parse(b);
          if (opt(line, "stopat=", b, sizeof b)) sscanf(b, "%x:%d", &g_stop_addr, &g_stop_k);
          if (opt(line, "inject=", b, sizeof b)) { char *sv = NULL;
            char *t = strtok_r(b, ":", &sv); if (t) g_stop_addr = (uint32_t)strtoul(t, 0, 16);
            g_stop_k = 1;
            while ((t = strtok_r(NULL, ":", &sv)) && g_inj_n < MAXINJ) {
                g_inj_empty[g_inj_n] = !strcmp(t, "E");          /* E: this receive finds the queue empty (-1) */
                g_inj_v[g_inj_n] = g_inj_empty[g_inj_n] ? 0 : (uint32_t)strtoul(t, 0, 16); g_inj_n++; } }
          g_nign = 0;
          { static char ib[ORACLE_MAX_IGN * 24];
            if (opt(line, "ignore=", ib, sizeof ib)) { char *sv = NULL;
              if (strlen(ib) >= sizeof ib - 1) {
                  fprintf(stderr, "oracle: ignore= value too long (> %zu chars) in: %.200s\n", sizeof ib - 2, line); exit(2); }
              for (char *t = strtok_r(ib, ",", &sv); t; t = strtok_r(NULL, ",", &sv)) {
                unsigned a, n; if (sscanf(t, "%x:%u", &a, &n) != 2) {
                    fprintf(stderr, "oracle: bad ignore= range '%s' in: %.200s\n", t, line); exit(2); }
                if (g_nign >= ORACLE_MAX_IGN) {
                    fprintf(stderr, "oracle: more than %d ignore= ranges in: %.200s\n", ORACLE_MAX_IGN, line); exit(2); }
                g_ign_a[g_nign] = a & 0x7FFFFF; g_ign_n[g_nign++] = n; } } } }
        if (is_cap) {
            unsigned parent = 0; int maxh = 4, skip = 0;
            sscanf(line + off, "%x %d %d", &parent, &maxh, &skip);
            snprintf(cname, sizeof cname, "%s<-%08X@%s%s", name, parent, base, tag);
            g_case = cname; g_max = maxh; g_skip = skip;
            {   /* cache key: the line without patch=/regs= */
                char k[4096]; snprintf(k, sizeof k, "%s", line);
                for (int z = 0; z < 2; z++) {
                    char *pp = strstr(k, z ? " regs=" : " patch=");
                    if (pp) { char *e = strchr(pp + 1, ' '); if (e) memmove(pp, e, strlen(e) + 1); else *pp = 0; }
                }
                snprintf(g_ckey, sizeof g_ckey, "%s", maxh == 1 && !g_stop_addr ? k : "");
            }
            if (g_chave && g_ckey[0] && !strcmp(g_ckey, g_chkey)) {
                memcpy(mipsi_mem, g_cmem, PP_MEM_SIZE);
                g_hits = 1; g_nested = 1;
                capture_diff(&g_ccpu);
                g_nested = 0;
            } else {
                mipsi_set_hook(g_info->addr, capture_hook, NULL);
                MipsCpu c;
                mipsi_init(&c);
                if (g_pregs[0]) {
                    char pbuf[512]; snprintf(pbuf, sizeof pbuf, "%s", g_pregs); char *sv = NULL;
                    for (char *t = strtok_r(pbuf, ",", &sv); t; t = strtok_r(NULL, ",", &sv)) {
                        char *cl = strrchr(t, ':'); if (!cl) continue; *cl = 0; const char *v = cl + 1;
                        if (!strncmp(t, "sp+", 3)) pp_st_u32((uint32_t)c.r[29] + (uint32_t)strtoul(t + 3, 0, 0), (uint32_t)strtoul(v, 0, 0));
                        else if (t[0] == 'f' && t[1] >= '0' && t[1] <= '9') { float fv = strtof(v, 0); uint32_t u; memcpy(&u, &fv, 4); c.f[atoi(t + 1)] = u; }
                        else { int r = gpr_index(t); if (r > 0) c.r[r] = SX(strtoul(v, 0, 0)); }
                    }
                }
                mipsi_call(&c, parent, 300000000);
            }
        } else if (is_entry) {
            char regs[1024]; regs[0] = 0;
            sscanf(line + off, "%1023s", regs);
            FILE *rf = fopen(regs, "r");
            if (!rf) { g_stat[si].skipped++; skipped++; if (g_verbose) printf("SKIP line %d: regs %s missing\n", g_lineno, regs); mipsi_clear_hooks(); continue; }
            MipsCpu c; mipsi_init(&c);
            char k[16]; unsigned long long v;
            while (fscanf(rf, "%15s %llx", k, &v) == 2) {
                if (k[0] == 'r') c.r[atoi(k + 1)] = v;
                else if (k[0] == 'f') c.f[atoi(k + 1)] = (uint32_t)v;
                else if (!strcmp(k, "hi")) c.hi = v;
                else if (!strcmp(k, "lo")) c.lo = v;
            }
            fclose(rf);
            snprintf(cname, sizeof cname, "%s(entry)@%s%s", name, base, tag);
            g_case = cname; g_hits = 1;
            g_ckey[0] = 0;
            capture_diff(&c);
        } else {
            PPArg a[PP_MAXARGS];
            apply_ops(g_pops, g_npops); g_npops = 0;
            char *p = line + off, *sv = NULL;
            int n = 0;
            for (char *tok = strtok_r(p, " \t\n", &sv); tok && n < PP_MAXARGS; tok = strtok_r(NULL, " \t\n", &sv)) {
                if (strchr(tok, '=')) continue;
                if (!strncmp(tok, "f:", 2)) { a[n].k = 'f'; a[n].v.f = strtof(tok + 2, 0); }
                else if (!strncmp(tok, "d:", 2)) { a[n].k = 'd'; a[n].v.d = strtod(tok + 2, 0); }
                else if (!strncmp(tok, "*", 1)) { a[n].k = 'i'; a[n].v.i = pp_ld_u32((uint32_t)strtoul(tok + 1, 0, 0)); }
                else { a[n].k = 'i'; a[n].v.i = (uint32_t)strtoll(tok, 0, 0); }
                n++;
            }
            g_nargs = n;
            for (; n < PP_MAXARGS; n++) { a[n].k = 'i'; a[n].v.i = 0; }
            snprintf(cname, sizeof cname, "%s(direct)@%s%s", name, base, tag);
            g_case = cname; g_hits = 1;
            g_ckey[0] = 0;
            differential(NULL, a, PP_STACK_TOP);
            g_nargs = -1;
        }
    case_done:
        mipsi_clear_hooks();
        if (g_xf) { g_xfs[si].exp += g_xfexp; g_xfs[si].pass += g_xfpass; g_xfs[si].lines++; }
        g_xf = 0;
        cases++;
        g_stat[si].cases++;
        if (g_pass + g_fail == 0) g_stat[si].nohit++;
        g_stat[si].pass += g_pass; g_stat[si].fail += g_fail;
        g_stat[si].hpass += g_hpass; g_stat[si].hfail += g_hfail;
        g_stat[si].npass += g_npass; g_stat[si].nfail += g_nfail; g_stat[si].invalid += g_invalid;
        tot_invalid += g_invalid;
        if (!g_quiet || g_fail)
            printf("CASE %-58s %s  %d/%d differentials pass, REF changed %ld bytes total%s%s\n", g_case,
                   (g_fail == 0 && g_pass > 0) ? "PASS" : (g_pass + g_fail == 0 ? (g_invalid ? "INVALID" : "NOHIT") : "FAIL"),
                   g_pass, g_pass + g_fail, g_changed_total, g_invalid ? " (+REF faults)" : "", g_hand ? " [hand]" : "");
        tot_pass += g_pass; tot_fail += g_fail;
    }
    fclose(cf);
    /* per-function verdicts + evidence */
    int npass = 0, nfail = 0, nkfail = 0, nunt = 0, nxpass = 0, nvac = 0, nhand = 0, nhand_agree = 0, ntested = 0;
    FILE *rep = report ? fopen(report, "w") : NULL;
    FILE *cov = covdump ? fopen(covdump, "w") : NULL;
    if (rep) fprintf(rep, "name\taddr\torigin\tverdict\tdiff_pass\tdiff_total\tcases\thand_pass\thand_total\tnative_pass\tnative_total"
                          "\tinvalid\tnote\tref_changed\tevidence\twrite_diffs\tret_distinct\tstores\tcalls\tcontexts\tframe_words"
                          "\tbr_total\tbr_outcomes\tinsn_total\tinsn_exec\tskipped\tret\n");
    printf("\n== per-function verdicts (registry: %d ported functions) ==\n", pp_registry_count);
    for (int i = 0; i < pp_registry_count; i++) {
        const PPPortInfo *p = pp_registry[i];
        if (filter && !in_filter(filter, p->name)) continue;
        FnStat *s = &g_stat[i];
        const char *v, *ev = "NONE";
        char vnote[240]; vnote[0] = 0;
        /* return-value evidence (harvest10, docs/080): a function whose ROM code has no
         * non-stack store is pure in the runs where the ROM wrote nothing; a return value
         * that varies across differentials and is identical in every one of them is the
         * function's output, compared (v0 masked to the C width, f0, f0:f1). Calls are
         * allowed (they wrote nothing either: wdiffs == 0). Was: no store AND no call. */
        int validated = s->wdiffs > 0 || (p->ret != 'v' && s->ret_varies && !s->st.stores);
        if (s->pass + s->fail == 0) { v = "UNTESTED"; nunt++; }
        else {
            ntested++;
            ev = validated ? "VALIDATED" : "VACUOUS";
            if (s->fail == 0) {
                if (!validated) {
                    v = "VACUOUS"; nvac++;
                    snprintf(vnote, sizeof vnote, "ROM wrote 0 compared bytes in all %d differentials; %s", s->pass,
                             p->ret == 'v' ? "void" : !s->ret_varies ? "return value constant" :
                             "return varies but ROM code has non-stack stores");
                }
                /* a known failure whose failing contexts were skipped (dump
                 * missing) is not evidence of a fix: plain PASS, no XPASS */
                else if (s->known && !s->skipped) { v = "XPASS"; nxpass++; npass++; }
                else { v = "PASS"; npass++; }
            }
            else if (s->known) { v = "KFAIL"; nkfail++; }
            else { v = "FAIL"; nfail++; }
        }
        if (s->hpass + s->hfail) { nhand++; if (!s->hfail) nhand_agree++; }
        if (g_xfs[i].lines)
            printf("XFAILCASE %-27s 0x%08X %d listed-case lines: %d differentials disagree as listed, %d agree%s\n", p->name, p->addr,
                   g_xfs[i].lines, g_xfs[i].exp, g_xfs[i].pass, g_xfs[i].exp ? "" : g_xfs[i].pass ? "  (XPASS: every tagged line agrees, drop the tags)" : "  (not of the listed kind: counted as FAIL)");
        if (!strcmp(v, "FAIL") || !strcmp(v, "XPASS") || !strcmp(v, "KFAIL") || g_verbose)
            printf("%-8s %-28s 0x%08X %d/%d  %s\n", v, p->name, p->addr, s->pass, s->pass + s->fail,
                   !strcmp(v, "KFAIL") ? s->reason : !strcmp(v, "XPASS") ? "listed in known_failures but passes: remove it" : s->first_fail);
        if (s->hpass + s->hfail)
            printf("XCHECK   %-28s 0x%08X hand port vs ROM/generated: %d/%d agree%s\n", p->name, p->addr,
                   s->hpass, s->hpass + s->hfail, s->hfail ? "  (DIVERGES)" : "");
        int bo = 0, ie = 0;
        for (int k = 0; s->st.done && k < s->st.ninsn; k++) {
            if (s->st.cov[k]) ie++;
            if (s->st.isbr[k]) bo += !!(s->st.cov[k] & 2) + !!(s->st.cov[k] & 4);
        }
        if (cov && s->st.done) {
            fprintf(cov, "%s %08X", p->name, p->addr);
            for (int k = 0; k < s->st.ninsn; k++) if (s->st.isbr[k] && (s->st.cov[k] & 6) != 6)
                fprintf(cov, " %08X:%s", p->addr + 4 * k, !(s->st.cov[k] & 1) ? "unexec" : (s->st.cov[k] & 2) ? "never-fallthrough" : "never-taken");
            fprintf(cov, "\n");
        }
        if (rep) fprintf(rep, "%s\t0x%08X\t%c\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\t%ld\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%c\n",
                         p->name, p->addr, p->origin, v,
                         s->pass, s->pass + s->fail, s->cases, s->hpass, s->hpass + s->hfail, s->npass,
                         s->npass + s->nfail, s->invalid, s->known ? s->reason : vnote[0] ? vnote : s->first_fail,
                         s->refchg, ev, s->wdiffs, s->nret ? 1 + s->ret_varies : 0, s->st.stores, s->st.calls, s->ndumps,
                         s->st.done ? s->st.words : 0, s->st.nbr, bo, s->st.ninsn, ie, s->skipped, p->ret);
    }
    if (rep) fclose(rep);
    if (cov) fclose(cov);
    int total = npass + nfail + nkfail + nunt + nvac;
    printf("\nfunctions: %d ported | %d PASS (%d XPASS) | %d FAIL | %d KFAIL (known) | %d VACUOUS | %d UNTESTED | validated %d/%d = %.1f%%\n",
           total, npass, nxpass, nfail, nkfail, nvac, nunt, npass, total, total ? 100.0 * npass / total : 0.0);
    printf("differentials: %ld pass, %ld fail, %ld invalid (REF faulted); %d cases run, %d case lines skipped (dump missing)\n",
           tot_pass, tot_fail, tot_invalid, cases, skipped);
    if (g_xcheck) printf("hand-port cross-check: %d functions compared, %d agree on every input\n", nhand, nhand_agree);
    (void)ntested;
    if (cases == 0) { printf("SKIP: no oracle case could run (all dumps missing)\n"); return 0; }
    if (nfail) { printf("FAIL ported oracle: %d unexpected FAIL (not in known_failures)\n", nfail); return 1; }
    printf("PASS ported oracle: %d/%d functions validated, %d vacuous, %d known failures, %d untested\n", npass, total, nvac, nkfail, nunt);
    return 0;
}
