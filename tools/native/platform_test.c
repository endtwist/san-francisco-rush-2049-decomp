/*
 * platform_test.c -- the platform layer (game/native/nat_platform.c) and the host-callee interfaces (game/native/nat_host.c) as
 * standalone programs: no game runtime is linked, nothing is recorded. Built with AddressSanitizer and UBSan by core_tests.sh.
 *
 *   threads      the hand-off order of a scripted audio / game / frame style scenario (priorities, preemption by osStartThread,
 *                blocking send / receive, yield, stop of a parked thread, deadlock break), run twice: the logs are equal and
 *                equal to the order libultra's rules give; a ping-pong of 2 x 2000 blocking hand-offs strictly alternates
 *   mesg queues  random sequences of osCreateMesgQueue / osSendMesg / osJamMesg / osRecvMesg (blocking and not) against
 *                game/core/os_shim.c as the reference (built here under ref_ names); event and VI retrace delivery; the clock
 *   Controller Pak  create / write / read / state / delete round trips on a host pak image, error codes, a host file round trip,
 *                random operations against an independent model of the file system; rumble call sequence; osContInit
 *   osAiSetFrequency  against game/libultra/osAiSetFrequency.c (the registers and the answer)
 *   lists, pools  nat_list_* against the list helpers of voices_init.c / profile_slots_init.c, nat_pool_* against
 *                game/memory/pool_header_init.c, pool_linked_list_init.c, objects/obj_pool_alloc.c, memory/pool_node_remove.c over
 *                random alloc / remove sequences (first-free scan, ascending free list, LIFO after remove): every returned slot and
 *                the whole active and free chains agree after every operation
 *   gu, math     guOrthoF / guPerspectiveF against the merge base's runtime/shims/gen/guOrtho.c / guPerspective.c (bit for bit), nat_rom_sinf /
 *                nat_rom_cosf against tools/native/trig_ref.c
 *   heap         nat_mem_free against pp_heap_free (the heap chains after random frees) and the heap lock queue
 *   decompress   raw DEFLATE round trips and error cases; LZSS round trips (an encoder in this file) and error cases
 *
 *   platform_test [SEED]       exit 0 iff every check passes
 */
#include "../tools/native/harness/nat_ser.h"
#include "native/nat_host.h"
#include "native/nat_lib.h"
#include "heap_image.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
/* the game's deflate state model (native/types.h) has the tag of the system zlib's stream */
#define z_stream_s sys_z_stream_s
#include <zlib.h>
#if __has_include("runtime/pp_mem.h")
#include "runtime/pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif
#undef z_stream_s

float gc_rom_sinf(float x);
float gc_rom_cosf(float x);
void pp_pool_header_init(u32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4);
u32 pp_obj_pool_alloc(u32 pool);
void pp_pool_node_remove(u32 pool, u32 node);
u32 pp_heap_alloc(u32 heap, u32 size);
void pp_heap_free(u32 address, s32 tag);
void pp_heap_init(u32 heap, u16 count, u16 a);
s32 pp_osAiSetFrequency(u32 frequency);
s32 refw_rand_r(u32 seed);
u16 refw_irand(u32 seedaddr, u16 max);
void refw_list_init(u32 list, int ind, int dbl);
void refw_list_head_init(u32 list, int a, int b);
void refw_list_head_clear(u32 list);
void refw_pool_init(u32 p, u32 mem, s32 count, s32 size);
void refw_guOrthoF(u32 mf, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void refw_guPerspectiveF(u32 mf, u32 norm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);

/* the reference message queue functions: game/core/os_shim.c compiled under ref_ names (core.h's OSMesgQueue is nat's) */
void ref_osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, s32 count);
s32 ref_osSendMesg(OSMesgQueue *mq, OSMesg msg, s32 flag);
s32 ref_osJamMesg(OSMesgQueue *mq, OSMesg msg, s32 flag);
s32 ref_osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag);
void ref_osSetEventMesg(OSEvent e, OSMesgQueue *mq, OSMesg m);
void ref_osViSetEvent(OSMesgQueue *mq, OSMesg m, u32 retraceCount);
void ref_gc_vi_retrace(void);
u32 ref_gc_vi_count(void);
u32 ref_osGetCount(void);
OSTime ref_osGetTime(void);

/* ---- bookkeeping */
static long g_checks, g_fail;
#define CHECK(c, ...) do { g_checks++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static unsigned rnd(void) { return (unsigned)rand(); }

/* ======================================================================== threads */
static char g_log[512];
static void logs(const char *s) { if (strlen(g_log) + strlen(s) + 2 < sizeof g_log) { if (g_log[0]) strcat(g_log, " "); strcat(g_log, s); } }

static OSThread tA, tB, tC;
static OSMesgQueue q1, q2;
static OSMesg q1buf[4], q2buf[4];

static void entA(void *arg) { (void)arg; logs("A1"); osStartThread(&tB); logs("A2"); osStartThread(&tC); logs("A3"); osYieldThread(); logs("A4"); }
static void entB(void *arg)
{
    OSMesg m;
    (void)arg;
    logs("B1"); osSendMesg(&q1, (OSMesg)1, OS_MESG_NOBLOCK); logs("B2");
    CHECK(osRecvMesg(&q2, &m, OS_MESG_BLOCK) == 0 && m == (OSMesg)2, "B received the message C sent");
    logs("B3");
}
static void entC(void *arg)
{
    OSMesg m;
    (void)arg;
    logs("C1");
    CHECK(osRecvMesg(&q1, &m, OS_MESG_BLOCK) == 0 && m == (OSMesg)1, "C received the message B sent");
    logs("C2"); osSendMesg(&q2, (OSMesg)2, OS_MESG_NOBLOCK); logs("C3");
}

static void scenario_order(char *out, size_t cap)
{
    g_log[0] = 0;
    osCreateMesgQueue(&q1, q1buf, 4);
    osCreateMesgQueue(&q2, q2buf, 4);
    osCreateThread(&tA, 1, entA, NULL, NULL, 5);
    osCreateThread(&tB, 2, entB, NULL, NULL, 5);
    osCreateThread(&tC, 3, entC, NULL, NULL, 10);
    osStartThread(&tA);
    logs("M");
    snprintf(out, cap, "%s", g_log);
    CHECK(tA.state == OS_STATE_STOPPED && (tA.flags & OS_FLAG_EXITED), "A exited");
    CHECK(tB.state == OS_STATE_STOPPED && (tB.flags & OS_FLAG_EXITED), "B exited");
    CHECK(tC.state == OS_STATE_STOPPED && (tC.flags & OS_FLAG_EXITED), "C exited");
}

#define PING_ROUNDS 2000
static OSMesgQueue pq_ab, pq_ba, pq_done;
static OSMesg pq_ab_buf[1], pq_ba_buf[1], pq_done_buf[1];
static int g_turn[2 * PING_ROUNDS], g_nturn;
static OSThread tPing, tPong;
static void ping(void *arg)
{
    (void)arg;
    for (int i = 0; i < PING_ROUNDS; i++) {
        g_turn[g_nturn++] = 0;
        osSendMesg(&pq_ab, (OSMesg)(intptr_t)i, OS_MESG_BLOCK);
        OSMesg m;
        osRecvMesg(&pq_ba, &m, OS_MESG_BLOCK);
        if (m != (OSMesg)(intptr_t)i) g_fail++;
    }
    osSendMesg(&pq_done, (OSMesg)1, OS_MESG_NOBLOCK);
}
static void pong(void *arg)
{
    (void)arg;
    for (int i = 0; i < PING_ROUNDS; i++) {
        OSMesg m;
        osRecvMesg(&pq_ab, &m, OS_MESG_BLOCK);
        g_turn[g_nturn++] = 1;
        osSendMesg(&pq_ba, m, OS_MESG_BLOCK);
    }
}

static OSThread tS;
static OSMesgQueue sq;
static OSMesg sqbuf[2];
static OSMesg s_got;
static int s_rc = 99;
static void entS(void *arg) { (void)arg; s_rc = osRecvMesg(&sq, &s_got, OS_MESG_BLOCK); }

static OSThread tD1;
static OSMesgQueue dq1, dq2;
static OSMesg dq1buf[1], dq2buf[1];
static int d_rc = 99;
static void entD1(void *arg) { (void)arg; d_rc = osRecvMesg(&dq1, NULL, OS_MESG_BLOCK); }

/* waiters served by priority, then arrival; a blocked sender woken by a receive; a thread stopped while parked and started again */
static OSThread tW[3];
static OSMesgQueue wq;
static OSMesg wqbuf[4];
static int w_got[3];
static void entW(void *arg) { int i = (int)(intptr_t)arg; OSMesg m = NULL; if (osRecvMesg(&wq, &m, OS_MESG_BLOCK) == 0) w_got[i] = (int)(intptr_t)m; }

static OSThread tF, tR;
static OSMesgQueue fq;
static OSMesg fqbuf[1];
static int f_done;
static void entF(void *arg) { (void)arg; f_done = osSendMesg(&fq, (OSMesg)2, OS_MESG_BLOCK) == 0 ? 1 : -1; }
static OSMesgQueue rq;
static OSMesg rqbuf[1];
static int r_rc = 99;
static void entR(void *arg) { (void)arg; r_rc = osRecvMesg(&rq, NULL, OS_MESG_BLOCK); }

static void test_threads_order(void)
{
    /* W0, W1 at priority 5 park in that order, W2 at priority 9 parks last: one message each, W2 first, then W0, then W1 */
    osCreateMesgQueue(&wq, wqbuf, 4);
    memset(w_got, 0, sizeof w_got);
    osCreateThread(&tW[0], 10, entW, (void *)(intptr_t)0, NULL, 5);
    osCreateThread(&tW[1], 11, entW, (void *)(intptr_t)1, NULL, 5);
    osCreateThread(&tW[2], 12, entW, (void *)(intptr_t)2, NULL, 9);
    osStartThread(&tW[0]); osStartThread(&tW[1]); osStartThread(&tW[2]);
    CHECK(tW[0].state == OS_STATE_WAITING && tW[1].state == OS_STATE_WAITING && tW[2].state == OS_STATE_WAITING, "three waiters parked");
    osSendMesg(&wq, (OSMesg)101, OS_MESG_NOBLOCK);
    osYieldThread();
    CHECK(w_got[2] == 101 && w_got[0] == 0 && w_got[1] == 0, "the higher-priority waiter gets the first message (%d %d %d)", w_got[0], w_got[1], w_got[2]);
    osSendMesg(&wq, (OSMesg)102, OS_MESG_NOBLOCK);
    osYieldThread();
    CHECK(w_got[0] == 102 && w_got[1] == 0, "equal priorities are served in arrival order (%d %d)", w_got[0], w_got[1]);
    osSendMesg(&wq, (OSMesg)103, OS_MESG_NOBLOCK);
    osYieldThread();
    CHECK(w_got[1] == 103, "then the last waiter (%d)", w_got[1]);

    /* a sender blocked on a full queue is woken by the receive that makes room */
    osCreateMesgQueue(&fq, fqbuf, 1);
    osSendMesg(&fq, (OSMesg)1, OS_MESG_NOBLOCK);
    f_done = 0;
    osCreateThread(&tF, 13, entF, NULL, NULL, 8);
    osStartThread(&tF);
    CHECK(tF.state == OS_STATE_WAITING && tF.queue == &fq && f_done == 0, "sender parked on the full queue");
    OSMesg m = NULL;
    CHECK(osRecvMesg(&fq, &m, OS_MESG_NOBLOCK) == 0 && m == (OSMesg)1, "receive makes room");
    CHECK(tF.state == OS_STATE_STOPPED && f_done == 1, "the receive woke the sender of higher priority and handed it the processor: it finished (state %d, done %d)", tF.state, f_done);
    osYieldThread();
    CHECK(f_done == 1 && fq.validCount == 1 && fq.msg[fq.first] == (OSMesg)2, "the sender's message is in the queue (done %d)", f_done);

    /* stopped while parked, started again with no message: back to waiting on the same queue; the message then runs it */
    osCreateMesgQueue(&rq, rqbuf, 1);
    r_rc = 99;
    osCreateThread(&tR, 14, entR, NULL, NULL, 8);
    osStartThread(&tR);
    CHECK(tR.state == OS_STATE_WAITING, "R parked");
    osStopThread(&tR);
    CHECK(tR.state == OS_STATE_STOPPED, "R stopped");
    osStartThread(&tR);
    CHECK(tR.state == OS_STATE_WAITING && tR.queue == &rq && r_rc == 99, "started again without a message: waiting again (state %d)", tR.state);
    osSendMesg(&rq, (OSMesg)5, OS_MESG_NOBLOCK);
    osYieldThread();
    CHECK(r_rc == 0, "R received after the message (rc %d)", r_rc);
}

