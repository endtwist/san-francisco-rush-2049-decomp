/* game/boot/test/thread_bodies_check.c — ROM-vs-C check of the four thread bodies of boot_spine.c that no recorder can cut into cases: the idle
 * thread (0x800021A4), the game thread (0x800024FC), the loader thread (0x800AC75C) and the simulation (render) thread (0x800E7808).
 *
 * Each body is a loop around its callees. A scenario runs the ROM body in mipsi on a boot state (dumps/m64ctl/c1.bin) with every callee it calls
 * (the jal targets of the body) stubbed, and the C body (the static functions of boot_spine.c, compiled into this unit) with the same callees
 * replaced by stubs. Both sides get the same answers from the scenario (the messages a receive returns, the drain count of the non-blocking
 * receives, pad_read's result and whether another thread has set `running` by then, the loader slot) and stop at the same point (the receive after
 * the last message, the game_loop call after the last one, the idle loop). Compared: the sequence of callee calls (ROM address), their scalar
 * arguments, the identity of their pointer arguments (each side numbers its pointers in the order they first appear: the same queue, thread or
 * message cell must be passed where the ROM passes the same one), and the words of the original's state the body itself writes (`running`).
 *
 * The calls boot_spine.c drops by design (its file header: "no counterpart and nothing reads the result") are listed and left out of the ROM
 * sequence: osCreatePiManager (0x80008210). The FCSR write (0x800049F0, nat_fpu_set_fcsr on the C side) is compared with its word. Arguments that cannot match by construction are left out and named:
 * osCreateThread's stack (a host thread has a host stack), the loader's osRecvMesg message cell (the ROM's fp + 0x44, never read again: a dead
 * store; the C passes NULL).
 * usage: thread_bodies_check DUMP */
#include "runtime/pp_rt.h"
#include "runtime/test/mipsi.h"
#include "runtime/pp_registry.h"
#include "runtime/pp_shadow.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../core/test/rdram_mirror.h"

/* the C side: the bodies' callees become the stubs below (this unit only) */
#define osSetThreadPri tb_set_pri
#define nat_fpu_set_fcsr tb_set_fcsr
#define osCreateThread tb_create_thread
#define osStartThread tb_start_thread
#define boot_os_idle tb_idle
#define osCreateMesgQueue tb_create_queue
#define osRecvMesg tb_recv
#define osSendMesg tb_send
#define pp_res_load tb_res_load
#define pad_init tb_pad_init
#define pp_race_clock_preset tb_clock_preset
#define osScAddClient tb_add_client
#define race_sim_step tb_sim_step
#define bsp_game_loop_call tb_game_loop
#define bsp_pad_read_call tb_pad_read
#include <stdint.h>
int32_t tb_game_loop(void);
int32_t tb_pad_read(void);
#include "thread_bodies_spine.c"       /* boot_spine.c with the two same-file calls of the bodies as bsp_game_loop_call / bsp_pad_read_call (test.sh) */
#include "../../native/nat_queues.c"   /* the platform queues, whose osCreateMesgQueue is the stub too */
#undef osCreateMesgQueue
#undef osRecvMesg
#undef osSendMesg

const PPPortInfo *const pp_registry[] = { 0 };
const int pp_registry_count = 0;
BootStats boot_stats;
void boot_os_spin(void) { pp_fault("thread_bodies_check: not reached", 0); }

