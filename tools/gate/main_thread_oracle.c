/* tools/gate/main_thread_oracle.c — ROM-vs-C oracle of gcb's main-thread
 * message handler (docs/061 P7).
 *
 * gcb plays the ROM main thread world_trigger_activate 0x800EE5DC around the
 * frame sync (main_thread_msg in Rush2049-Mac/Sources/GameCoreBridge/gcb.c).
 * Here one message is put in the main queue 0x8002ECF8 of a real start image,
 * then the same 8 MB state is run twice:
 *   C   gcb_test_main_thread_msg(1): gcb's handler (ROM statements only; the
 *       frame begin / end are the production ports through rdl_live_build);
 *   ROM 0x800EE5DC itself in mipsi (its osRecvMesg, the type switch, the
 *       retrace conditions, osViGet*Framebuffer, the frame begin 0x800EDDC0 /
 *       end 0x800EDACC and osSendMesg are ROM code too);
 * and all 8 MB of RDRAM must be identical afterwards (the shadow / ROM stacks
 * live in the scratch region above 8 MB and are not compared).
 * Designed perturbations (each alone, on each image): the retrace branch with
 * every one of its six conditions false in turn (framebuffer pending, 0x80035471,
 * 0x80035470, 0x80035472, field count == frame-end copy, RSP depth 2 and
 * 0xFFFFFFFF: unsigned) and all true; the done message (depth 1, 0: wraps);
 * the frame-done message 2750 (frame end, index 0 and 1, render flag 1 as the
 * frame sync leaves it, depth 0xFFFFFFFF); an unknown type.
 * Not run: type 4 (pre-NMI; the ROM ends it in a spin loop).
 * Setup common to both runs: the threads parked on 0x8002ECC0 (game thread)
 * and on the scheduler's task queue 0x8002E960 (scheduler thread) are detached
 * from them (mtqueue = the empty-queue sentinel), since the ROM osSendMesg
 * would switch threads in mipsi (the host's shim leaves them parked).
 * Exit 0 iff every case is identical. Build + run: tools/gate/main_thread_oracle.sh. */
#include "gcb.h"
#include "pp_rt.h"
#include "mipsi.h"
#include "shims/pp_shims.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[];

PPRet pp_rom_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);

#define RD 0x800000u
#define Q_MAIN  0x8002ECF8u
#define Q_FSYNC 0x8002ECC0u
#define MSG_AREA 0x80800100u   /* scratch, below the stacks: the message records */

static u8 *g_base, *g_after_c;

/* ROM side: osStartThread / osStopThread (the frame end restarts the scheduler
 * thread) go to the production host shims, as in tools/render/rdl_frame_oracle.c
 * (no game semantics; mipsi has no thread switch). Everything else is ROM code. */
static int ref_shim_hook(MipsCpu *c, uint32_t addr, void *u)
{
    (void)u;
    const PPShim *s = pp_shim_lookup(addr);
    if (!s) { c->r[2] = 0; return 1; }
    const char *sig = s->info ? s->info->sig : "iiii";
    PPArg a[4];
    int n = (int)strlen(sig);
    if (n > 4) n = 4;
    for (int i = 0; i < n; i++) a[i] = pp_ai((uint32_t)c->r[4 + i]);
    PPRet r = pp_shim_invoke(s, n, sig, a);
    c->r[2] = (uint64_t)(int64_t)(int32_t)r.i;
    return 1;
}

static void q_put(u32 q, u32 msg)
{
    u32 valid = pp_ld_u32(q + 8), first = pp_ld_u32(q + 12), count = pp_ld_u32(q + 16), arr = pp_ld_u32(q + 20);
    pp_st_u32(arr + ((first + valid) % count) * 4, msg);
    pp_st_u32(q + 8, valid + 1);
}
static void q_clear(u32 q) { pp_st_u32(q + 8, 0); }