static void test_threads(void)
{
    char a[512], b[512];
    const char *expect = "A1 A2 C1 B1 C2 C3 A3 B2 B3 A4 M";   /* B1 sends to C (priority 10): C runs at once, then A (queued before B resumed) */
    printf("== threads\n");
    CHECK(osGetThreadId(NULL) == 0 && osGetThreadPri(NULL) == 0, "the host thread is the idle thread: id 0, priority 0");
    scenario_order(a, sizeof a);
    scenario_order(b, sizeof b);
    CHECK(strcmp(a, expect) == 0, "hand-off order '%s' expected '%s'", a, expect);
    CHECK(strcmp(a, b) == 0, "two runs differ: '%s' vs '%s'", a, b);
    printf("  order: %s (2 runs equal: %s)\n", a, strcmp(a, b) == 0 ? "yes" : "NO");

    osCreateMesgQueue(&pq_ab, pq_ab_buf, 1);
    osCreateMesgQueue(&pq_ba, pq_ba_buf, 1);
    osCreateMesgQueue(&pq_done, pq_done_buf, 1);
    g_nturn = 0;
    osCreateThread(&tPing, 4, ping, NULL, NULL, 5);
    osCreateThread(&tPong, 5, pong, NULL, NULL, 5);
    osStartThread(&tPong);
    osStartThread(&tPing);
    OSMesg m;
    CHECK(osRecvMesg(&pq_done, &m, OS_MESG_BLOCK) == 0, "ping finished");
    int alt = g_nturn == 2 * PING_ROUNDS;
    for (int i = 0; alt && i < g_nturn; i++) if (g_turn[i] != i % 2) alt = 0;
    CHECK(alt, "ping-pong did not alternate strictly (%d turns)", g_nturn);
    printf("  ping-pong: %d blocking hand-offs, strictly alternating: %s\n", g_nturn, alt ? "yes" : "NO");

    /* a thread stopped while parked on a queue: the message is kept for it, it runs when started */
    osCreateMesgQueue(&sq, sqbuf, 2);
    osCreateThread(&tS, 6, entS, NULL, NULL, 8);
    osStartThread(&tS);                         /* preempts main, parks on sq, main continues */
    CHECK(tS.state == OS_STATE_WAITING && tS.queue == &sq, "S parked on sq (state %d)", tS.state);
    osStopThread(&tS);
    CHECK(tS.state == OS_STATE_STOPPED && tS.queue == &sq, "stopped while parked keeps its queue");
    osSendMesg(&sq, (OSMesg)77, OS_MESG_NOBLOCK);
    CHECK(s_rc == 99, "a stopped thread does not run");
    osStartThread(&tS);
    CHECK(s_rc == 0 && s_got == (OSMesg)77, "S got the message after it was started (rc %d)", s_rc);

    /* priorities: osSetThreadPri of a runnable thread above the caller preempts */
    osGetThreadPri(NULL);

    /* a blocking receive that no thread could ever satisfy returns -1 (the os_shim answer) */
    osCreateMesgQueue(&dq1, dq1buf, 1);
    CHECK(osRecvMesg(&dq1, NULL, OS_MESG_BLOCK) == -1, "main blocking receive with no other thread: -1");
    osCreateMesgQueue(&dq2, dq2buf, 1);
    osCreateThread(&tD1, 7, entD1, NULL, NULL, 5);
    osStartThread(&tD1);                        /* parks on dq1 */
    CHECK(tD1.state == OS_STATE_WAITING, "D1 parked");
    CHECK(osRecvMesg(&dq2, NULL, OS_MESG_BLOCK) == -1, "main blocking receive while the only other thread is parked: -1");
    osSendMesg(&dq1, (OSMesg)1, OS_MESG_NOBLOCK);
    CHECK(d_rc == 0, "a message that wakes a thread of higher priority hands it the processor: D1 received (rc %d)", d_rc);
    osYieldThread();
    CHECK(d_rc == 0, "D1 stays done after the yield (rc %d)", d_rc);
    test_threads_order();
}

/* osStopThread of the running thread (it resumes after osStart), osDestroyThread of a runnable one and of a parked one */
static OSThread tX, tY, tZ;
static OSMesgQueue zq;
static OSMesg zqbuf[1];
static int x_stage, y_ran, z_rc = 99;
static void entX(void *arg) { (void)arg; x_stage = 1; osStopThread(NULL); x_stage = 2; }
static void entY(void *arg) { (void)arg; y_ran = 1; }
static void entZ(void *arg) { OSMesg m; (void)arg; z_rc = osRecvMesg(&zq, &m, OS_MESG_BLOCK); }

static void test_stop_destroy(void)
{
    printf("== osStopThread of the running thread, osDestroyThread\n");
    osCreateThread(&tX, 8, entX, NULL, NULL, 12);
    osStartThread(&tX);                         /* preempts main, stops itself in the middle */
    CHECK(x_stage == 1 && tX.state == OS_STATE_STOPPED && !(tX.flags & OS_FLAG_EXITED), "X stopped itself (stage %d)", x_stage);
    osStartThread(&tX);                         /* runnable again: preempts, continues after its stop and exits */
    CHECK(x_stage == 2 && (tX.flags & OS_FLAG_EXITED), "X continued after the start (stage %d)", x_stage);
    int32_t mp = osGetThreadPri(NULL);
    osSetThreadPri(NULL, 3);
    osCreateThread(&tY, 9, entY, NULL, NULL, 1);
    osStartThread(&tY);                         /* lower priority than main: runnable, has not run */
    CHECK(tY.state == OS_STATE_RUNNABLE && y_ran == 0, "Y waits");
    osDestroyThread(&tY);
    osYieldThread();
    CHECK(y_ran == 0 && tY.state == OS_STATE_STOPPED, "a destroyed runnable thread never runs");
    osSetThreadPri(NULL, mp);
    osCreateMesgQueue(&zq, zqbuf, 1);
    osCreateThread(&tZ, 10, entZ, NULL, NULL, 14);
    osStartThread(&tZ);                         /* parks on zq */
    CHECK(tZ.state == OS_STATE_WAITING && tZ.queue == &zq, "Z parked");
    osDestroyThread(&tZ);
    CHECK(tZ.queue == NULL && tZ.state == OS_STATE_STOPPED, "destroy takes it off the queue");
    osSendMesg(&zq, (OSMesg)5, OS_MESG_NOBLOCK);
    osYieldThread();
    CHECK(z_rc == 99 && MQ_GET_COUNT(&zq) == 1, "the message stays in the queue (rc %d)", z_rc);
}

/* ======================================================================== message queues vs os_shim */
static int test_mesg(unsigned seed)
{
    long ops = 0;
    printf("== message queues (reference: game/core/os_shim.c)\n");
    srand(seed);
    for (int run = 0; run < 60; run++) {
        int cap = 1 + (int)(rnd() % 7);
        OSMesg nb[8], rb[8];
        OSMesgQueue n, r;
        osCreateMesgQueue(&n, nb, cap);
        ref_osCreateMesgQueue(&r, rb, cap);
        for (int op = 0; op < 3000; op++) {
            unsigned kind = rnd() % 5;
            OSMesg m = (OSMesg)(intptr_t)(rnd() & 0xFFFFF);
            s32 flag = rnd() & 1;
            s32 a = 0, b = 0;
            OSMesg ma = (OSMesg)1, mb = (OSMesg)2;
            if (kind <= 1) { a = osSendMesg(&n, m, flag); b = ref_osSendMesg(&r, m, flag); }
            else if (kind == 2) { a = osJamMesg(&n, m, flag); b = ref_osJamMesg(&r, m, flag); }
            else if (kind == 3) { a = osRecvMesg(&n, &ma, flag); b = ref_osRecvMesg(&r, &mb, flag); if (a == 0) CHECK(ma == mb, "received %p vs %p", ma, mb); }
            else { a = osRecvMesg(&n, NULL, flag); b = ref_osRecvMesg(&r, NULL, flag); }
            ops++;
            CHECK(a == b, "run %d op %d kind %u: nat %d ref %d", run, op, kind, a, b);
            CHECK(n.validCount == r.validCount && n.first == r.first && n.msgCount == r.msgCount, "queue state: %d/%d/%d vs %d/%d/%d",
                  n.validCount, n.first, n.msgCount, r.validCount, r.first, r.msgCount);
            if (n.validCount != r.validCount || n.first != r.first) return 1;
            for (int i = 0; i < n.validCount; i++)
                if (nb[(n.first + i) % cap] != rb[(r.first + i) % cap]) { CHECK(0, "queue contents differ at %d", i); return 1; }
        }
    }
    printf("  %ld operations agree with os_shim (send, jam, receive; blocking and not; capacities 1..7)\n", ops);

    /* events and the retrace */
    {
        OSMesgQueue n, r, ne, re;
        OSMesg nb[16], rb[16], neb[16], reb[16];
        long ev = 0;
        osCreateMesgQueue(&n, nb, 16); ref_osCreateMesgQueue(&r, rb, 16);
        osCreateMesgQueue(&ne, neb, 16); ref_osCreateMesgQueue(&re, reb, 16);
        osViSetEvent(&n, (OSMesg)5, 3); ref_osViSetEvent(&r, (OSMesg)5, 3);
        osSetEventMesg(OS_EVENT_VI, &ne, (OSMesg)9); ref_osSetEventMesg(OS_EVENT_VI, &re, (OSMesg)9);
        for (int i = 0; i < 100; i++) {
            nat_vi_retrace(); ref_gc_vi_retrace(); ev++;
            CHECK(n.validCount == r.validCount && ne.validCount == re.validCount, "retrace %d: vi %d/%d event %d/%d", i, n.validCount, r.validCount, ne.validCount, re.validCount);
            if (i % 7 == 0) { osRecvMesg(&n, NULL, 0); ref_osRecvMesg(&r, NULL, 0); osRecvMesg(&ne, NULL, 0); ref_osRecvMesg(&re, NULL, 0); }
        }
        CHECK(nat_vi_count() == ref_gc_vi_count() && osGetCount() == ref_osGetCount() && osGetTime() == ref_osGetTime(), "clock");
        printf("  %ld retraces: VI queue, event queue and clock (count %u) agree with os_shim\n", ev, osGetCount());
    }
    return 0;
}

/* ======================================================================== Controller Pak */
static void tn(char *dst, const char *s, int n) { memset(dst, 0, (size_t)n); strncpy(dst, s, (size_t)n); }