/* ---- the call logs of both sides ---------------------------------------------------------------------------------------------- */
enum { MAXCALL = 128, MAXARG = 6 };
typedef struct { u32 addr; int n; u64 a[MAXARG]; u8 isptr[MAXARG]; } Call;
typedef struct { Call c[MAXCALL]; int n; u64 ptrs[64]; int nptr; } Log;
static Log g_rom, g_nat;
static Log *g_cur;
static u32 ptr_id(Log *l, u64 p)
{
    if (!p) return 0;
    for (int i = 0; i < l->nptr; i++) if (l->ptrs[i] == p) return (u32)i + 1;
    if (l->nptr < 64) l->ptrs[l->nptr++] = p;
    return (u32)l->nptr;
}
static void log_call(u32 addr, int n, const u64 *a, const u8 *isptr)
{
    Log *l = g_cur;
    if (l->n >= MAXCALL) return;
    Call *c = &l->c[l->n++];
    c->addr = addr; c->n = n;
    for (int i = 0; i < n; i++) { c->isptr[i] = isptr[i]; c->a[i] = isptr[i] == 1 ? ptr_id(l, a[i]) : a[i]; }
}

/* ---- the scenario ------------------------------------------------------------------------------------------------------------- */
typedef struct { int drain; int pad; int set_running; } SimIter;
typedef struct {
    const char *name; u32 rom; int which;      /* which: 0 idle, 1 game, 2 loader, 3 sim */
    int iters;                                  /* game_loop calls (game), messages (loader), iterations (sim) */
    s32 slot;                                   /* loader_slot */
    SimIter sim[4];
} Scenario;
static const Scenario *g_sc;
static int g_blocking, g_noblock_left, g_sim_it, g_game_calls;
static jmp_buf g_stop;

/* the answer of a blocking receive: a message while the scenario has one, else the stop (the thread waits for good) */
static int recv_answer(int blocking)
{
    if (!blocking) {
        if (g_noblock_left > 0) { g_noblock_left--; return 0; }
        return -1;
    }
    if (g_sc->which == 2) return g_blocking++ < g_sc->iters ? 0 : -2;
    if (g_sc->which == 3) {
        if (g_blocking >= g_sc->iters) return -2;
        g_sim_it = g_blocking++;
        g_noblock_left = g_sc->sim[g_sim_it].drain;
        return 0;
    }
    return -2;
}

/* ---- the C stubs -------------------------------------------------------------------------------------------------------------- */
#define LOGC(addr, ...) do { u64 a_[] = { __VA_ARGS__ }; log_call(addr, (int)(sizeof a_ / sizeof a_[0]), a_, kinds_); } while (0)
void tb_set_pri(OSThread *t, int32_t p) { static const u8 kinds_[] = { 1, 0 }; LOGC(0x80008380u, (u64)(uintptr_t)t, (u32)p); }
void tb_create_thread(OSThread *t, int32_t id, void (*fn)(void *), void *arg, void *sp, int32_t pri)
{
    static const u8 kinds_[] = { 1, 0, 0, 0, 2, 0 };
    u32 entry = fn == main_thread_entry ? 0x80002238u : fn == game_thread_entry ? 0x800024FCu : fn == loader_thread_entry ? 0x800AC75Cu
              : fn == sim_thread_entry ? 0x800E7808u : 0xFFFFFFFFu;
    (void)sp;
    LOGC(0x80006F30u, (u64)(uintptr_t)t, (u32)id, entry, (u32)(uintptr_t)arg, 0, (u32)pri);
}
void tb_set_fcsr(uint32_t fcsr) { static const u8 kinds_[] = { 0 }; LOGC(0x800049F0u, fcsr); }
void tb_start_thread(OSThread *t) { static const u8 kinds_[] = { 1 }; LOGC(0x80007080u, (u64)(uintptr_t)t); }
void tb_idle(void) { longjmp(g_stop, 1); }
void tb_create_queue(OSMesgQueue *q, OSMesg *b, int32_t n) { static const u8 kinds_[] = { 1, 1, 0 }; LOGC(0x80006A00u, (u64)(uintptr_t)q, (u64)(uintptr_t)b, (u32)n); }
int32_t tb_recv(OSMesgQueue *q, OSMesg *m, int32_t f)
{
    static const u8 kinds_[] = { 1, 2, 0 };
    LOGC(0x80007270u, (u64)(uintptr_t)q, (u64)(uintptr_t)m, (u32)f);
    int r = recv_answer(f != 0);
    if (r == -2) longjmp(g_stop, 1);
    if (r == 0 && m) *m = NULL;
    return r;
}
int32_t tb_send(OSMesgQueue *q, OSMesg m, int32_t f) { static const u8 kinds_[] = { 1, 0, 0 }; LOGC(0x800075E0u, (u64)(uintptr_t)q, (u32)(uintptr_t)m, (u32)f); return 0; }
void tb_res_load(s32 i) { static const u8 kinds_[] = { 0 }; LOGC(0x80097164u, (u32)i); }
void tb_pad_init(void) { static const u8 kinds_[] = { 0 }; log_call(0x800E7710u, 0, NULL, kinds_); }
void tb_clock_preset(s32 t) { static const u8 kinds_[] = { 0 }; LOGC(0x800E762Cu, (u32)t); }
void tb_add_client(OSSched *sc, OSScClient *c, OSMesgQueue *q) { static const u8 kinds_[] = { 1, 2, 1 }; LOGC(0x800005D4u, (u64)(uintptr_t)sc, (u64)(uintptr_t)c, (u64)(uintptr_t)q); }
void tb_sim_step(void) { static const u8 kinds_[] = { 0 }; log_call(0x800E6AF8u, 0, NULL, kinds_); }
int32_t tb_game_loop(void)
{
    static const u8 kinds_[] = { 0 };
    log_call(0x800FD464u, 0, NULL, kinds_);
    if (g_game_calls++ >= g_sc->iters) longjmp(g_stop, 1);
    return 1;
}
int32_t tb_pad_read(void)
{
    static const u8 kinds_[] = { 0 };
    log_call(0x800E73D8u, 0, NULL, kinds_);
    if (g_sc->sim[g_sim_it].set_running) running = 1;
    return g_sc->sim[g_sim_it].pad;
}

