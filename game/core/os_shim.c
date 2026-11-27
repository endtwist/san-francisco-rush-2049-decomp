/*
 * os_shim — host replacements for the libultra os* calls the game makes.
 *
 * Single-threaded and deterministic: the host shell drives the virtual clock with
 * gc_vi_retrace(). Semantics follow libultra (osSendMesg appends, osJamMesg prepends,
 * osRecvMesg pops the oldest) except that a blocking request that would block returns
 * -1, because no other thread could satisfy it. It also provides event messages,
 * osGetCount/osGetTime derived from the retrace count, PI DMA served from files mapped
 * to ROM ranges (gc_pi_map_file / gc_pi_read / gc_pi_dma_to_rdram, ending in the
 * resources folder, with a loud miss for code that is not shipped) and no-op cache
 * operations.
 *
 * ROM: none (C helper)
 */
#include "core.h"
#include "test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

#include <stdio.h>
#include <stdlib.h>

/* ---- message queues ----------------------------------------------------- */
void osCreateMesgQueue(OSMesgQueue* mq, OSMesg* msg, s32 count)
{
    mq->mtqueue = 0;
    mq->fullqueue = 0;
    mq->validCount = 0;
    mq->first = 0;
    mq->msgCount = count;
    mq->msg = msg;
}

static void warn_block(const char* op)
{
    static int once[2];
    int i = op[0] == 's' ? 0 : 1;
    if (!once[i]) {
        once[i] = 1;
        fprintf(stderr, "gamecore os_shim: %s with OS_MESG_BLOCK would block forever "
                        "on a single-threaded host; returning -1\n", op);
    }
}

s32 osSendMesg(OSMesgQueue* mq, OSMesg msg, s32 flag)
{
    if (mq->validCount >= mq->msgCount) {
        if (flag == OS_MESG_BLOCK) warn_block("send");
        return -1;
    }
    s32 last = (mq->first + mq->validCount) % mq->msgCount;
    mq->msg[last] = msg;
    mq->validCount++;
    return 0;
}

s32 osJamMesg(OSMesgQueue* mq, OSMesg msg, s32 flag)
{
    if (mq->validCount >= mq->msgCount) {
        if (flag == OS_MESG_BLOCK) warn_block("send");
        return -1;
    }
    mq->first = (mq->first + mq->msgCount - 1) % mq->msgCount;
    mq->msg[mq->first] = msg;
    mq->validCount++;
    return 0;
}

s32 osRecvMesg(OSMesgQueue* mq, OSMesg* msg, s32 flag)
{
    if (mq->validCount == 0) {
        if (flag == OS_MESG_BLOCK) warn_block("recv");
        return -1;
    }
    if (msg) *msg = mq->msg[mq->first];
    mq->first = (mq->first + 1) % mq->msgCount;
    mq->validCount--;
    return 0;
}

/* ---- events ------------------------------------------------------------- */
static struct { OSMesgQueue* mq; OSMesg msg; } s_events[OS_NUM_EVENTS];

void osSetEventMesg(OSEvent e, OSMesgQueue* mq, OSMesg m)
{
    if (e >= OS_NUM_EVENTS) gc_fatal("osSetEventMesg: bad event %u", e);
    s_events[e].mq = mq;
    s_events[e].msg = m;
}

void gc_post_event(OSEvent e)
{
    if (e >= OS_NUM_EVENTS) gc_fatal("gc_post_event: bad event %u", e);
    if (s_events[e].mq) osSendMesg(s_events[e].mq, s_events[e].msg, OS_MESG_NOBLOCK);
}

/* ---- VI retrace / clock ------------------------------------------------- */
static OSMesgQueue* s_vi_mq;
static OSMesg s_vi_msg;
static u32 s_vi_every = 1, s_vi_phase = 0, s_vi_count = 0;

void osViSetEvent(OSMesgQueue* mq, OSMesg m, u32 retraceCount)
{
    s_vi_mq = mq;
    s_vi_msg = m;
    s_vi_every = retraceCount ? retraceCount : 1;
    s_vi_phase = 0;
}

void gc_vi_retrace(void)
{
    s_vi_count++;
    gc_post_event(OS_EVENT_VI);
    if (s_vi_mq && ++s_vi_phase >= s_vi_every) {
        s_vi_phase = 0;
        osSendMesg(s_vi_mq, s_vi_msg, OS_MESG_NOBLOCK);
    }
}

u32 gc_vi_count(void) { return s_vi_count; }

/* 46,875,000 / 60 = 781,250 count ticks per NTSC field (exact). */
u32 osGetCount(void) { return s_vi_count * (GC_COUNT_HZ / GC_VI_HZ); }
OSTime osGetTime(void) { return (OSTime)s_vi_count * (GC_COUNT_HZ / GC_VI_HZ); }

s32 osPiStartDma(OSIoMesg* mb, s32 pri, s32 direction, u32 devAddr,
                 void* vAddr, u32 nbytes, OSMesgQueue* mq)
{
    (void)pri;
    if (direction != OS_READ) {
        GC_STUB("osPiStartDma OS_WRITE (cart write) unsupported");
        return -1;
    }
    if (mb) {
        mb->hdr.retQueue = mq;
        mb->dramAddr = vAddr;
        mb->devAddr = devAddr;
        mb->size = nbytes;
    }
    if (gc_pi_read(devAddr & 0x0FFFFFFFu, vAddr, nbytes) != 0)
        gc_fatal("osPiStartDma: ROM 0x%08X+0x%X unresolved", devAddr, nbytes);
    if (mq) osSendMesg(mq, (OSMesg)mb, OS_MESG_NOBLOCK);
    return 0;
}

void osInvalDCache(void* p, s32 len)     { (void)p; (void)len; }
void osInvalICache(void* p, s32 len)     { (void)p; (void)len; }
void osWritebackDCache(void* p, s32 len) { (void)p; (void)len; }
void osWritebackDCacheAll(void)          { }

/* osYieldThread: the host runs each thread body to completion, so a yield returns at once (native/nat_platform.c has the scheduler's version;
 * audio/musyx/hw_dma_wait.c and hw_task_wait.c call this symbol directly) */
void osYieldThread(void)                 { }