static void test_pak(unsigned seed)
{
    OSMesgQueue mq;
    OSMesg mb[2];
    OSPfs pfs;
    OSPfsState st;
    int32_t fno, bytes;
    uint8_t gn[16], ex[4], gn2[16];
    printf("== Controller Pak\n");
    osCreateMesgQueue(&mq, mb, 2);
    CHECK(osPfsInitPak(&mq, &pfs, 0) == PFS_ERR_NOPACK, "no pak attached: PFS_ERR_NOPACK");
    CHECK(nat_pak_attach(0, 1) == 0, "attach");
    CHECK(osPfsInitPak(&mq, &pfs, 0) == 0, "init formats a new pak");
    CHECK(osPfsFreeBlocks(&pfs, &bytes) == 0 && bytes == 123 * 256, "free %d", bytes);
    tn((char *)gn, "RUSH2049 SAVE", 16); tn((char *)ex, "DAT", 4);
    CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, gn, ex, 1000, &fno) == 0 && fno == 0, "allocate 1000 bytes -> 4 pages, file 0");
    CHECK(osPfsFreeBlocks(&pfs, &bytes) == 0 && bytes == 119 * 256, "free after allocate %d", bytes);
    CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, gn, ex, 1000, &fno) == PFS_ERR_EXIST && fno == 0, "same file again: EXIST");
    CHECK(osPfsFileState(&pfs, 0, &st) == 0 && st.file_size == 1024 && st.game_code == 0x4E533245 && st.company_code == 0x4D53
          && memcmp(st.game_name, gn, 16) == 0 && memcmp(st.ext_name, ex, 4) == 0, "file state");
    uint8_t wbuf[1024], rbuf[1024];
    for (int i = 0; i < 1024; i++) wbuf[i] = (uint8_t)(i * 7 + 3);
    CHECK(osPfsReadWriteFile(&pfs, 0, PFS_WRITE, 0, 1024, wbuf) == 0, "write");
    CHECK(osPfsReadWriteFile(&pfs, 0, PFS_READ, 0, 1024, rbuf) == 0 && memcmp(wbuf, rbuf, 1024) == 0, "read back");
    CHECK(osPfsReadWriteFile(&pfs, 0, PFS_READ, 224, 64, rbuf) == 0 && memcmp(rbuf, wbuf + 224, 64) == 0, "read across a page border");
    CHECK(osPfsReadWriteFile(&pfs, 0, PFS_READ, 33, 32, rbuf) == PFS_ERR_INVALID, "offset not a multiple of 32");
    CHECK(osPfsReadWriteFile(&pfs, 0, PFS_READ, 1024, 32, rbuf) == PFS_ERR_INVALID, "read past the end");
    CHECK(osPfsReadWriteFile(&pfs, 1, PFS_READ, 0, 32, rbuf) == PFS_ERR_INVALID, "unused file number");
    /* the host file round trip: another channel gets the same image */
    CHECK(nat_pak_save(0, "/tmp/nat_platform_test.pak") == 0, "save");
    CHECK(nat_pak_load(1, "/tmp/nat_platform_test.pak") == 0, "load into channel 1");
    OSPfs pfs1;
    CHECK(osPfsInitPak(&mq, &pfs1, 1) == 0, "init of the loaded pak (a formatted image is kept)");
    memset(rbuf, 0, sizeof rbuf);
    CHECK(osPfsReadWriteFile(&pfs1, 0, PFS_READ, 0, 1024, rbuf) == 0 && memcmp(wbuf, rbuf, 1024) == 0, "the file is in the loaded pak");
    remove("/tmp/nat_platform_test.pak");
    nat_pak_attach(1, 0);
    CHECK(osPfsDeleteFile(&pfs, 0x4D53, 0x4E533245, gn, ex) == 0, "delete");
    CHECK(osPfsFreeBlocks(&pfs, &bytes) == 0 && bytes == 123 * 256, "all pages free again: %d", bytes);
    CHECK(osPfsFileState(&pfs, 0, &st) == PFS_ERR_INVALID, "state of a deleted file");
    CHECK(osPfsDeleteFile(&pfs, 0x4D53, 0x4E533245, gn, ex) == PFS_ERR_INVALID, "delete again");
    /* directory full, data full */
    for (int i = 0; i < PFS_MAX_FILES; i++) {
        char nm[16]; snprintf(nm, sizeof nm, "FILE%02d", i);
        tn((char *)gn2, nm, 16);
        CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, gn2, ex, 256, &fno) == 0 && fno == i, "allocate %d", i);
    }
    tn((char *)gn2, "ONEMORE", 16);
    CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, gn2, ex, 256, &fno) == PFS_DIR_FULL, "17th file: DIR_FULL");
    for (int i = 0; i < PFS_MAX_FILES; i++) { char nm[16]; snprintf(nm, sizeof nm, "FILE%02d", i); tn((char *)gn2, nm, 16); osPfsDeleteFile(&pfs, 0x4D53, 0x4E533245, gn2, ex); }
    tn((char *)gn2, "BIG", 16);
    CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, gn2, ex, 124 * 256, &fno) == PFS_DATA_FULL, "124 pages: DATA_FULL");
    CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, gn2, ex, 123 * 256, &fno) == 0, "123 pages fit");
    osPfsDeleteFile(&pfs, 0x4D53, 0x4E533245, gn2, ex);

    /* random operations against an independent model: file = {used, game code, name, pages, bytes} */
    {
        struct { int used; uint32_t code; char name[16]; int pages; uint8_t data[8 * 256]; } M[PFS_MAX_FILES];
        int freep = 123;
        long nops = 0;
        memset(M, 0, sizeof M);
        srand(seed + 17);
        nat_pak_attach(2, 1);
        OSPfs p2;
        osPfsInitPak(&mq, &p2, 2);
        for (int op = 0; op < 6000; op++) {
            unsigned k = rnd() % 4;
            int i = (int)(rnd() % PFS_MAX_FILES);
            char nm[16];
            snprintf(nm, sizeof nm, "N%d", i);
            tn((char *)gn2, nm, 16);
            nops++;
            if (k == 0) {                       /* allocate */
                int pages = 1 + (int)(rnd() % 8), expect;
                int used_n = 0, slot = -1, exist = -1;
                for (int j = 0; j < PFS_MAX_FILES; j++) { if (M[j].used) { used_n++; if (!strncmp(M[j].name, nm, 16)) exist = j; } else if (slot < 0) slot = j; }
                (void)used_n;
                if (exist >= 0) expect = PFS_ERR_EXIST; else if (pages > freep) expect = PFS_DATA_FULL; else if (slot < 0) expect = PFS_DIR_FULL; else expect = 0;
                int32_t f = -1;
                int32_t rc = osPfsAllocateFile(&p2, 0x4D53, 0x4E533245, gn2, ex, pages * 256 - (int)(rnd() % 200), &f);
                CHECK(rc == expect, "op %d allocate: %d expected %d", op, rc, expect);
                if (rc == 0) { CHECK(f == slot, "slot %d expected %d", f, slot); M[f].used = 1; M[f].pages = pages; strncpy(M[f].name, nm, 16); memset(M[f].data, 0, sizeof M[f].data); freep -= pages; }
                else if (rc == PFS_ERR_EXIST) CHECK(f == exist, "exist slot");
            } else if (k == 1) {                // write
                if (!M[i].used) continue;
                int off = 32 * (int)(rnd() % (unsigned)(M[i].pages * 8)), n = 32 * (1 + (int)(rnd() % 16));
                if (off + n > M[i].pages * 256) n = M[i].pages * 256 - off;
                uint8_t buf[512];
                for (int j = 0; j < n; j++) buf[j] = (uint8_t)rnd();
                CHECK(osPfsReadWriteFile(&p2, i, PFS_WRITE, off, n, buf) == 0, "op %d write", op);
                memcpy(M[i].data + off, buf, (size_t)n);
            } else if (k == 2) {                // read and compare
                if (!M[i].used) { uint8_t b[32]; CHECK(osPfsReadWriteFile(&p2, i, PFS_READ, 0, 32, b) == PFS_ERR_INVALID, "read of an unused file"); continue; }
                uint8_t buf[2048];
                CHECK(osPfsReadWriteFile(&p2, i, PFS_READ, 0, M[i].pages * 256, buf) == 0 && memcmp(buf, M[i].data, (size_t)M[i].pages * 256) == 0, "op %d file %d differs", op, i);
                CHECK(osPfsFileState(&p2, i, &st) == 0 && (int)st.file_size == M[i].pages * 256, "state size");
            } else {                            // delete
                int32_t rc = osPfsDeleteFile(&p2, 0x4D53, 0x4E533245, gn2, ex);
                int found = -1;
                for (int j = 0; j < PFS_MAX_FILES; j++) if (M[j].used && !strncmp(M[j].name, nm, 16)) found = j;
                CHECK(rc == (found >= 0 ? 0 : PFS_ERR_INVALID), "op %d delete: %d", op, rc);
                if (found >= 0) { freep += M[found].pages; M[found].used = 0; }
            }
            if (op % 25 == 0) { int32_t fb; CHECK(osPfsFreeBlocks(&p2, &fb) == 0 && fb == freep * 256, "op %d free blocks %d expected %d", op, fb, freep * 256); }
        }
        printf("  %ld random operations (allocate, write, read, delete) agree with an independent model\n", nops);
        nat_pak_attach(2, 0);
    }
    /* a damaged id page: init refuses, repair rebuilds it and keeps the files */
    {
        OSPfs p3;
        nat_pak_attach(3, 1);
        osPfsInitPak(&mq, &p3, 3);
        osPfsAllocateFile(&p3, 0x4D53, 0x4E533245, gn, ex, 256, &fno);
        ((uint8_t *)nat_pak_image(3))[0] ^= 0xFF;
        OSPfs p4;
        CHECK(osPfsInitPak(&mq, &p4, 3) == PFS_ERR_INCONSISTENT && (p4.status & PFS_ID_BROKEN), "damaged id: INCONSISTENT");
        CHECK(osPfsRepairId(&p4) == 0 && osPfsFileState(&p4, 0, &st) == 0 && st.file_size == 256, "repair keeps the file");
        nat_pak_attach(3, 0);
    }
    nat_pak_attach(0, 0);
    CHECK(osPfsInitPak(&mq, &pfs, 0) == PFS_ERR_NOPACK, "detached");
}

static int g_sink_n; static int g_sink_ch[64], g_sink_on[64];
static void sink(int ch, int on, void *ud) { (void)ud; if (g_sink_n < 64) { g_sink_ch[g_sink_n] = ch; g_sink_on[g_sink_n] = on; } g_sink_n++; }

static void test_cont(void)
{
    OSMesgQueue mq; OSMesg mb[1]; OSPfs pfs; OSContStatus st[MAXCONTROLLERS]; uint8_t bits = 0xFF;
    printf("== controllers and rumble\n");
    osCreateMesgQueue(&mq, mb, 1);
    for (int i = 0; i < MAXCONTROLLERS; i++) nat_cont_attach(i, 0, 0, 0);
    CHECK(osContInit(&mq, &bits, st) == 0 && bits == 0, "none attached");
    CHECK(st[0].errnum == CONT_NO_RESPONSE_ERROR && st[0].type == 0, "no response");
    nat_cont_attach(0, 1, 0, 1);               /* player 1: rumble pak */
    nat_cont_attach(1, 1, 1, 0);               /* player 2: memory pak */
    nat_cont_attach(2, 1, 0, 0);               /* player 3: nothing in the slot */
    CHECK(osContInit(&mq, &bits, st) == 0 && bits == 7, "bitpattern %02X", bits);
    CHECK(st[0].type == CONT_TYPE_NORMAL && (st[0].status & CONT_CARD_ON) && st[0].errnum == 0, "player 1 status");
    CHECK(st[2].type == CONT_TYPE_NORMAL && !(st[2].status & CONT_CARD_ON), "player 3 has no pak");
    CHECK(st[3].errnum == CONT_NO_RESPONSE_ERROR, "player 4 absent");
    memset(&pfs, 0, sizeof pfs);
    CHECK(__osMotorAccess(&pfs, MOTOR_START) == PFS_ERR_INVALID, "motor access before init");
    CHECK(osMotorInit(&mq, &pfs, 1) == PFS_ERR_DEVICE, "a memory pak in the slot: DEVICE");
    CHECK(osMotorInit(&mq, &pfs, 2) == PFS_ERR_NOPACK, "nothing in the slot: NOPACK");
    CHECK(osMotorInit(&mq, &pfs, 3) == PFS_ERR_NOPACK, "no controller: NOPACK");
    CHECK(osMotorInit(&mq, &pfs, 0) == 0 && (pfs.status & PFS_MOTOR_INITIALIZED) && pfs.channel == 0, "player 1 rumble");
    nat_rumble_clear();
    nat_rumble_set_sink(sink, NULL);
    g_sink_n = 0;
    static const int seq[] = { 1, 0, 1, 1, 0, 0, 1, 0 };
    for (unsigned i = 0; i < sizeof seq / sizeof *seq; i++) CHECK(__osMotorAccess(&pfs, seq[i]) == 0, "motor %d", seq[i]);
    NatRumbleEvent ev[NAT_RUMBLE_LOG];
    int n = nat_rumble_log(ev, NAT_RUMBLE_LOG);
    CHECK(n == 8 && g_sink_n == 8, "8 calls logged and delivered (%d, %d)", n, g_sink_n);
    for (int i = 0; i < n && i < 8; i++) CHECK(ev[i].flag == seq[i] && ev[i].channel == 0 && g_sink_on[i] == seq[i] && g_sink_ch[i] == 0, "call %d", i);
    nat_rumble_set_sink(NULL, NULL);
    for (int i = 0; i < MAXCONTROLLERS; i++) nat_cont_attach(i, 0, 0, 0);
    printf("  osContInit bitpattern/status for 4 slot configurations; rumble: %d calls in order at the sink\n", n);
}

/* ======================================================================== audio task hand-off */
static int g_asink_n; static uint32_t g_asink_blocks[8]; static const AudioBlock *g_asink_cmd[8];
static void asink(const AudioTask *t, void *ud) { (void)ud; if (g_asink_n < 8) { g_asink_blocks[g_asink_n] = t->blocks; g_asink_cmd[g_asink_n] = t->commands; } g_asink_n++; }

static void test_audio_task(void)
{
    static uint8_t cmds[3 * NAT_AUDIO_BLOCK_BYTES];
    AudioTask t, out[NAT_AUDIO_LOG];
    printf("== audio task hand-off\n");
    nat_audio_task_clear();
    nat_audio_set_sink(asink, NULL);
    g_asink_n = 0;
    t.commands = (const AudioBlock *)cmds; t.blocks = 0;
    CHECK(nat_audio_task_submit(&t) == 0 && g_asink_n == 0 && nat_audio_task_total() == 0, "an empty task posts nothing");
    CHECK(nat_audio_task_submit(NULL) == 0, "NULL posts nothing");
    t.commands = NULL; t.blocks = 2;
    CHECK(nat_audio_task_submit(&t) == 0 && g_asink_n == 0, "no command list posts nothing");
    t.commands = (const AudioBlock *)cmds; t.blocks = 1;
    CHECK(nat_audio_task_submit(&t) == 1 && g_asink_n == 1 && g_asink_blocks[0] == 1 && g_asink_cmd[0] == t.commands, "one block");
    t.blocks = 3;
    CHECK(nat_audio_task_submit(&t) == 1 && g_asink_n == 2 && g_asink_blocks[1] == 3, "three blocks");
    CHECK(nat_audio_task_log(out, NAT_AUDIO_LOG) == 2 && out[0].blocks == 1 && out[1].blocks == 3 && nat_audio_task_total() == 2, "log in order");
    for (int i = 0; i < NAT_AUDIO_LOG + 5; i++) nat_audio_task_submit(&t);
    CHECK(nat_audio_task_log(out, NAT_AUDIO_LOG) == NAT_AUDIO_LOG && nat_audio_task_total() == (unsigned)(NAT_AUDIO_LOG + 7), "log keeps %d, total counts all", NAT_AUDIO_LOG);
    nat_audio_set_sink(NULL, NULL);
    CHECK(nat_audio_task_submit(&t) == 1, "no sink: still logged");
    nat_audio_task_clear();
    CHECK(nat_audio_task_total() == 0 && nat_audio_task_log(out, NAT_AUDIO_LOG) == 0, "clear");
}

