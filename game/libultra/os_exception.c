/*
 * os_exception.c -- the exception entry of the kernel and the interrupt delivery (libultra), on KThread / KCpu of os_kernel.h.
 *
 * ROM: 0x8000C980 __osException (the vector's jump to the preamble)
 * ROM: 0x8000C990 __osExceptionPreamble (saves the interrupted thread, decodes Cause, serves the pending interrupts from the highest
 *      priority down, reschedules)
 * ROM: 0x8000CEDC __osSendInterrupt (posts the message registered for an event and wakes the thread blocked on it)
 *
 * Native: the interrupted code's registers and the CP0 words are the KCpu the caller passes; the handler ends in
 * __osDispatchThread, whose return is the ROM's eret. The interrupt masks are the ROM's: SR bits 8..15 limited by
 * __osGlobalIntMask, the RCP mask in bits 16..21 of it. The cause codes are the CPU's (0: interrupt, 9: break, 11: coprocessor
 * unusable). Handler tables hold function pointers; the stack pointer the ROM switches to for a handler is not needed.
 */
#include "libultra/os_kernel.h"

#include <string.h>

/* Cause.ExcCode (bits 2..6, left in place) */
#define CAUSE_CODE_MASK 0x7Cu
#define CAUSE_INTERRUPT 0x00u
#define CAUSE_BREAK 0x24u
#define CAUSE_COP_UNUSABLE 0x2Cu
#define CAUSE_CE_MASK 0x30000000u
#define CAUSE_CE_FPU 0x10000000u            /* coprocessor 1 */

/* the CPU interrupt lines of Cause / Status bits 8..15 */
#define IP_SW1 0x0100u
#define IP_SW2 0x0200u
#define IP_RCP 0x0400u
#define IP_CART 0x0800u
#define IP_PRENMI 0x1000u
#define IP_COMPARE 0x8000u

/* event offsets (index * 8) for __osSendInterrupt */
#define EV_SW1 0x00u
#define EV_SW2 0x08u
#define EV_CART 0x10u
#define EV_COUNTER 0x18u
#define EV_SP 0x20u
#define EV_SI 0x28u
#define EV_AI 0x30u
#define EV_VI 0x38u
#define EV_PI 0x40u
#define EV_DP 0x48u
#define EV_CPU_BREAK 0x50u
#define EV_SP_BREAK 0x58u
#define EV_FAULT 0x60u
#define EV_PRENMI 0x70u

/* RCP interrupts of MI_INTR (bit numbers of the register) */
#define MI_INTR_SP 0x01u
#define MI_INTR_SI 0x02u
#define MI_INTR_AI 0x04u
#define MI_INTR_VI 0x08u
#define MI_INTR_PI 0x10u
#define MI_INTR_DP 0x20u
#define SP_STATUS_HALT_OR_BROKE 0x300u      /* the broke and the halt-on-break bits the SP handler tests */
#define SP_STATUS_CLEAR_INTR 0x8008u        /* clear the SP interrupt and the signal-0 bit */
#define MI_MODE_CLEAR_DP_INTR 0x800u
#define AI_STATUS_CLEAR_INTR 1u
#define PI_STATUS_CLEAR_INTR 2u

/* the exception vector: the ROM copies four instructions that jump here */
void __osException(KCpu *cpu)
{
    __osExceptionPreamble(cpu);
}

/* Posts the message the event registered, if the queue has room, and moves the first thread blocked on it to the run queue. */
void __osSendInterrupt(uint32_t event_offset)
{
    KEventState *event = &__osEventStateTab[event_offset / 8u];
    OSMesgQueue *mq = event->mq;

    if (mq != NULL && mq->validCount < mq->msgCount) {
        int32_t slot = (mq->first + mq->validCount) % mq->msgCount;

        mq->msg[slot] = event->msg;
        mq->validCount++;
        if (mq->mtqueue != NULL)
            __osEnqueueThread(&os_run_queue, __osPopThread(&mq->mtqueue));
    }
}

/* the running thread goes back to the run queue (first when it is not outranked) and the first runnable thread runs */
static void reschedule(KCpu *cpu, KThread *t)
{
    if (os_run_queue != NULL && t->os.priority < os_run_queue->priority) {
        __osEnqueueThread(&os_run_queue, t);
    } else {
        t->os.next = os_run_queue;
        os_run_queue = &t->os;
    }
    __osDispatchThread(cpu);
}

/* an unexpected exception: the thread stops with the fault flag, the fault event is posted */
static void fault(KCpu *cpu, KThread *t)
{
    __osFaultedThread = t;
    t->os.state = OS_STATE_STOPPED;
    t->os.flags = 2;
    t->ctx.badvaddr = cpu->badvaddr;
    __osSendInterrupt(EV_FAULT);
    __osDispatchThread(cpu);
}