typedef struct { const char *name; int type; void (*perturb)(void); } Case;
static void p_none(void) {}
static void p_fb(void) { u32 n = pp_ld_u32(0x8002C464u); pp_st_u32(n + 4, pp_ld_u32(n + 4) ^ 0x00040000u); }
static void p_71(void) { pp_st_u8(0x80035471u, 1); }
static void p_70(void) { pp_st_u8(0x80035470u, 1); }
static void p_72(void) { pp_st_u8(0x80035472u, 1); }
static void p_72neg(void) { pp_st_u8(0x80035472u, 0x80); }
static void p_cnt(void) { pp_st_u32(0x8002EB98u, pp_ld_u32(0x8002EB64u)); }
static void p_d0(void) { pp_st_u32(0x80114730u, 0); }
static void p_d2(void) { pp_st_u32(0x80114730u, 2); }
static void p_dneg(void) { pp_st_u32(0x80114730u, 0xFFFFFFFFu); }
static void p_idx1(void) { pp_st_u8(0x8015F72Du, 1); }
static void p_ae0(void) { pp_st_u32(0x80151AE0u, 0x7FFFFFFFu); }
static void p_ae0_cnt(void) { p_ae0(); p_cnt(); }

static const Case cases[] = {
    { "retrace: all conditions true (taken)", 1, p_none },
    { "retrace: framebuffer swap pending", 1, p_fb },
    { "retrace: 0x80035471 set", 1, p_71 },
    { "retrace: 0x80035470 set", 1, p_70 },
    { "retrace: 0x80035472 set", 1, p_72 },
    { "retrace: 0x80035472 = 0x80 (signed byte)", 1, p_72neg },
    { "retrace: field count == frame-end copy", 1, p_cnt },
    { "retrace: RSP depth 0", 1, p_d0 },
    { "retrace: RSP depth 2", 1, p_d2 },
    { "retrace: RSP depth 0xFFFFFFFF (unsigned)", 1, p_dneg },
    { "retrace: 0x80151AE0 = 0x7FFFFFFF, not taken", 1, p_ae0_cnt },
    { "retrace: 0x80151AE0 = 0x7FFFFFFF, taken", 1, p_ae0 },
    { "task done: depth 1", 2, p_none },
    { "task done: depth 0 (wraps)", 2, p_d0 },
    { "task done: frame index 1", 2, p_idx1 },
    { "frame done 2750: index 0", 2750, p_none },
    { "frame done 2750: render flag 1 (as posted)", 2750, p_72 },
    { "frame done 2750: index 1", 2750, p_idx1 },
    { "frame done 2750: depth 0xFFFFFFFF", 2750, p_dneg },
    { "unknown type 3", 3, p_none },
};

static void setup(int type, void (*perturb)(void))
{
    /* detach the parked game thread from 0x8002ECC0 (both runs) */
    u32 sentinel = pp_ld_u32(Q_MAIN + 4);   /* nobody waits on a full main queue: its fullqueue is the sentinel */
    static const u32 qs[] = { Q_FSYNC, Q_MAIN, 0x8002E8E8u + 0x78u /* scheduler task queue */ };
    for (size_t i = 0; i < sizeof qs / sizeof qs[0]; i++) pp_st_u32(qs[i] + 0, sentinel);
    q_clear(Q_MAIN);
    u32 msg;
    if (type == 1) msg = 0x8002E8E8u;   /* the scheduler's retrace message (s16 1 at sc+0) */
    else { msg = MSG_AREA; pp_st_u16(msg, (u16)type); }
    q_put(Q_MAIN, msg);
    perturb();
}