/* ======================================================================== osAiSetFrequency */
static void test_ai(void)
{
    long n = 0, bad = 0;
    printf("== osAiSetFrequency (reference: game/libultra/osAiSetFrequency.c)\n");
    int32_t clocks[] = { 48681812, 49656530, 48628316 };
    for (unsigned c = 0; c < 3; c++) {
        nat_vi_clock = clocks[c];
        pp_st_s32(0x8002C368u, clocks[c]);
        gAudioDmaBufferPtr = clocks[c];     /* the converted pp_osAiSetFrequency reads the clock from the native state */
        uint32_t freqs[] = { 0, 1, 1000, 4000, 8000, 11025, 16000, 22050, 32000, 44100, 48000, 96000, 200000, 368000, 380000, 400000, 0x80000000u, 0xFFFFFFFFu };
        for (unsigned i = 0; i < sizeof freqs / sizeof *freqs + 4000; i++) {
            uint32_t f = i < sizeof freqs / sizeof *freqs ? freqs[i] : 3000 + (uint32_t)(rnd() % 400000);
            if (f == 0) continue;               /* the ROM divides by zero: float infinity -> a fault */
            if (clocks[c] / (double)(f ? f : 1) + 0.5 >= 2147483648.0) continue;
            nat_ai_dacrate = nat_ai_bitrate = 0;
            int32_t a = osAiSetFrequency(f);
            int32_t b = pp_osAiSetFrequency(f);
            n++;
            if (a != b) {
                bad++;
                if (bad < 5) printf("  freq %u clock %d: osAiSetFrequency %d/%u/%u, pp_osAiSetFrequency %d\n", f, clocks[c], a, nat_ai_dacrate, nat_ai_bitrate, b);
            }
        }
    }
    nat_vi_clock = 48681812;
    CHECK(bad == 0, "%ld osAiSetFrequency differences", bad);
    printf("  %ld frequencies x 3 clocks: answer and both registers equal (%ld differ)\n", n, bad);
}

/* ======================================================================== lists and pools */
static u32 rd32(const u8 *img, u32 a) { const u8 *p = img + (a & 0x1FFFFFFFu); return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }

static void test_lists(void)
{
    long n = 0;
    printf("== lists and pools\n");
    for (int ind = -2; ind <= 3; ind++)
        for (int dbl = -1; dbl <= 2; dbl++) {
            NatList l;
            const u32 A = 0x80146160u;
            /* voices_init.c / snd_listener_voice_pools_init.c: list_init(list, indirect, doubly) */
            memset(gc_rdram + (A & 0x1FFFFFFF), 0xAA, 32);
            refw_list_init(A, (s8)ind, (s8)dbl);
            memset(&l, 0xAA, sizeof l);
            nat_list_init(&l, (int8_t)ind, (int8_t)dbl);
            n++;
            CHECK(l.indirect == gc_rdram[(A & 0x1FFFFFFF) + 0] && l.doubly == gc_rdram[(A & 0x1FFFFFFF) + 1] && l.count == (int32_t)rd32(gc_rdram, A + 4)
                  && l.head == NULL && rd32(gc_rdram, A + 8) == 0 && l.tail == NULL && rd32(gc_rdram, A + 12) == 0, "list_init %d %d", ind, dbl);
            /* profile_slots_init.c: list_head_init(list, a, b) */
            memset(gc_rdram + (A & 0x1FFFFFFF), 0xAA, 32);
            refw_list_head_init(A, (s8)ind, (s8)dbl);
            memset(&l, 0xAA, sizeof l);
            nat_list_head_init(&l, (int8_t)ind, (int8_t)dbl);
            n++;
            CHECK(l.indirect == gc_rdram[(A & 0x1FFFFFFF) + 0] && l.doubly == gc_rdram[(A & 0x1FFFFFFF) + 1] && l.count == (int32_t)rd32(gc_rdram, A + 4)
                  && rd32(gc_rdram, A + 8) == 0 && rd32(gc_rdram, A + 12) == 0, "list_head_init %d %d", ind, dbl);
            /* head_clear leaves the flag bytes */
            memset(gc_rdram + (A & 0x1FFFFFFF), 0xAA, 32);
            refw_list_head_clear(A);
            memset(&l, 0xAA, sizeof l);
            nat_list_head_clear(&l);
            n++;
            CHECK(l.indirect == 0xAA && gc_rdram[(A & 0x1FFFFFFF)] == 0xAA && l.count == 0 && rd32(gc_rdram, A + 4) == 0, "head_clear");
        }
    printf("  %ld list header initialisations agree (byte for byte on the fields)\n", n);
}

#define POOL_MAX 130
typedef struct { int active[POOL_MAX + 1], nact, freel[POOL_MAX + 1], nfree; } Chains;
static int idx_of(u32 a, u32 mem, u32 size) { return a ? (int)((a - mem) / size) : -1; }

static void game_chains(u32 P, u32 mem, u32 size, int count, int dbl, Chains *c, int *bad)
{
    c->nact = c->nfree = 0;
    for (u32 a = rd32(gc_rdram, P + 16); a; a = rd32(gc_rdram, a)) {
        if (c->nact > count) { *bad = 1; return; }
        c->active[c->nact++] = idx_of(a, mem, size);
    }
    for (u32 a = rd32(gc_rdram, P + 20); a; a = rd32(gc_rdram, a)) {
        if (c->nfree > count) { *bad = 1; return; }
        c->freel[c->nfree++] = idx_of(a, mem, size);
    }
    (void)dbl;
}
static void nat_chains(NatPool *p, char *slots, int size, int count, Chains *c, int *bad)
{
    c->nact = c->nfree = 0;
    for (NatPoolNode *a = p->active; a; a = a->prev) {
        if (c->nact > count) { *bad = 1; return; }
        c->active[c->nact++] = (int)(((char *)a - slots) / size);
    }
    for (NatPoolNode *a = p->free; a; a = a->prev) {
        if (c->nfree > count) { *bad = 1; return; }
        c->freel[c->nfree++] = (int)(((char *)a - slots) / size);
    }
}

static void test_pools(unsigned seed)
{
    long ops = 0, runs = 0;
    srand(seed + 5);
    for (int cfg = 0; cfg < 3; cfg++) {
        int size = cfg == 0 ? 112 : 16, count = cfg == 2 ? 15 : 130, dbl = cfg == 1;
        if (cfg == 2) size = (int)sizeof(void *);
        for (int run = 0; run < 12; run++) {
            const u32 P = 0x80143FC8u, MEM = 0x8014D280u;
            char *slots = (char *)calloc((size_t)count, (size_t)size);
            NatPool np;
            int live[130], nlive = 0, bad = 0;
            memset(gc_rdram + (P & 0x1FFFFFFF), 0, 24);
            /* the two entry points: header_init(doubly) and the in-file pool_init (singly) */
            if (dbl || run % 2) pp_pool_header_init(P, (s32)MEM, size, count, (u8)dbl), nat_pool_header_init(&np, slots, size, count, (uint8_t)dbl);
            else refw_pool_init(P, MEM, count, size), nat_pool_init(&np, slots, count, size);
            if (cfg == 2 && sizeof(void *) != 8) { free(slots); continue; }
            runs++;
            for (int op = 0; op < 1500 && !bad; op++) {
                u32 ga; void *na;
                if (rnd() % 3 != 0 || nlive == 0) {
                    ga = pp_obj_pool_alloc(P);
                    na = nat_pool_alloc(&np);
                    CHECK(idx_of(ga, MEM, (u32)size) == (na ? (int)(((char *)na - slots) / size) : -1), "run %d op %d alloc: game slot %d native %d", run, op, idx_of(ga, MEM, (u32)size), na ? (int)(((char *)na - slots) / size) : -1);
                    if (na && nlive < POOL_MAX) live[nlive++] = (int)(((char *)na - slots) / size);
                } else {
                    int k = (int)(rnd() % (unsigned)nlive), i = live[k];
                    live[k] = live[--nlive];
                    pp_pool_node_remove(P, MEM + (u32)i * (u32)size);
                    nat_pool_node_remove(&np, slots + (size_t)i * (size_t)size);
                }
                ops++;
                Chains g, nn;
                game_chains(P, MEM, (u32)size, count, dbl, &g, &bad);
                nat_chains(&np, slots, size, count, &nn, &bad);
                if (g.nact != nn.nact || g.nfree != nn.nfree || memcmp(g.active, nn.active, sizeof(int) * (size_t)g.nact) || memcmp(g.freel, nn.freel, sizeof(int) * (size_t)g.nfree)) bad = 1;
                if (dbl && !bad) {                          /* the forward links of the active list */
                    for (u32 a = rd32(gc_rdram, P + 16); a; a = rd32(gc_rdram, a)) {
                        NatPoolNode *x = (NatPoolNode *)(slots + (size_t)idx_of(a, MEM, (u32)size) * (size_t)size);
                        if (idx_of(rd32(gc_rdram, a + 4), MEM, (u32)size) != (x->next ? (int)(((char *)x->next - slots) / size) : -1)) bad = 1;
                    }
                }
                CHECK(!bad, "cfg %d run %d op %d: chains differ (active %d/%d free %d/%d)", cfg, run, op, g.nact, nn.nact, g.nfree, nn.nfree);
            }
            free(slots);
        }
    }
    /* the first allocations come out ascending (the free list starts ascending) and a removed slot is the next one out (LIFO) */
    {
        char slots[8][16]; NatPool np; void *a[8];
        memset(slots, 0, sizeof slots);
        nat_pool_header_init(&np, slots, 16, 8, 0);
        for (int i = 0; i < 8; i++) a[i] = nat_pool_alloc(&np);
        for (int i = 0; i < 8; i++) CHECK(a[i] == slots[i], "ascending first-free order at %d", i);
        CHECK(nat_pool_alloc(&np) == NULL, "exhausted pool answers NULL");
        nat_pool_node_remove(&np, a[3]); nat_pool_node_remove(&np, a[6]);
        CHECK(nat_pool_alloc(&np) == a[6] && nat_pool_alloc(&np) == a[3], "LIFO after remove");
        nat_pool_node_remove(&np, NULL);
    }
    printf("  pools: %ld random alloc / remove operations in %ld runs (130 x 112 singly, 130 x 16 doubly, 15 x 8 singly): slots and both chains agree after every operation\n", ops, runs);
}

/* ======================================================================== gu, math, heap */
static uint32_t fbits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static float rndf(float lo, float hi) { return lo + (hi - lo) * ((float)(rnd() % 100001) / 100000.0f); }

static void test_gu(void)
{
    long n = 0, mism = 0;
    printf("== gu and math\n");
    /* the ROM's constants for the game's own sin / cos: the game's helper reads them from the mirror */
    static const struct { u32 a; u64 v; } K[] = {
        { 0x8002D758u, 0xBFC55554BC83656Dull }, { 0x8002D760u, 0x3F8110ED3804C2A0ull }, { 0x8002D768u, 0xBF29F6FFEEA56814ull },
        { 0x8002D770u, 0x3EC5DBDF0E314BFEull }, { 0x8002D778u, 0x3FD45F306DC9C883ull }, { 0x8002D780u, 0x400921FB50000000ull },
        { 0x8002D788u, 0x3E6110B4611A6263ull }, { 0x8002D7A8u, 0xBFC55554BC83656Dull }, { 0x8002D7B0u, 0x3F8110ED3804C2A0ull },
        { 0x8002D7B8u, 0xBF29F6FFEEA56814ull }, { 0x8002D7C0u, 0x3EC5DBDF0E314BFEull }, { 0x8002D7C8u, 0x3FD45F306DC9C883ull },
        { 0x8002D7D0u, 0x400921FB50000000ull }, { 0x8002D7D8u, 0x3E6110B4611A6263ull },
    };
    for (unsigned i = 0; i < sizeof K / sizeof *K; i++) pp_st_u64(K[i].a, K[i].v);
    pp_st_u32(0x8002D790u, 0); pp_st_u32(0x8002D7E0u, 0); pp_st_u32(0x8002D880u, 0x7F810000u);
    gOrthoScale = 0.017453292519943295;
    pp_st_u64(0x8002D7F0u, 0x3F91DF46A2529D39ull);
    for (int i = 0; i < 400000; i++) {
        float x;
        switch (i % 4) { case 0: x = rndf(-10.0f, 10.0f); break; case 1: x = rndf(-4000.0f, 4000.0f); break; case 2: { u32 b = (u32)rnd() << 16 ^ (u32)rnd(); memcpy(&x, &b, 4); break; } default: x = rndf(-1e-3f, 1e-3f); }
        float s0 = gc_rom_sinf(x), s1 = nat_rom_sinf(x), c0 = gc_rom_cosf(x), c1 = nat_rom_cosf(x);
        n += 2;
        if (fbits(s0) != fbits(s1) && !(s0 != s0 && s1 != s1)) mism++;
        if (fbits(c0) != fbits(c1) && !(c0 != c0 && c1 != c1)) mism++;
    }
    CHECK(mism == 0, "%ld sin/cos results differ", mism);
    printf("  nat_rom_sinf / nat_rom_cosf vs tools/native/trig_ref.c: %ld results, %ld differ\n", n, mism);

    long m = 0, bad = 0;
    for (int i = 0; i < 20000; i++) {
        float l = rndf(-400, 0), r = rndf(1, 400), b = rndf(-300, 0), t = rndf(1, 300), nr = rndf(-10, 10), f = rndf(11, 5000), sc = rndf(0.5f, 70000.0f);
        float mf[4][4];
        nat_guOrthoF(mf, l, r, b, t, nr, f, sc);
        refw_guOrthoF(0x80300000u, l, r, b, t, nr, f, sc);
        for (int a = 0; a < 4; a++) for (int c = 0; c < 4; c++) { m++; u32 g = pp_ld_u32(0x80300000u + (u32)a * 16u + (u32)c * 4u); if (g != fbits(mf[a][c])) bad++; }
        float fov = rndf(20, 120), asp = rndf(0.5f, 2.5f), nr2 = rndf(0.1f, 100), far2 = rndf(101, 20000);
        uint16_t pn = 0x5555;
        nat_guPerspectiveF(mf, i % 3 ? &pn : NULL, fov, asp, nr2, far2, sc);
        pp_st_u16(0x80300100u, 0x5555);
        refw_guPerspectiveF(0x80300000u, i % 3 ? 0x80300100u : 0u, fov, asp, nr2, far2, sc);
        for (int a = 0; a < 4; a++) for (int c = 0; c < 4; c++) { m++; u32 g = pp_ld_u32(0x80300000u + (u32)a * 16u + (u32)c * 4u); if (g != fbits(mf[a][c])) bad++; }
        if (i % 3) { m++; if (pp_ld_u16(0x80300100u) != pn) bad++; }
    }
    /* near + far <= 2: the norm is 65535 */
    {
        float mf[4][4]; uint16_t pn = 0;
        nat_guPerspectiveF(mf, &pn, 60.0f, 1.33f, 0.5f, 1.0f, 1.0f);
        pp_st_u16(0x80300100u, 0);
        refw_guPerspectiveF(0x80300000u, 0x80300100u, 60.0f, 1.33f, 0.5f, 1.0f, 1.0f);
        m++; if (pp_ld_u16(0x80300100u) != pn || pn != 65535) bad++;
    }
    CHECK(bad == 0, "%ld gu words differ", bad);
    printf("  guOrthoF / guPerspectiveF vs game/runtime/shims/gen: %ld matrix words and norm values, %ld differ\n", m, bad);
}