/* ---- the ROM side ------------------------------------------------------------------------------------------------------------- */
#define RUNNING_N64 0x801525F0u
#define LOADER_SLOT_N64 0x801569ACu
static u32 rd32(u32 a) { u8 *b = mipsi_mem + (a & 0x1FFFFFFFu); return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static void wr32(u32 a, u32 v) { u8 *b = mipsi_mem + (a & 0x1FFFFFFFu); b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }
static void wr16(u32 a, u16 v) { u8 *b = mipsi_mem + (a & 0x1FFFFFFFu); b[0] = (u8)(v >> 8); b[1] = (u8)v; }
static u16 rd16(u32 a) { u8 *b = mipsi_mem + (a & 0x1FFFFFFFu); return (u16)(b[0] << 8 | b[1]); }
/* the callees of the four bodies (their jal targets): address, argument count, which arguments are pointers (1) or left out (2) */
typedef struct { u32 addr; int n; u8 kinds[MAXARG]; } RomCallee;
static const RomCallee CALLEES[] = {
    { 0x80008380u, 2, { 1, 0 } },                 /* osSetThreadPri */
    { 0x80006F30u, 6, { 1, 0, 0, 0, 2, 0 } },     /* osCreateThread: the stack (arg 5) is left out */
    { 0x80007080u, 1, { 1 } },                    /* osStartThread */
    { 0x80006A00u, 3, { 1, 1, 0 } },              /* osCreateMesgQueue */
    { 0x80007270u, 3, { 1, 2, 0 } },              /* osRecvMesg: the message cell left out (loader: a dead store; sim: the frame word) */
    { 0x800075E0u, 3, { 1, 0, 0 } },              /* osSendMesg */
    { 0x80097164u, 1, { 0 } },                    /* res_load: its slot index comes in fp (the ROM loads it in the jal's delay slot, lw fp, 0x69AC) */
    { 0x800E7710u, 0, { 0 } },                    /* pad_init */
    { 0x800E762Cu, 1, { 0 } },                    /* race_clock_preset */
    { 0x800005D4u, 3, { 1, 2, 1 } },              /* osScAddClient: the client record left out (the original's is on the thread's stack) */
    { 0x800E73D8u, 0, { 0 } },                    /* pad_read */
    { 0x800E6AF8u, 0, { 0 } },                    /* race_sim_step */
    { 0x800FD464u, 0, { 0 } },                    /* game_loop */
    { 0x800049F0u, 1, { 0 } },                    /* __setfpcsr: the FCSR word */
};
static const u32 DROPPED[] = { 0x80008210u };   /* osCreatePiManager (boot_spine.c header: dropped by design) */
static int rom_hook(MipsCpu *c, u32 addr, void *user)
{
    const RomCallee *rc = user;
    u64 a[MAXARG] = { 0 };
    u32 sp = (u32)c->r[29];
    if (!rc) { c->r[2] = 0; return 1; }       /* a dropped call: answered, not logged */
    for (int i = 0; i < rc->n; i++) a[i] = i < 4 ? (u32)c->r[4 + i] : rd32(sp + 16 + 4 * (u32)(i - 4));
    if (rc->addr == 0x80097164u) a[0] = (u32)c->r[30];      /* res_load's implicit interface: fp (oracle_boot.c's "80097164=fp") */
    log_call(addr, rc->n, a, rc->kinds);
    c->r[2] = 0;
    if (addr == 0x80007270u) {
        int r = recv_answer((u32)c->r[6] != 0);
        if (r == -2) return 2;
        c->r[2] = (u64)(s64)r;
    } else if (addr == 0x800FD464u) {
        if (g_game_calls++ >= g_sc->iters) return 2;
        c->r[2] = 1;
    } else if (addr == 0x800E73D8u) {
        if (g_sc->sim[g_sim_it].set_running) wr16(RUNNING_N64, 1);
        c->r[2] = (u64)(s64)g_sc->sim[g_sim_it].pad;
    }
    return 1;
}
static int idle_loop_hook(MipsCpu *c, u32 addr, void *user) { (void)c; (void)addr; (void)user; return 2; }

/* ---- one scenario ------------------------------------------------------------------------------------------------------------- */
static u8 *g_dump;
static void reset_scenario(void)
{
    g_blocking = 0; g_noblock_left = 0; g_sim_it = 0; g_game_calls = 0;
}
static int run(const Scenario *sc)
{
    g_sc = sc;
    /* ROM */
    memcpy(mipsi_mem, g_dump, PP_MEM_SIZE);
    memset(&g_rom, 0, sizeof g_rom); g_cur = &g_rom; reset_scenario();
    wr32(LOADER_SLOT_N64, (u32)sc->slot);
    wr16(RUNNING_N64, 0x55);                   /* the body clears it first */
    MipsCpu cpu; mipsi_init(&cpu);
    cpu.r[29] = (u64)(s64)(s32)(PP_STACK_TOP_N64 - 0x800);
    cpu.r[4] = 0;
    int rr = mipsi_call(&cpu, sc->rom, 200000000ull);
    int rom_stopped = cpu.fault == 2;
    u16 rom_running = rd16(RUNNING_N64);
    /* C */
    memset(&g_nat, 0, sizeof g_nat); g_cur = &g_nat; reset_scenario();
    loader_slot = sc->slot;
    running = 0x55;
    int c_stopped = 0;
    if (setjmp(g_stop) == 0) {
        switch (sc->which) {
        case 0: idle_thread_entry(NULL); break;
        case 1: game_thread_entry(NULL); break;
        case 2: loader_thread_entry(NULL); break;
        case 3: sim_thread_entry(NULL); break;
        }
    } else c_stopped = 1;
    /* compare */
    int bad = 0;
    if (rr && !rom_stopped) { printf("FAIL %s: ROM fault %s\n", sc->name, cpu.fault_msg); return 1; }
    if (!c_stopped) { printf("FAIL %s: the C body returned\n", sc->name); bad = 1; }
    int n = g_rom.n > g_nat.n ? g_rom.n : g_nat.n;
    for (int i = 0; i < n; i++) {
        const Call *r = i < g_rom.n ? &g_rom.c[i] : NULL, *c = i < g_nat.n ? &g_nat.c[i] : NULL;
        int same = r && c && r->addr == c->addr && r->n == c->n;
        for (int k = 0; same && k < r->n; k++) if (r->isptr[k] != 2 && r->a[k] != c->a[k]) same = 0;
        if (!same) {
            printf("FAIL %s: call %d: ROM %08X(", sc->name, i, r ? r->addr : 0);
            for (int k = 0; r && k < r->n; k++) printf("%s%llX", k ? "," : "", (unsigned long long)r->a[k]);
            printf(") C %08X(", c ? c->addr : 0);
            for (int k = 0; c && k < c->n; k++) printf("%s%llX", k ? "," : "", (unsigned long long)c->a[k]);
            printf(")\n");
            bad = 1;
            break;
        }
    }
    if (sc->which == 3 && (u16)running != rom_running) { printf("FAIL %s: running ROM %u C %u\n", sc->name, rom_running, (u16)running); bad = 1; }
    if (!bad) printf("ok   %s: %d calls\n", sc->name, g_rom.n);
    return bad;
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: thread_bodies_check DUMP\n"); return 2; }
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem;
    pp_scratch = mipsi_mem + GC_RDRAM_SIZE;
    pp_prefer_ports = 0;
    if (gc_rdram_load_dump(argv[1]) != (long)GC_RDRAM_SIZE) { fprintf(stderr, "dump %s\n", argv[1]); return 2; }
    g_dump = malloc(PP_MEM_SIZE);
    memcpy(g_dump, mipsi_mem, PP_MEM_SIZE);
    for (size_t i = 0; i < sizeof CALLEES / sizeof CALLEES[0]; i++) mipsi_set_hook(CALLEES[i].addr, rom_hook, (void *)&CALLEES[i]);
    for (size_t i = 0; i < sizeof DROPPED / sizeof DROPPED[0]; i++) mipsi_set_hook(DROPPED[i], rom_hook, NULL);
    mipsi_set_hook(0x80002218u, idle_loop_hook, NULL);        /* the idle thread's b . */
    static const Scenario S[] = {
        { "idle", 0x800021A4u, 0, 0, 0, { { 0 } } },
        { "game x0", 0x800024FCu, 1, 0, 0, { { 0 } } },
        { "game x3", 0x800024FCu, 1, 3, 0, { { 0 } } },
        { "loader x0", 0x800AC75Cu, 2, 0, 0, { { 0 } } },
        { "loader x1 slot 5", 0x800AC75Cu, 2, 1, 5, { { 0 } } },
        { "loader x3 slot 63", 0x800AC75Cu, 2, 3, 63, { { 0 } } },
        { "loader x2 slot -1", 0x800AC75Cu, 2, 2, -1, { { 0 } } },
        { "sim x0", 0x800E7808u, 3, 0, 0, { { 0 } } },
        { "sim pad 0", 0x800E7808u, 3, 1, 0, { { 0, 0, 0 } } },
        { "sim pad 1 not running", 0x800E7808u, 3, 1, 0, { { 0, 1, 0 } } },
        { "sim pad 1 running", 0x800E7808u, 3, 1, 0, { { 0, 1, 1 } } },
        { "sim drain 2, step", 0x800E7808u, 3, 1, 0, { { 2, 1, 1 } } },
        { "sim 4 iterations", 0x800E7808u, 3, 4, 0, { { 1, 0, 0 }, { 0, 1, 0 }, { 3, 1, 1 }, { 0, 1, 0 } } },
    };
    int fails = 0, n = (int)(sizeof S / sizeof S[0]);
    for (int i = 0; i < n; i++) fails += run(&S[i]);
    printf("%s thread_bodies_check: %d scenarios, %d failing\n", fails ? "FAIL" : "PASS", n, fails);
    return fails ? 1 : 0;
}