static long diff_bytes(const u8 *a, const u8 *b, u32 *first)
{
    long n = 0; *first = 0;
    for (u32 i = 0; i < RD; i++) if (a[i] != b[i]) { if (!n) *first = 0x80000000u + i; n++; }
    return n;
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: main_thread_oracle start1.gz [start2.gz ...]\n"); return 2; }
    { u8 *buf = calloc(1, MIPSI_MEM_SIZE); gc_rdram = buf; pp_scratch = buf + 0x800000; mipsi_mem = buf; }
    gcb_init();
    gcb_live_enable(1);
    mipsi_clear_hooks();
    mipsi_set_hook(0x80007080u, ref_shim_hook, NULL);   /* osStartThread */
    mipsi_set_hook(0x8000BD90u, ref_shim_hook, NULL);   /* osStopThread */
    g_base = malloc(RD); g_after_c = malloc(RD);
    /* ROM-side branch coverage of 0x800EE5DC (464 bytes) over all cases */
    static uint8_t cov[464 / 4];
    mipsi_cov = cov; mipsi_cov_lo = 0x800EE5DCu; mipsi_cov_n = 464;   /* bytes */
    int ncases = 0, nok = 0;
    int verbose = getenv("V") != NULL;
    for (int f = 1; f < argc; f++) {
        if (gcb_load_snapshot(argv[f]) != 8 * 1024 * 1024) { printf("load failed: %s\n", argv[f]); return 2; }
        const char *nm = strrchr(argv[f], '/'); nm = nm ? nm + 1 : argv[f];
        u8 *image = malloc(RD); memcpy(image, gc_rdram, RD);
        for (size_t k = 0; k < sizeof cases / sizeof cases[0]; k++) {
            memcpy(gc_rdram, image, RD);
            setup(cases[k].type, cases[k].perturb);
            memcpy(g_base, gc_rdram, RD);
            u32 sp = pp_sp;
            int t = gcb_test_main_thread_msg(1);
            pp_sp = sp;
            memcpy(g_after_c, gc_rdram, RD);
            long cfaults = gcb_fault_count();
            memcpy(gc_rdram, g_base, RD);
            jmp_buf jb, *prev = pp_fault_jmp; int romfault = 0;
            pp_fault_jmp = &jb;
            if (setjmp(jb) == 0) pp_rom_unported_call(0x800EE5DCu, "", "world_trigger_activate(ROM)", 0, NULL);
            else { romfault = 1; if (verbose) printf("      ROM fault: %s\n", pp_fault_msg); }
            pp_fault_jmp = prev; pp_sp = sp;
            u32 first; long d = diff_bytes(g_after_c, gc_rdram, &first);
            u32 firstw; long dw = diff_bytes(g_base, gc_rdram, &firstw);
            int ok = d == 0 && !romfault && t == cases[k].type;
            ncases++; nok += ok;
            printf("%-5s %-16s %-44s type %4d: ROM wrote %7ld B, C vs ROM differ %ld B%s%s\n", ok ? "OK" : "DIFF", nm, cases[k].name, t, dw, d,
                   d ? "" : "", romfault ? " (ROM FAULT)" : "");
            if (d && verbose) {
                int shown = 0;
                for (u32 i = 0; i < RD && shown < 12; i++) if (g_after_c[i] != gc_rdram[i]) {
                    printf("      %08X C %02X ROM %02X base %02X\n", 0x80000000u + i, g_after_c[i], gc_rdram[i], g_base[i]); shown++; }
            }
            (void)cfaults;
        }
        free(image);
    }
    int nb = 0, hit = 0;
    for (u32 i = 0; i < 464 / 4; i++) {
        u32 pa = (0x800EE5DCu & 0x1FFFFFFFu) + 4 * i;
        u32 w = (u32)mipsi_mem[pa] << 24 | (u32)mipsi_mem[pa + 1] << 16 | (u32)mipsi_mem[pa + 2] << 8 | mipsi_mem[pa + 3];
        u32 op = w >> 26, rs = (w >> 21) & 31, rt = (w >> 16) & 31;
        int cond = op == 1 || ((op >= 4 && op <= 7) || (op >= 20 && op <= 23));
        if (op == 4 && rs == 0 && rt == 0) cond = 0;   /* b */
        if (!cond) continue;
        nb++;
        hit += (cov[i] & 2) != 0; hit += (cov[i] & 4) != 0;
        if (verbose || (cov[i] & 6) != 6)
            printf("  branch %08X: %s%s\n", 0x800EE5DCu + 4 * i, cov[i] & 2 ? "taken " : "", cov[i] & 4 ? "not-taken" : "");
    }
    printf("ROM branch outcomes of 0x800EE5DC reached: %d/%d (type 4 not run: its branch to 0x800EE630 stays not-taken only)\n", hit, 2 * nb);
    printf("main_thread_oracle: %d/%d cases identical -> %s\n", nok, ncases, nok == ncases ? "PASS" : "FAIL");
    return nok == ncases ? 0 : 1;
}