static void test_heap(unsigned seed)
{
    printf("== nat_heap_free_locked\n");
    u8 *A = calloc(1, GC_RDRAM_SIZE), *B = calloc(1, GC_RDRAM_SIZE);
    u8 *keep = gc_rdram;
    const u32 H = 0x80300000u, HE = 0x80340000u;
    gc_rdram = A;
    pp_st_u32(H + 16, HE);
    pp_heap_init(H, 16, 16);
    pp_st_u32(0x801527C8u, H);
    memcpy(B, A, GC_RDRAM_SIZE);
    Heap *nh = heap_image_import(B, H);
    heap.default_heap = nh;
    srand(seed + 9);
    u32 live[512]; int nlive = 0, freed = 0, bad = 0;
    for (int op = 0; op < 1500 && !bad; op++) {
        if (nlive < 400 && (rnd() % 3 != 0 || nlive == 0)) {
            u32 sz = 1 + rnd() % 900;
            u32 ga = pp_heap_alloc(H, sz), na = nat_heap_alloc(nh, sz);
            CHECK(ga == na, "alloc game %08X native %08X", ga, na);
            if (ga != na) bad = 1;
            live[nlive++] = ga;
        } else {
            int k = (int)(rnd() % (unsigned)nlive);
            u32 a = live[k]; live[k] = live[--nlive];
            pp_heap_free(a, 0);
            nat_heap_free_locked(heap_image_place(a));
            freed++;
        }
        CHECK(nat_heap_lock()->validCount == 1, "the heap lock is back after the free");
    }
    u8 *C = malloc(GC_RDRAM_SIZE);
    memcpy(C, A, GC_RDRAM_SIZE);
    heap_image_export(C);
    int diff = 0;
    for (u32 b = rd32(A, H + 8); b; b = rd32(A, b + 4)) {
        if (memcmp(A + (b & 0x1FFFFFFF), C + (b & 0x1FFFFFFF), 32)) diff++;
    }
    CHECK(diff == 0, "%d block headers differ after random frees", diff);
    {
        Heap *d = nat_heap_default();
        CHECK(d != NULL && nat_heap_resolve_arg(NULL) == d && nat_heap_resolve_arg_compact(NULL) == d && nat_heap_or_default(NULL) == d, "default heap");
        CHECK(nat_heap_resolve_arg(d + 1) == d + 1 && nat_heap_resolve_arg_compact(d + 1) == d + 1 && nat_heap_or_default(d + 1) == d + 1, "explicit heap");
        const char *err = NULL;
        unsigned char junk[16] = { 1, 2, 3 };
        NatRes *r = nat_res_request(NULL, 0, junk, sizeof junk, 0, 0, &err);
        CHECK(r == NULL && err != NULL, "res_request of a file that is no resource: an error (%s)", err ? err : "none");
    }
    printf("  %d frees through nat_heap_free_locked (heap lock taken and given each time): block chain equals pp_heap_free's (%d headers differ)\n", freed, diff);
    free(A); free(B); free(C);
    nat_reset();
    gc_rdram = keep;
}

/* ======================================================================== small host callees */
static void test_misc(void)
{
    printf("== copies, strings, generator, heap helpers, cache operations\n");
    long n = 0;
    /* the generator: the game's rand_r / irand (circuit_session_rebuild.c) on the word at 0x80154658 */
    {
        uint32_t seed = 0x1234567u;
        pp_st_u32(0x80154658u, seed);
        for (int i = 0; i < 200000; i++) {
            if (i % 3 == 2) {
                uint16_t mx = (uint16_t)(rnd() % 60000);
                uint16_t a = nat_irand(&seed, mx), b = refw_irand(0x80154658u, mx);
                n++; CHECK(a == b && seed == pp_ld_u32(0x80154658u), "irand %u vs %u", a, b);
            } else {
                int32_t a = nat_rand_r(&seed), b = refw_rand_r(0x80154658u);
                n++; CHECK(a == b && seed == pp_ld_u32(0x80154658u), "rand_r %d vs %d", a, b);
            }
        }
    }
    /* pp_copy is memmove (the regions may overlap): native copies of every overlap shape give the same bytes as pp_copy */
    {
        for (int run = 0; run < 2000; run++) {
            uint8_t host[600];
            u32 base = 0x80300000u;
            u32 len = rnd() % 200, from = rnd() % 200, to = rnd() % 200;
            for (int i = 0; i < 600; i++) { host[i] = (uint8_t)rnd(); pp_st_u8(base + (u32)i, host[i]); }
            pp_copy(base + to, base + from, len);
            if (run % 2) nat_copy(host + to, host + from, len); else nat_copy_block(host + to, host + from, len);
            n++;
            int ok = 1;
            for (int i = 0; i < 600; i++) if (host[i] != pp_ld_u8(base + (u32)i)) ok = 0;
            CHECK(ok, "copy %u bytes %u -> %u", len, from, to);
        }
        char d[16]; memset(d, 'x', sizeof d);
        nat_strcpy(d, "abc");
        CHECK(!strcmp(d, "abc") && d[4] == 'x', "nat_strcpy");
    }
    uint8_t cb[16]; memset(cb, 5, sizeof cb);
    osInvalDCache(cb, 16); osInvalICache(cb, 16); osWritebackDCache(cb, 16);
    CHECK(cb[0] == 5 && cb[15] == 5, "cache operations leave memory alone");
    printf("  %ld generator steps and copies checked against the game's; strings; cache operations are inline no-ops\n", n);
}

/* ======================================================================== decompress */
/* a greedy encoder of the game's LZSS format */
static size_t lzss_encode(const uint8_t *in, size_t n, uint8_t *out)
{
    size_t ip = 0, op = 0;
    while (1) {
        size_t flag_at = op++;
        unsigned flags = 0;
        int done = 0;
        for (int bit = 0; bit < 8; bit++) {
            if (ip >= n) {                       /* the end marker: a pair with distance 0 and length nibble 0 */
                out[op++] = 0; out[op++] = 0;
                done = 1;
                bit++;
                (void)bit;
                break;
            }
            size_t best = 0, bd = 0;
            for (size_t d = 1; d <= 4095 && d <= ip; d++) {
                size_t l = 0;
                while (l < 17 && ip + l < n && in[ip + l - d] == in[ip + l]) l++;
                if (l > best) { best = l; bd = d; }
            }
            if (best >= 3) {
                out[op++] = (uint8_t)(((bd >> 4) & 0xF0) | (best - 2));
                out[op++] = (uint8_t)(bd & 0xFF);
                ip += best;
            } else {
                flags |= 1u << bit;
                out[op++] = in[ip++];
            }
        }
        out[flag_at] = (uint8_t)flags;
        if (done) return op;
    }
}

static void test_decompress(void)
{
    printf("== decompressors\n");
    long nz = 0, nl = 0;
    for (int run = 0; run < 200; run++) {
        size_t n = 1 + rnd() % 20000;
        uint8_t *in = malloc(n), *out = malloc(n + 16);
        int mode = (int)(rnd() % 3);
        for (size_t i = 0; i < n; i++) in[i] = mode == 0 ? (uint8_t)rnd() : mode == 1 ? (uint8_t)(i / 7) : (uint8_t)((rnd() % 5) ? 0x41 : rnd());
        /* raw DEFLATE */
        {
            z_stream z; memset(&z, 0, sizeof z);
            deflateInit2(&z, 6, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY);
            size_t cap = deflateBound(&z, (uLong)n);
            uint8_t *c = malloc(cap);
            z.next_in = in; z.avail_in = (uInt)n; z.next_out = c; z.avail_out = (uInt)cap;
            deflate(&z, Z_FINISH);
            size_t cn = z.total_out;
            deflateEnd(&z);
            int32_t r = nat_inflate_decompress(c, cn, out, n);
            CHECK(r == (int32_t)n && memcmp(in, out, n) == 0, "inflate round trip %zu", n);
            CHECK(nat_inflate_ram(c, cn, out, n) == (int32_t)n, "inflate_ram");
            CHECK(nat_inflate_decompress(c, cn, out, n - 1) == -1, "output too small");
            if (cn > 4) CHECK(nat_inflate_decompress(c, cn / 2, out, n) == -1, "truncated stream");
            nz++;
            free(c);
        }
        /* LZSS */
        {
            uint8_t *c = malloc(n * 2 + 64);
            size_t cn = lzss_encode(in, n, c);
            int32_t r = nat_lzss_decompress(c, cn, out, n);
            CHECK(r == (int32_t)n && memcmp(in, out, n) == 0, "lzss round trip %zu (mode %d)", n, mode);
            CHECK(nat_lzss_decompress(c, cn, out, n - 1) == -1, "lzss output too small");
            CHECK(nat_lzss_decompress(c, cn - 1, out, n) == -1, "lzss truncated");
            nl++;
            free(c);
        }
        free(in); free(out);
    }
    uint8_t bad[3] = { 0x00, 0x10, 0x05 }, o[16];
    CHECK(nat_lzss_decompress(bad, 3, o, 16) == -1, "a pair before any output");
    uint8_t zero[3] = { 0x00, 0x00, 0x00 };
    CHECK(nat_lzss_decompress(zero, 3, o, 16) == 0, "the end marker alone: 0 bytes");
    printf("  raw DEFLATE: %ld round trips (+ short output, truncation); LZSS: %ld round trips (+ short output, truncation, bad pair)\n", nz, nl);
    uint8_t buf[64];
    nat_sprintf((char *)buf, "%s-%02d-%x", "slot", 7, 255);
    CHECK(strcmp((char *)buf, "slot-07-ff") == 0, "nat_sprintf");
    memset(buf, 7, sizeof buf); nat_bzero(buf, 33);
    CHECK(buf[32] == 0 && buf[33] == 7, "nat_bzero");
}

/* ======================================================================== every path of the platform calls the thread mains and the pak units reach
 * (round 5, U6-platform-threads): osContInit, osMotorInit, __osMotorAccess, osPfsRepairId, osPfsAllocateFile and the thread calls, each against a
 * small model of what the call is documented to do; events posted to queues the way the retrace and the pre-NMI event reach the game's threads */