/* the RCP interrupts pending in MI_INTR (and enabled): each one acknowledged and posted, in the ROM's priority order */
static void serve_rcp_interrupts(void)
{
    uint32_t pending = nat_hw_read(HW_MI_INTR) & (__osGlobalIntMask >> 16);

    if (pending & MI_INTR_SP) {
        uint32_t sp_status = nat_hw_read(HW_SP_STATUS) & SP_STATUS_HALT_OR_BROKE;

        nat_hw_write(HW_SP_STATUS, SP_STATUS_CLEAR_INTR);
        pending &= 0x3Eu;
        __osSendInterrupt(sp_status != 0 ? EV_SP : EV_SP_BREAK);
        if (pending == 0)
            return;
    }
    if (pending & MI_INTR_VI) {
        pending &= 0x37u;
        nat_hw_write(HW_VI_CURRENT, 0);
        __osSendInterrupt(EV_VI);
        if (pending == 0)
            return;
    }
    if (pending & MI_INTR_AI) {
        pending &= 0x3Bu;
        nat_hw_write(HW_AI_STATUS, AI_STATUS_CLEAR_INTR);
        __osSendInterrupt(EV_AI);
        if (pending == 0)
            return;
    }
    if (pending & MI_INTR_SI) {
        pending &= 0x3Du;
        nat_hw_write(HW_SI_STATUS, 0);
        __osSendInterrupt(EV_SI);
        if (pending == 0)
            return;
    }
    if (pending & MI_INTR_PI) {
        pending &= 0x2Fu;
        nat_hw_write(HW_PI_STATUS, PI_STATUS_CLEAR_INTR);
        if (__osPiIntHandler.handler == NULL || __osPiIntHandler.handler(0) == 0)
            __osSendInterrupt(EV_PI);
        if (pending == 0)
            return;
    }
    if (pending & MI_INTR_DP) {
        nat_hw_write(HW_MI_MODE, MI_MODE_CLEAR_DP_INTR);
        __osSendInterrupt(EV_DP);
    }
}

void __osExceptionPreamble(KCpu *cpu)
{
    KThread *t = __osRunningThread;
    uint32_t status = cpu->status;
    uint32_t thread_mask;
    uint32_t effective;
    uint32_t rcp;
    uint32_t cause;
    uint32_t code;

    cpu->status = status & ~3u;                         /* interrupts off, exception level off */
    t->ctx.sr = status;
    memcpy(&t->ctx, &cpu->r, offsetof(KContext, sr));   /* every general register, lo and hi */

    /* the thread's interrupt mask: the kernel's global mask keeps some lines on whatever the thread asked */
    effective = status;
    thread_mask = status & K_SR_IM;
    if (thread_mask != 0) {
        uint32_t disabled = ~__osGlobalIntMask & K_SR_IM;

        t->ctx.sr = (status & ~K_SR_IM) | (thread_mask | disabled);
        effective = (status & ~K_SR_IM) | (thread_mask & __osGlobalIntMask & K_SR_IM);
    }
    rcp = nat_hw_read(HW_MI_INTR_MASK);
    if (rcp != 0)
        rcp |= (~(__osGlobalIntMask >> 16) & 0x3Fu) & t->ctx.rcp;
    t->ctx.rcp = rcp;
    t->ctx.pc = cpu->epc;
    if (t->fp != 0) {
        t->ctx.fpcsr = cpu->fpcsr;
        memcpy(t->ctx.fpr, cpu->r.fpr, sizeof t->ctx.fpr);
    }
    cause = cpu->cause;
    t->ctx.cause = cause;
    t->os.state = OS_STATE_RUNNABLE;
    code = cause & CAUSE_CODE_MASK;

    if (code == CAUSE_BREAK) {
        t->os.flags = 1;
        __osSendInterrupt(EV_CPU_BREAK);
        reschedule(cpu, t);
        return;
    }
    if (code == CAUSE_COP_UNUSABLE) {
        if ((cause & CAUSE_CE_MASK) != CAUSE_CE_FPU) {
            fault(cpu, t);
            return;
        }
        t->ctx.sr |= K_SR_CU1;                          /* the first FPU use: the thread owns the FPU from now on */
        t->fp = 1;
        t->os.next = os_run_queue;
        os_run_queue = &t->os;
        __osDispatchThread(cpu);
        return;
    }
    if (code != CAUSE_INTERRUPT) {
        fault(cpu, t);
        return;
    }

    {
        uint32_t lines = effective & cause;             /* interrupt lines both asserted and enabled */

        for (;;) {
            if (lines & IP_COMPARE) {
                uint32_t compare = cpu->compare;

                cpu->compare = compare;                 /* writing Compare clears the timer line */
                __osSendInterrupt(EV_COUNTER);
                lines &= ~IP_COMPARE;
            } else if (lines & 0x4000u) {
                lines &= ~0x4000u;
            } else if (lines & 0x2000u) {
                lines &= ~0x2000u;
            } else if (lines & IP_PRENMI) {
                t->ctx.sr &= ~IP_PRENMI;
                if (__osShutdown != 0)
                    break;
                __osShutdown = 1;
                __osSendInterrupt(EV_PRENMI);
                if (os_run_queue != NULL)
                    ((KThread *)os_run_queue)->ctx.sr &= ~IP_PRENMI;
                break;
            } else if (lines & IP_CART) {
                KHwIntSlot *slot = &__osHwIntTable[1];

                lines &= ~IP_CART;
                if (slot->handler != NULL && slot->handler(0) != 0)
                    break;
                __osSendInterrupt(EV_CART);
            } else if (lines & IP_RCP) {
                serve_rcp_interrupts();
                lines &= ~IP_RCP;
            } else if (lines & IP_SW2) {
                cause &= ~IP_SW2;
                cpu->cause = cause;
                __osSendInterrupt(EV_SW2);
                lines &= ~IP_SW2;
            } else if (lines & IP_SW1) {
                cause &= ~IP_SW1;
                cpu->cause = cause;
                __osSendInterrupt(EV_SW1);
                lines &= ~IP_SW1;
            } else {
                break;
            }
        }
    }
    reschedule(cpu, t);
}
