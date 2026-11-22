/*
 * os_thread.c -- the kernel's thread queue routines and the dispatcher (libultra), on KThread / OSThread of os_kernel.h.
 *
 * ROM: 0x8000D0C4 __osEnqueueThread
 * ROM: 0x8000D10C __osPopThread
 * ROM: 0x8000D11C __osDispatchThread
 * ROM: 0x8000CFC4 __osCleanupThread (the enqueue-and-yield tail: saves the running thread, enqueues it on `queue`, dispatches)
 * ROM: 0x8000D298 __osExceptionPanic
 * ROM: 0x8000C050 dll_remove (= __osDequeueThread)
 * ROM: 0x8000C490 dll_get_priority (= osGetThreadPriority)
 *
 * Native: the processor is the KCpu the caller supplies; "eret" is the return of __osDispatchThread. A queue is a pointer to the
 * first OSThread, ended by NULL (the ROM's sentinel has priority -1: the walks stop at it, here at NULL).
 */
#include "libultra/os_kernel.h"

#include <string.h>

/* the live registers the context holds: every general register and lo / hi, the members before `sr` */
#define CONTEXT_REGS_BYTES offsetof(KContext, sr)

/* Inserts t before the first thread of lower priority: equal priorities keep their arrival order. */
void __osEnqueueThread(OSThread **queue, KThread *t)
{
    OSThread **link = queue;

    while (*link != NULL && (*link)->priority >= t->os.priority)
        link = &(*link)->next;
    t->os.next = *link;
    *link = &t->os;
    t->queue = queue;
}

/* Removes and returns the first thread of the queue (its own link is left as it was). */
KThread *__osPopThread(OSThread **queue)
{
    OSThread *first = *queue;

    *queue = first->next;
    return (KThread *)first;
}

/* Unlinks t from the queue if it is on it. */
void __osDequeueThread(OSThread **queue, OSThread *t)
{
    OSThread *cursor = *queue;

    while (cursor != NULL) {
        if (cursor == t) {
            *queue = t->next;
            return;
        }
        queue = &cursor->next;
        cursor = cursor->next;
    }
}

/* The priority of t, of the running thread when t is NULL. */
int32_t osGetThreadPriority(KThread *t)
{
    if (t == NULL)
        t = __osRunningThread;
    return t->os.priority;
}

/* Makes the first runnable thread the running thread and loads its context into the processor: the interrupt mask is the
 * thread's own limited to the kernel's global mask, the RCP mask comes from the thread's saved RCP mask. */
void __osDispatchThread(KCpu *cpu)
{
    KThread *t = __osPopThread(&os_run_queue);
    uint32_t sr = t->ctx.sr;
    uint32_t enabled = sr & K_SR_IM & __osGlobalIntMask;
    uint32_t rcp;

    __osRunningThread = t;
    t->os.state = OS_STATE_RUNNING;
    cpu->status = (sr & ~K_SR_IM) | enabled;
    memcpy(&cpu->r, &t->ctx, CONTEXT_REGS_BYTES);
    cpu->epc = t->ctx.pc;
    if (t->fp != 0) {
        cpu->fpcsr = t->ctx.fpcsr;
        memcpy(cpu->r.fpr, t->ctx.fpr, sizeof cpu->r.fpr);
    }
    rcp = t->ctx.rcp & (__osGlobalIntMask >> 16);
    nat_hw_write(HW_MI_INTR_MASK, __osRcpImTable[rcp]);
}

/* Saves the running thread's callee-saved registers and its masks, links it into `queue` when there is one, and dispatches. */
void __osCleanupThread(KCpu *cpu, OSThread **queue)
{
    KThread *t = __osRunningThread;
    uint32_t sr = cpu->status | K_SR_EXL;
    uint32_t thread_mask;
    uint32_t rcp;

    t->ctx.sr = sr;
    t->ctx.s0 = cpu->r.s0;
    t->ctx.s1 = cpu->r.s1;
    t->ctx.s2 = cpu->r.s2;
    t->ctx.s3 = cpu->r.s3;
    t->ctx.s4 = cpu->r.s4;
    t->ctx.s5 = cpu->r.s5;
    t->ctx.s6 = cpu->r.s6;
    t->ctx.s7 = cpu->r.s7;
    t->ctx.gp = cpu->r.gp;
    t->ctx.sp = cpu->r.sp;
    t->ctx.s8 = cpu->r.s8;
    t->ctx.ra = cpu->r.ra;
    t->ctx.pc = (uint32_t)cpu->r.ra;
    if (t->fp != 0) {
        int i;

        for (i = 10; i < 16; i++)       /* $f20 .. $f30 */
            t->ctx.fpr[i] = cpu->r.fpr[i];
        t->ctx.fpcsr = cpu->fpcsr;
    }
    thread_mask = t->ctx.sr & K_SR_IM;
    if (thread_mask != 0) {
        uint32_t disabled = ~__osGlobalIntMask & K_SR_IM;

        t->ctx.sr = (t->ctx.sr & ~K_SR_IM) | (thread_mask | disabled);
    }
    rcp = nat_hw_read(HW_MI_INTR_MASK);
    if (rcp != 0)
        rcp |= (~(__osGlobalIntMask >> 16) & 0x3Fu) & t->ctx.rcp;
    t->ctx.rcp = rcp;
    if (queue != NULL)
        __osEnqueueThread(queue, t);
    __osDispatchThread(cpu);
}

/* Destroys the running thread. */
void __osExceptionPanic(void)
{
    osDestroyThread(NULL);
}