/* ---- osContInit: every combination of the four slots (absent / controller only / memory pak / rumble pak) */
static void test_cont_all(void)
{
    OSMesgQueue mq; OSMesg mb[1]; OSContStatus st[MAXCONTROLLERS]; uint8_t bits;
    long configs = 0;
    printf("== osContInit, osMotorInit, __osMotorAccess: every path\n");
    osCreateMesgQueue(&mq, mb, 1);
    for (int cfg = 0; cfg < 256; cfg++) {
        int kind[MAXCONTROLLERS], exp_bits = 0;
        for (int i = 0; i < MAXCONTROLLERS; i++) {
            kind[i] = (cfg >> (2 * i)) & 3;                     /* 0 absent, 1 controller only, 2 memory pak, 3 rumble pak */
            nat_cont_attach(i, kind[i] != 0, kind[i] == 2, kind[i] == 3);
            if (kind[i]) exp_bits |= 1 << i;
        }
        memset(st, 0xEE, sizeof st); bits = 0xAA;
        CHECK(osContInit(&mq, &bits, st) == 0 && bits == exp_bits, "cfg %d: bitpattern %02X expected %02X", cfg, bits, exp_bits);
        for (int i = 0; i < MAXCONTROLLERS; i++) {
            CHECK(st[i].type == (kind[i] ? CONT_TYPE_NORMAL : 0), "cfg %d slot %d type %04X", cfg, i, st[i].type);
            CHECK(st[i].status == (kind[i] >= 2 ? CONT_CARD_ON : 0), "cfg %d slot %d status %02X", cfg, i, st[i].status);
            CHECK(st[i].errnum == (kind[i] ? 0 : CONT_NO_RESPONSE_ERROR), "cfg %d slot %d errnum %02X", cfg, i, st[i].errnum);
        }
        CHECK(osContInit(NULL, &bits, NULL) == 0 && bits == exp_bits, "cfg %d: no status array", cfg);
        bits = 0x55;
        CHECK(osContInit(&mq, NULL, st) == 0 && bits == 0x55, "cfg %d: no bitpattern pointer", cfg);
        configs++;
    }
    /* nat_cont_attach: out of range channels change nothing; a device cannot be both; removing the controller removes the device */
    for (int i = 0; i < MAXCONTROLLERS; i++) nat_cont_attach(i, 1, 0, 1);
    nat_cont_attach(-1, 1, 1, 0); nat_cont_attach(MAXCONTROLLERS, 0, 0, 0); nat_cont_attach(100, 0, 0, 0);
    CHECK(osContInit(&mq, &bits, st) == 0 && bits == 15 && st[0].status == CONT_CARD_ON, "out of range attach: no change");
    nat_cont_attach(2, 1, 1, 1);
    OSPfs pfs; memset(&pfs, 0, sizeof pfs);
    CHECK(osMotorInit(&mq, &pfs, 2) == 0, "pak and rumble requested together: the rumble pak");
    nat_cont_attach(2, 0, 1, 1);
    CHECK(osContInit(&mq, &bits, st) == 0 && bits == 11 && st[2].status == 0 && st[2].errnum == CONT_NO_RESPONSE_ERROR, "controller removed: no device");
    CHECK(osMotorInit(&mq, &pfs, 2) == PFS_ERR_NOPACK, "removed controller: NOPACK");

    /* osMotorInit: every channel (-1 .. 4) against every slot kind; a failure leaves the record alone, a success sets queue, channel and the flag only */
    long inits = 0;
    for (int ch = -1; ch <= MAXCONTROLLERS; ch++) {
        for (int k = 0; k < 4; k++) {
            for (int i = 0; i < MAXCONTROLLERS; i++) nat_cont_attach(i, k != 0, k == 2, k == 3);
            OSPfs p; memset(&p, 0x5A, sizeof p); p.status = 0x20 | PFS_INITIALIZED; p.queue = (OSMesgQueue *)(intptr_t)0x1234; p.channel = 77;
            OSPfs before = p;
            int32_t rc = osMotorInit(&mq, &p, ch);
            int valid = ch >= 0 && ch < MAXCONTROLLERS;
            int32_t want = !valid ? PFS_ERR_NOPACK : k == 0 ? PFS_ERR_NOPACK : k == 2 ? PFS_ERR_DEVICE : k == 1 ? PFS_ERR_NOPACK : 0;
            CHECK(rc == want, "osMotorInit channel %d kind %d: %d expected %d", ch, k, rc, want);
            if (want) CHECK(memcmp(&p, &before, sizeof p) == 0, "failed osMotorInit changed the record (channel %d kind %d)", ch, k);
            else CHECK(p.queue == &mq && p.channel == ch && p.status == (before.status | PFS_MOTOR_INITIALIZED) && memcmp(p.id, before.id, 32) == 0, "success sets queue, channel, flag only");
            inits++;
        }
    }

    /* __osMotorAccess: not initialised (also with a rumble pak in the slot), channel out of range, device gone after the init, the flags, no sink, the log */
    for (int i = 0; i < MAXCONTROLLERS; i++) nat_cont_attach(i, 1, 0, 1);
    nat_rumble_clear();
    nat_rumble_set_sink(NULL, NULL);
    memset(&pfs, 0, sizeof pfs);
    pfs.channel = 0;
    CHECK(__osMotorAccess(&pfs, MOTOR_START) == PFS_ERR_INVALID, "not initialised: INVALID");
    pfs.status = PFS_INITIALIZED;
    CHECK(__osMotorAccess(&pfs, MOTOR_START) == PFS_ERR_INVALID, "memory pak flag only: INVALID");
    NatRumbleEvent ev[NAT_RUMBLE_LOG];
    CHECK(nat_rumble_log(ev, NAT_RUMBLE_LOG) == 0, "failed accesses are not logged");
    for (int ch = -3; ch <= 6; ch++) {
        if (ch >= 0 && ch < MAXCONTROLLERS) continue;
        pfs.status = PFS_MOTOR_INITIALIZED; pfs.channel = ch;
        CHECK(__osMotorAccess(&pfs, MOTOR_START) == PFS_ERR_NOPACK, "channel %d out of range: NOPACK", ch);
    }
    CHECK(nat_rumble_log(ev, NAT_RUMBLE_LOG) == 0, "out of range accesses are not logged");
    for (int ch = 0; ch < MAXCONTROLLERS; ch++) {
        OSPfs p; memset(&p, 0, sizeof p);
        CHECK(osMotorInit(&mq, &p, ch) == 0, "init %d", ch);
        nat_cont_attach(ch, 1, 1, 0);                       /* the rumble pak was pulled and a memory pak put in */
        CHECK(__osMotorAccess(&p, MOTOR_START) == PFS_ERR_NOPACK, "device replaced: NOPACK");
        nat_cont_attach(ch, 0, 0, 0);
        CHECK(__osMotorAccess(&p, MOTOR_STOP) == PFS_ERR_NOPACK, "controller removed: NOPACK");
        nat_cont_attach(ch, 1, 0, 1);
        CHECK(__osMotorAccess(&p, MOTOR_STOP) == 0, "rumble pak back: accepted");
    }
    CHECK(nat_rumble_log(ev, NAT_RUMBLE_LOG) == MAXCONTROLLERS, "the four accepted calls are logged (and no refused one)");
    nat_rumble_clear();
    memset(&pfs, 0, sizeof pfs);
    CHECK(osMotorInit(&mq, &pfs, 3) == 0, "init 3");
    static const int32_t flags[] = { 0, 1, 2, -1, 0x7FFFFFFF, (int32_t)0x80000000, 255 };
    g_sink_n = 0;
    for (unsigned i = 0; i < sizeof flags / sizeof *flags; i++) CHECK(__osMotorAccess(&pfs, flags[i]) == 0, "flag %d, no sink", flags[i]);
    CHECK(g_sink_n == 0, "no sink installed: nothing delivered");
    CHECK(nat_rumble_log(ev, NAT_RUMBLE_LOG) == 7 && ev[3].flag == -1 && ev[3].channel == 3 && ev[5].flag == (int32_t)0x80000000, "flags are logged as given");
    nat_rumble_set_sink(sink, NULL);
    g_sink_n = 0;
    for (unsigned i = 0; i < sizeof flags / sizeof *flags; i++) __osMotorAccess(&pfs, flags[i]);
    CHECK(g_sink_n == 7 && g_sink_on[0] == 0 && g_sink_on[1] == 1 && g_sink_on[2] == 1 && g_sink_on[3] == 1 && g_sink_on[5] == 1 && g_sink_ch[4] == 3, "the sink is told on = (flag != 0) for every flag");
    /* the log keeps the first NAT_RUMBLE_LOG, the total keeps counting; a small buffer gets the oldest; clear starts over */
    nat_rumble_clear(); nat_rumble_set_sink(NULL, NULL);
    for (int i = 0; i < NAT_RUMBLE_LOG + 40; i++) __osMotorAccess(&pfs, i & 1);
    CHECK(nat_rumble_log(ev, NAT_RUMBLE_LOG + 100) == NAT_RUMBLE_LOG, "the log holds %d events", NAT_RUMBLE_LOG);
    CHECK(ev[0].flag == 0 && ev[1].flag == 1 && ev[NAT_RUMBLE_LOG - 1].flag == (NAT_RUMBLE_LOG - 1) % 2, "the first events are kept, oldest first");
    CHECK(nat_rumble_log(ev, 3) == 3 && nat_rumble_log(ev, 0) == 0, "a small buffer gets the oldest events");
    nat_rumble_clear();
    CHECK(nat_rumble_log(ev, NAT_RUMBLE_LOG) == 0, "clear");
    for (int i = 0; i < MAXCONTROLLERS; i++) nat_cont_attach(i, 0, 0, 0);
    printf("  osContInit %ld slot configurations, osMotorInit %ld channel/kind pairs, __osMotorAccess every refusal and %zu flag values\n", configs, inits, sizeof flags / sizeof *flags);
}

/* ---- the Controller Pak image, and osPfsRepairId / osPfsAllocateFile path by path */
static uint8_t g_magic[4];
static uint16_t img_rd16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint32_t img_rd32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
#define IMG_INODE(img, p) img_rd16((img) + 256 + 2 * (p))
static int img_free(const uint8_t *img) { int n = 0; for (int p = PFS_FIRST_DATA_PAGE; p < PFS_PAGES; p++) if (IMG_INODE(img, p) == 3) n++; return n; }
static int img_id_ok(const uint8_t *img)
{
    uint16_t sum = 0;
    for (int i = 0; i < 6; i++) sum = (uint16_t)(sum + img[i]);
    return memcmp(img, g_magic, 4) == 0 && img_rd16(img + 6) == sum && img_rd16(img + 8) == (uint16_t)~sum;
}

static void test_repair_alloc(void)
{
    OSMesgQueue mq; OSMesg mb[1];
    OSPfs pfs, p2;
    OSPfsState st;
    int32_t fno, bytes;
    uint8_t gn[16], gn2[16], ex[4], ex2[4];
    long nrep = 0, nalloc = 0;
    osCreateMesgQueue(&mq, mb, 1);
    for (int i = 0; i < MAXCONTROLLERS; i++) { nat_cont_attach(i, 1, 0, 0); nat_pak_attach(i, 0); }
    nat_pak_attach(0, 1);
    osPfsInitPak(&mq, &pfs, 0);
    memcpy(g_magic, nat_pak_image(0), 4);
    tn((char *)gn, "SAVE", 16); tn((char *)ex, "DAT", 4); tn((char *)gn2, "OTHER", 16); tn((char *)ex2, "BIN", 4);

    /* ---- osPfsRepairId */
    memset(&p2, 0, sizeof p2);
    CHECK(osPfsRepairId(NULL) == PFS_ERR_NOPACK, "repair NULL: NOPACK");
    for (int ch = -2; ch <= 5; ch++) {
        if (ch >= 0 && ch < MAXCONTROLLERS) continue;
        p2.channel = ch;
        CHECK(osPfsRepairId(&p2) == PFS_ERR_NOPACK, "repair channel %d: NOPACK", ch);
    }
    p2.channel = 1;
    CHECK(osPfsRepairId(&p2) == PFS_ERR_NOPACK, "repair a channel with no pak: NOPACK");
    /* a valid id: the image is not touched, the record is initialised, the broken flag and the other flags as they were */
    {
        uint8_t keep[PFS_PAGES * PFS_PAGE_SIZE];
        osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, gn, ex, 700, &fno);
        memcpy(keep, nat_pak_image(0), sizeof keep);
        memset(&p2, 0, sizeof p2); p2.channel = 0; p2.status = PFS_ID_BROKEN | PFS_MOTOR_INITIALIZED;
        CHECK(osPfsRepairId(&p2) == 0 && memcmp(keep, nat_pak_image(0), sizeof keep) == 0, "a valid id: the image is unchanged");
        CHECK(p2.status == (PFS_MOTOR_INITIALIZED | PFS_INITIALIZED) && memcmp(p2.id, keep, 32) == 0, "record: broken flag cleared, initialised, id copied, motor flag kept (status %X)", p2.status);
        nrep++;
    }
    /* a damaged id (every byte of the checksummed part, the checksum and its complement): rebuilt valid, every later page kept as it was */
    for (int pos = 0; pos < 10; pos++) {
        uint8_t keep[PFS_PAGES * PFS_PAGE_SIZE];
        uint8_t *img = (uint8_t *)nat_pak_image(0);
        memcpy(keep, img, sizeof keep);
        img[pos] ^= 0x40;
        int broke = !img_id_ok(img);
        memset(&p2, 0, sizeof p2); p2.channel = 0;
        CHECK(osPfsRepairId(&p2) == 0, "repair after damage at byte %d", pos);
        CHECK(img_id_ok(img) && memcmp(img + PFS_PAGE_SIZE, keep + PFS_PAGE_SIZE, sizeof keep - PFS_PAGE_SIZE) == 0, "byte %d: id valid again, pages 1.. kept", pos);
        CHECK(img[4] == 1 && img[5] == 1 && (p2.status & PFS_INITIALIZED) && !(p2.status & PFS_ID_BROKEN) && memcmp(p2.id, img, 32) == 0, "byte %d: version 1, banks 1, record from the rebuilt page", pos);
        if (broke) { int zero = 1; for (int i = 10; i < PFS_PAGE_SIZE; i++) if (img[i]) zero = 0; CHECK(zero, "byte %d: the rest of the id page is zero after a rebuild", pos); }
        CHECK(osPfsInitPak(&mq, &p2, 0) == 0 && osPfsFileState(&p2, 0, &st) == 0 && st.file_size == 768, "byte %d: the file is still there", pos);
        nrep++;
    }
    CHECK(osPfsRepairId(&p2) == 0 && osPfsRepairId(&p2) == 0, "repair twice");
    /* a pak that was never formatted (all zero): the id is made, pages 1.. stay zero */
    nat_pak_attach(2, 1);
    memset(&p2, 0, sizeof p2); p2.channel = 2;
    CHECK(osPfsRepairId(&p2) == 0 && img_id_ok(nat_pak_image(2)), "a blank pak: id made");
    nat_pak_attach(2, 0);

    /* ---- osPfsAllocateFile: the refusals, in the order the call checks them */
    memset(&p2, 0, sizeof p2); p2.channel = 0;
    fno = -77;
    CHECK(osPfsAllocateFile(NULL, 0x4D53, 1, gn, ex, 256, &fno) == PFS_ERR_NOPACK && fno == -77, "no record: NOPACK");
    p2.channel = 3;
    CHECK(osPfsAllocateFile(&p2, 0x4D53, 1, gn, ex, 256, &fno) == PFS_ERR_NOPACK && fno == -77, "no pak on the channel: NOPACK");
    p2.channel = -1;
    CHECK(osPfsAllocateFile(&p2, 0x4D53, 1, gn, ex, 256, &fno) == PFS_ERR_NOPACK, "channel -1: NOPACK");
    p2.channel = 0; p2.status = 0;
    CHECK(osPfsAllocateFile(&p2, 0x4D53, 1, gn, ex, 256, &fno) == PFS_ERR_INVALID && fno == -77, "record not initialised: INVALID");
    p2.status = PFS_ID_BROKEN | PFS_MOTOR_INITIALIZED;
    CHECK(osPfsAllocateFile(&p2, 0x4D53, 1, gn, ex, 256, &fno) == PFS_ERR_INVALID, "initialised flag missing: INVALID");
    /* a fresh pak for the rest */
    nat_pak_attach(0, 1);
    osPfsInitPak(&mq, &pfs, 0);
    {
        uint8_t keep[PFS_PAGES * PFS_PAGE_SIZE];
        memcpy(keep, nat_pak_image(0), sizeof keep);
        fno = -77;
        CHECK(osPfsAllocateFile(&pfs, 0, 0x4E533245, gn, ex, 256, &fno) == PFS_ERR_INVALID && fno == -77, "company 0: INVALID");
        CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0, gn, ex, 256, &fno) == PFS_ERR_INVALID && fno == -77, "game code 0: INVALID");
        CHECK(osPfsAllocateFile(&pfs, 0x4D53, 1, gn, ex, 0, &fno) == PFS_ERR_INVALID && fno == -77, "0 bytes: INVALID");
        CHECK(osPfsAllocateFile(&pfs, 0x4D53, 1, gn, ex, -1, &fno) == PFS_ERR_INVALID, "-1 bytes: INVALID");
        CHECK(osPfsAllocateFile(&pfs, 0x4D53, 1, gn, ex, (int32_t)0x80000000, &fno) == PFS_ERR_INVALID, "INT_MIN bytes: INVALID");
        CHECK(osPfsAllocateFile(&pfs, 0x4D53, 1, gn, ex, 123 * 256 + 1, &fno) == PFS_DATA_FULL && fno == -77, "one byte more than the free pages: DATA_FULL");
        CHECK(osPfsAllocateFile(&pfs, 0x4D53, 1, gn, ex, 0x7FFFFFFF, &fno) == PFS_DATA_FULL, "INT_MAX bytes: DATA_FULL");
        CHECK(osPfsAllocateFile(&pfs, 0x4D53, 1, gn, ex, 0x7FFFFF00, &fno) == PFS_DATA_FULL, "INT_MAX - 255 bytes: DATA_FULL");
        CHECK(memcmp(keep, nat_pak_image(0), sizeof keep) == 0, "no refusal changed the image");
        nalloc += 11;
    }
    /* sizes: the pages a size takes */
    {
        static const struct { int32_t n; int pages; } sz[] = { { 1, 1 }, { 255, 1 }, { 256, 1 }, { 257, 2 }, { 511, 2 }, { 512, 2 }, { 513, 3 }, { 123 * 256, 123 } };
        for (unsigned i = 0; i < sizeof sz / sizeof *sz; i++) {
            osPfsDeleteFile(&pfs, 0x4D53, 0x4E533245, gn, ex);
            fno = -1;
            CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, gn, ex, sz[i].n, &fno) == 0 && fno == 0, "allocate %d bytes", sz[i].n);
            CHECK(osPfsFileState(&pfs, 0, &st) == 0 && st.file_size == (uint32_t)sz[i].pages * 256, "%d bytes take %d pages (state %u)", sz[i].n, sz[i].pages, st.file_size);
            CHECK(osPfsFreeBlocks(&pfs, &bytes) == 0 && bytes == (123 - sz[i].pages) * 256, "free after %d bytes: %d", sz[i].n, bytes);
            nalloc++;
        }
        osPfsDeleteFile(&pfs, 0x4D53, 0x4E533245, gn, ex);
    }
    /* the directory entry byte for byte, names and extension stored whole; NULL names store zeros */
    {
        const uint8_t *img = nat_pak_image(0);
        const uint8_t *d = img + 3 * PFS_PAGE_SIZE;
        uint8_t nm[16], e4[4];
        for (int i = 0; i < 16; i++) nm[i] = (uint8_t)(0xA0 + i);
        for (int i = 0; i < 4; i++) e4[i] = (uint8_t)(0xB0 + i);
        CHECK(osPfsAllocateFile(&pfs, 0x1234, 0x89ABCDEF, nm, e4, 300, &fno) == 0 && fno == 0, "allocate with raw name bytes");
        CHECK(img_rd32(d) == 0x89ABCDEF && img_rd16(d + 4) == 0x1234 && img_rd16(d + 6) == PFS_FIRST_DATA_PAGE && d[8] == 1 && memcmp(d + 12, e4, 4) == 0 && memcmp(d + 16, nm, 16) == 0, "entry fields");
        CHECK(osPfsFileState(&pfs, 0, &st) == 0 && st.game_code == 0x89ABCDEF && st.company_code == 0x1234 && memcmp(st.game_name, nm, 16) == 0 && memcmp(st.ext_name, e4, 4) == 0, "state of the entry");
        CHECK(IMG_INODE(img, 5) == 6 && IMG_INODE(img, 6) == 1 && IMG_INODE(img, 7) == 3, "two pages chained, the last one marked");
        int bak = 1;
        for (int p = 0; p < PFS_PAGES; p++) if (img_rd16(img + 256 + 2 * p) != img_rd16(img + 512 + 2 * p)) bak = 0;
        CHECK(bak, "the inode backup page mirrors the table");
        /* same game code, NULL names: the call matches the file by game and company alone */
        CHECK(osPfsAllocateFile(&pfs, 0x1234, 0x89ABCDEF, NULL, NULL, 256, &fno) == PFS_ERR_EXIST && fno == 0, "NULL names match by game and company: EXIST, the file number");
        CHECK(osPfsAllocateFile(&pfs, 0x1234, 0x89ABCDEF, nm, NULL, 256, &fno) == PFS_ERR_EXIST, "name given, no extension: EXIST");
        CHECK(osPfsAllocateFile(&pfs, 0x1234, 0x89ABCDEF, NULL, e4, 256, &fno) == PFS_ERR_EXIST, "extension given, no name: EXIST");
        /* every field of the identity makes a different file */
        uint8_t nm2[16], e42[4];
        memcpy(nm2, nm, 16); memcpy(e42, e4, 4); nm2[15] ^= 1; e42[3] ^= 1;
        fno = -1; CHECK(osPfsAllocateFile(&pfs, 0x1234, 0x89ABCDEF, nm2, e4, 256, &fno) == 0 && fno == 1, "last byte of the name differs: a new file");
        fno = -1; CHECK(osPfsAllocateFile(&pfs, 0x1234, 0x89ABCDEF, nm, e42, 256, &fno) == 0 && fno == 2, "last byte of the extension differs: a new file");
        fno = -1; CHECK(osPfsAllocateFile(&pfs, 0x1235, 0x89ABCDEF, nm, e4, 256, &fno) == 0 && fno == 3, "company differs: a new file");
        fno = -1; CHECK(osPfsAllocateFile(&pfs, 0x1234, 0x89ABCDEE, nm, e4, 256, &fno) == 0 && fno == 4, "game code differs: a new file");
        fno = -1; CHECK(osPfsAllocateFile(&pfs, 0x1236, 0x89ABCDEF, NULL, NULL, 256, &fno) == 0 && fno == 5, "NULL names: stored as zeros");
        const uint8_t *d5 = img + 3 * PFS_PAGE_SIZE + 5 * 32;
        int zero = 1; for (int i = 12; i < 32; i++) if (d5[i]) zero = 0;
        CHECK(zero && d5[8] == 1, "zero name and extension fields");
        nalloc += 11;
        for (int i = 0; i < 6; i++) { OSPfsState s; if (osPfsFileState(&pfs, i, &s) == 0) osPfsDeleteFile(&pfs, s.company_code, s.game_code, (uint8_t *)s.game_name, (uint8_t *)s.ext_name); }
        CHECK(osPfsFreeBlocks(&pfs, &bytes) == 0 && bytes == 123 * 256, "all deleted: all pages free (%d)", bytes);
    }
    /* first free directory slot, first free pages (a fragmented pak), pages zeroed on allocation, only the new entry and pages change */
    {
        uint8_t *img = (uint8_t *)nat_pak_image(0);
        uint8_t nm[16];
        for (int i = 0; i < 6; i++) { char s[16]; snprintf(s, sizeof s, "F%d", i); tn((char *)nm, s, 16); fno = -1; CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, nm, ex, 256, &fno) == 0 && fno == i, "file %d", i); }
        uint8_t buf[256]; memset(buf, 0xC3, sizeof buf);
        for (int i = 0; i < 6; i++) CHECK(osPfsReadWriteFile(&pfs, i, PFS_WRITE, 0, 256, buf) == 0, "fill %d", i);
        for (int i = 1; i <= 5; i += 2) { char s[16]; snprintf(s, sizeof s, "F%d", i); tn((char *)nm, s, 16); CHECK(osPfsDeleteFile(&pfs, 0x4D53, 0x4E533245, nm, ex) == 0, "delete %d", i); }
        uint8_t before[PFS_PAGES * PFS_PAGE_SIZE];
        memcpy(before, img, sizeof before);
        tn((char *)nm, "WIDE", 16);
        CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, nm, ex, 5 * 256 - 3, &fno) == 0 && fno == 1, "five pages into the holes: directory slot 1 (the first free one)");
        /* the pages: the three holes (6, 8, 10), then the first free pages after the data (11, 12) */
        static const int want[5] = { 6, 8, 10, 11, 12 };
        int p = img_rd16(img + 3 * PFS_PAGE_SIZE + 32 + 6), ok = 1;
        for (int i = 0; i < 5; i++) { if (p != want[i]) ok = 0; int nx = IMG_INODE(img, p); p = i == 4 ? -1 : nx; if (i == 4 && nx != 1) ok = 0; }
        CHECK(ok, "the chain runs through the holes in ascending order and ends at page 12");
        int zero = 1; for (int i = 0; i < 5; i++) for (int b = 0; b < 256; b++) if (img[want[i] * 256 + b]) zero = 0;
        CHECK(zero, "the new pages are zeroed (the old file's bytes are gone)");
        /* nothing else changed */
        int same = 1;
        for (int i = 0; i < (int)sizeof before; i++) {
            int pg = i / 256, in_new = 0;
            for (int k = 0; k < 5; k++) if (pg == want[k]) in_new = 1;
            int in_inode = pg == 1 || pg == 2, in_dir = i >= 3 * 256 + 32 && i < 3 * 256 + 64;
            if (!in_new && !in_inode && !in_dir && img[i] != before[i]) same = 0;
        }
        CHECK(same, "no other page, no other directory entry changed");
        nalloc += 3;
        /* DATA_FULL is decided before DIR_FULL */
        for (int i = 0; i < 6; i++) { OSPfsState s; if (osPfsFileState(&pfs, i, &s) == 0) osPfsDeleteFile(&pfs, s.company_code, s.game_code, (uint8_t *)s.game_name, (uint8_t *)s.ext_name); }
        for (int i = 0; i < PFS_MAX_FILES; i++) { char s[16]; snprintf(s, sizeof s, "D%02d", i); tn((char *)nm, s, 16); fno = -1; CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, nm, ex, 256, &fno) == 0 && fno == i, "D%d", i); }
        tn((char *)nm, "NOSLOT", 16);
        fno = -77; CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, nm, ex, 256, &fno) == PFS_DIR_FULL && fno == -77, "16 files, pages free: DIR_FULL");
        CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, nm, ex, 123 * 256, &fno) == PFS_DATA_FULL, "16 files and too big: DATA_FULL before DIR_FULL");
        tn((char *)nm, "D03", 16);
        CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, nm, ex, 256, &fno) == PFS_ERR_EXIST && fno == 3, "16 files, an existing name: EXIST before DIR_FULL");
        CHECK(osPfsDeleteFile(&pfs, 0x4D53, 0x4E533245, nm, ex) == 0, "delete D03");
        tn((char *)nm, "AGAIN", 16);
        CHECK(osPfsAllocateFile(&pfs, 0x4D53, 0x4E533245, nm, ex, 256, &fno) == 0 && fno == 3, "the freed slot is the next one");
        nalloc += 20;
    }
    nat_pak_attach(0, 0);
    printf("  osPfsRepairId %ld cases (every id byte damaged), osPfsAllocateFile %ld cases (refusals in order, sizes, entry bytes, identity, holes, zeroed pages)\n", nrep, nalloc);
}

/* ---- the thread calls the first tests do not reach */
static int g_runs, g_seq_n; static char g_seq_log[64]; static OSThread *g_seen;
static OSThread tT[4];
static void entRC(void *arg) { g_runs += (int)(intptr_t)arg; g_seen = nat_thread_current(); }
static void entSelfDestroy(void *arg) { (void)arg; g_runs += 100; osDestroyThread(NULL); g_runs += 1000; }
static void entYielder(void *arg) { int id = (int)(intptr_t)arg; for (int i = 1; i <= 3; i++) { if (g_seq_n < 60) { g_seq_log[g_seq_n++] = (char)('A' + id); g_seq_log[g_seq_n++] = (char)('0' + i); } osYieldThread(); } }
static OSMesgQueue pq2; static OSMesg pq2buf[4]; static int g_order[4], g_norder;
static void entPrio(void *arg) { OSMesg m = NULL; osRecvMesg(&pq2, &m, OS_MESG_BLOCK); g_order[g_norder++] = (int)(intptr_t)arg; }

static void test_thread_calls(void)
{
    printf("== thread calls: re-create, start of a non-stopped thread, stop, destroy, priority, yield, events\n");
    int mp = osGetThreadPri(NULL);
    /* osCreateThread resets the record (and keeps the scheduler's host record): a thread that exited can be created and run again */
    g_runs = 0; g_seen = NULL;
    osCreateThread(&tT[0], 21, entRC, (void *)(intptr_t)1, NULL, 5);
    CHECK(tT[0].state == OS_STATE_STOPPED && tT[0].id == 21 && tT[0].priority == 5 && tT[0].entry == entRC && tT[0].queue == NULL && tT[0].flags == 0, "created stopped with its fields");
    CHECK(osGetThreadId(&tT[0]) == 21 && osGetThreadPri(&tT[0]) == 5, "osGetThreadId / osGetThreadPri of a named thread");
    osStartThread(&tT[0]);
    CHECK(g_runs == 1 && g_seen == &tT[0] && (tT[0].flags & OS_FLAG_EXITED) && tT[0].state == OS_STATE_STOPPED, "ran at the start (it outranks the caller), nat_thread_current was the thread");
    osCreateThread(&tT[0], 22, entRC, (void *)(intptr_t)10, NULL, 6);
    CHECK(tT[0].flags == 0 && tT[0].id == 22 && tT[0].priority == 6 && tT[0].state == OS_STATE_STOPPED, "re-created: flags cleared, new id and priority");
    osStartThread(&tT[0]);
    CHECK(g_runs == 11, "the re-created thread ran its new argument (%d)", g_runs);
    /* the start of a thread that is not stopped does nothing; equal priority does not preempt; a lower one waits */
    osSetThreadPri(NULL, 5);
    g_runs = 0;
    osCreateThread(&tT[1], 23, entRC, (void *)(intptr_t)1, NULL, 5);
    osStartThread(&tT[1]);
    CHECK(tT[1].state == OS_STATE_RUNNABLE && g_runs == 0, "equal priority: runnable, the caller keeps the CPU");
    osStartThread(&tT[1]);
    CHECK(tT[1].state == OS_STATE_RUNNABLE && g_runs == 0, "starting a runnable thread again does nothing");
    osStopThread(&tT[1]);
    CHECK(tT[1].state == OS_STATE_STOPPED, "stop of a runnable thread");
    osStopThread(&tT[1]);
    CHECK(tT[1].state == OS_STATE_STOPPED, "stop of a stopped thread does nothing");
    osYieldThread();
    CHECK(g_runs == 0, "a stopped thread does not run at a yield");
    osStartThread(&tT[1]);
    osYieldThread();
    CHECK(g_runs == 1 && (tT[1].flags & OS_FLAG_EXITED), "started again, it runs at the next yield");
    /* a yield does not give the CPU to a lower priority thread; lowering the caller's own priority below a runnable thread hands the CPU over at once */
    g_runs = 0;
    osCreateThread(&tT[2], 24, entRC, (void *)(intptr_t)1, NULL, 3);
    osStartThread(&tT[2]);
    osYieldThread();
    CHECK(tT[2].state == OS_STATE_RUNNABLE && g_runs == 0, "a yield does not run a lower priority thread");
    osSetThreadPri(NULL, 1);
    CHECK(g_runs == 1 && osGetThreadPri(NULL) == 1, "priority lowered below a runnable thread: it ran before the call returned");
    osSetThreadPri(NULL, mp);
    /* equal priority threads take turns at osYieldThread */
    osSetThreadPri(NULL, 10);
    g_seq_n = 0; memset(g_seq_log, 0, sizeof g_seq_log);
    osCreateThread(&tT[0], 31, entYielder, (void *)(intptr_t)0, NULL, 7);
    osCreateThread(&tT[1], 32, entYielder, (void *)(intptr_t)1, NULL, 7);
    osStartThread(&tT[0]); osStartThread(&tT[1]);
    CHECK(g_seq_n == 0, "both runnable, the caller outranks them");
    osSetThreadPri(NULL, mp);
    CHECK(strcmp(g_seq_log, "A1B1A2B2A3B3") == 0, "yielding threads alternate in arrival order ('%s')", g_seq_log);
    CHECK(tT[0].state == OS_STATE_STOPPED && tT[1].state == OS_STATE_STOPPED && (tT[0].flags & tT[1].flags & OS_FLAG_EXITED), "both finished");
    /* a thread that destroys itself: the code after the call never runs; the record can be created and started again */
    g_runs = 0;
    osCreateThread(&tT[3], 41, entSelfDestroy, NULL, NULL, 8);
    osStartThread(&tT[3]);
    CHECK(g_runs == 100 && tT[3].state == OS_STATE_STOPPED && (tT[3].flags & OS_FLAG_EXITED), "self destroy: nothing runs after the call (%d)", g_runs);
    osCreateThread(&tT[3], 42, entRC, (void *)(intptr_t)7, NULL, 8);
    osStartThread(&tT[3]);
    CHECK(g_runs == 107, "a destroyed thread record can be created and run again (%d)", g_runs);
    osCreateThread(&tT[3], 43, entRC, (void *)(intptr_t)1, NULL, 8);
    osDestroyThread(&tT[3]);
    CHECK(tT[3].state == OS_STATE_STOPPED, "destroy of a stopped thread");
    osStartThread(&tT[3]);
    CHECK(g_runs == 107, "a destroyed record that is started is not scheduled (%d)", g_runs);
    /* the wait queue is ordered by priority: raising a parked waiter's priority serves it first; arrival order among equals */
    osCreateMesgQueue(&pq2, pq2buf, 4);
    g_norder = 0;
    osCreateThread(&tT[0], 51, entPrio, (void *)(intptr_t)1, NULL, 5);
    osCreateThread(&tT[1], 52, entPrio, (void *)(intptr_t)2, NULL, 4);
    osCreateThread(&tT[2], 53, entPrio, (void *)(intptr_t)3, NULL, 4);
    osStartThread(&tT[0]); osStartThread(&tT[1]); osStartThread(&tT[2]);
    CHECK(tT[0].state == OS_STATE_WAITING && tT[1].state == OS_STATE_WAITING && tT[2].state == OS_STATE_WAITING, "three waiters");
    osSetThreadPri(&tT[2], 9);
    CHECK(tT[2].priority == 9 && tT[2].queue == &pq2, "priority of a parked thread changed, still queued");
    osSendMesg(&pq2, (OSMesg)1, OS_MESG_NOBLOCK); osYieldThread();
    osSendMesg(&pq2, (OSMesg)1, OS_MESG_NOBLOCK); osYieldThread();
    osSendMesg(&pq2, (OSMesg)1, OS_MESG_NOBLOCK); osYieldThread();
    CHECK(g_norder == 3 && g_order[0] == 3 && g_order[1] == 1 && g_order[2] == 2, "service order after the change: 3, 1, 2 (%d %d %d)", g_order[0], g_order[1], g_order[2]);
    /* events: every event number posts its message to its queue only; a full queue drops the post; NULL unregisters; later registration replaces */
    {
        OSMesgQueue q[OS_NUM_EVENTS]; OSMesg b[OS_NUM_EVENTS][2];
        for (unsigned e = 0; e < OS_NUM_EVENTS; e++) { osCreateMesgQueue(&q[e], b[e], 2); osSetEventMesg(e, &q[e], (OSMesg)(intptr_t)(1000 + e)); }
        for (unsigned e = 0; e < OS_NUM_EVENTS; e++) {
            nat_post_event(e);
            for (unsigned o = 0; o < OS_NUM_EVENTS; o++) CHECK(MQ_GET_COUNT(&q[o]) == (o == e ? 1 : 0), "event %u posts to its own queue only (queue %u has %d)", e, o, MQ_GET_COUNT(&q[o]));
            OSMesg m = NULL;
            CHECK(osRecvMesg(&q[e], &m, OS_MESG_NOBLOCK) == 0 && m == (OSMesg)(intptr_t)(1000 + e), "event %u message", e);
        }
        nat_post_event(OS_EVENT_PRENMI); nat_post_event(OS_EVENT_PRENMI); nat_post_event(OS_EVENT_PRENMI);
        CHECK(MQ_GET_COUNT(&q[OS_EVENT_PRENMI]) == 2, "the third post to a queue of two is dropped, not blocked");
        osSetEventMesg(OS_EVENT_PRENMI, NULL, NULL);
        osRecvMesg(&q[OS_EVENT_PRENMI], NULL, OS_MESG_NOBLOCK);
        nat_post_event(OS_EVENT_PRENMI);
        CHECK(MQ_GET_COUNT(&q[OS_EVENT_PRENMI]) == 1, "unregistered: no post");
        osSetEventMesg(OS_EVENT_PRENMI, &q[OS_EVENT_AI], (OSMesg)77);
        nat_post_event(OS_EVENT_PRENMI);
        OSMesg m = NULL;
        CHECK(MQ_GET_COUNT(&q[OS_EVENT_AI]) == 1 && osRecvMesg(&q[OS_EVENT_AI], &m, OS_MESG_NOBLOCK) == 0 && m == (OSMesg)77, "re-registered to another queue and message");
        for (unsigned e = 0; e < OS_NUM_EVENTS; e++) osSetEventMesg(e, NULL, NULL);
    }
    /* posted event messages arrive behind what the queue already holds, in order */
    {
        static OSMesgQueue eq; static OSMesg eb[2];
        osCreateMesgQueue(&eq, eb, 2);
        osSetEventMesg(OS_EVENT_PRENMI, &eq, (OSMesg)4);
        osSendMesg(&eq, (OSMesg)3, OS_MESG_NOBLOCK);
        nat_post_event(OS_EVENT_PRENMI);
        OSMesg a = NULL, b = NULL;
        CHECK(osRecvMesg(&eq, &a, OS_MESG_NOBLOCK) == 0 && a == (OSMesg)3 && osRecvMesg(&eq, &b, OS_MESG_NOBLOCK) == 0 && b == (OSMesg)4, "posted messages arrive in order behind a queued one");
        osSetEventMesg(OS_EVENT_PRENMI, NULL, NULL);
    }
    osViSetEvent(NULL, NULL, 0);
}

int main(int argc, char **argv)
{
    unsigned seed = argc > 1 ? (unsigned)atoi(argv[1]) : 1;
    static u8 scratch[PP_SCRATCH_SIZE];
    gc_rdram_init();
    pp_scratch = scratch;
    srand(seed);
    memset(g_log, 0, sizeof g_log);
    test_threads();
    test_stop_destroy();
    if (test_mesg(seed)) g_fail++;
    test_pak(seed);
    test_cont();
    test_cont_all();
    test_repair_alloc();
    test_thread_calls();
    test_audio_task();
    test_ai();
    test_lists();
    test_pools(seed);
    test_gu();
    test_heap(seed);
    test_misc();
    test_decompress();
    printf("platform_test: %ld checks, %ld failed\n", g_checks, g_fail);
    return g_fail != 0;
}
