/*
 * os_cpu.c -- the CP0 registers, the TLB, the interrupt-mask globals and the timer list of the kernel (libultra), on the host
 * state KCp0 of os_kernel.h.
 *
 * ROM: 0x8000D770 __osSetSR
 * ROM: 0x8000D780 __osGetSR
 * ROM: 0x8000D790 __osSetFpcCsr
 * ROM: 0x8000DBB0 osCauseGet
 * ROM: 0x8000D840 __osTlbFlush
 * ROM: 0x8000D890 __osTlbInit
 * ROM: 0x8000FCB0 __osProbeTLB
 * ROM: 0x800100C0 __osSetGlobalIntMask
 * ROM: 0x8000FDA0 __osResetGlobalIntMask
 * ROM: 0x8000C090 dll_init (= __osTimerServicesInit)
 *
 * Native: the registers are words of k_cp0; tlbwi / tlbr / tlbp are the loops below on k_cp0.tlb[]. The 64-bit helpers of the
 * compiler (__udivdi3, __ashldi3, __muldi3, __floatundisf, ...) are C operators of the native build and have no function
 * (tools/native/design_decisions.tsv).
 */
#include "libultra/os_kernel.h"

#include <string.h>

#define STATUS_IE 0x1u
#define TLB_ENTRIES 32
#define TLB_WIRED_ENTRY 0x1Fu
#define TLB_FLUSH_FIRST 0x1E            /* entries 0x1E .. 0 are flushed, the wired entry 0x1F is set by __osTlbInit */
#define ENTRY_HI_INVALID 0x80000000u    /* a kseg0 address no mapping matches */
#define ENTRY_HI_WIRED 0xC0000000u
#define ENTRY_LO_VALID 0x2u
#define ENTRY_LO_GLOBAL 0x1u
#define ENTRY_LO_PFN_MASK 0x3FFFFFC0u
#define TLB_PAGE_MIN 0x2000u
#define TLB_NOT_FOUND 0x80000000u

KCp0 k_cp0;
uint64_t k_vi_time_accum;
uint32_t k_vi_last_count;
uint32_t k_vi_retrace_count;
KTimerList k_timer_head;

void __osSetSR(uint32_t value)
{
    k_cp0.status = value;
}

uint32_t __osGetSR(void)
{
    return k_cp0.status;
}

uint32_t __osSetFpcCsr(uint32_t value)
{
    uint32_t old = k_cp0.fpcsr;

    k_cp0.fpcsr = value;
    return old;
}

uint32_t osCauseGet(void)
{
    return k_cp0.cause;
}

/* tlbwi: the entry registers into the entry the Index register names */
static void tlb_write_indexed(void)
{
    KTlbEntry *e = &k_cp0.tlb[k_cp0.index & (TLB_ENTRIES - 1)];

    e->entry_hi = k_cp0.entry_hi;
    e->entry_lo0 = k_cp0.entry_lo0;
    e->entry_lo1 = k_cp0.entry_lo1;
    e->page_mask = k_cp0.page_mask;
}

/* Maps every entry but the wired one to an address nothing uses. */
void __osTlbFlush(void)
{
    uint32_t saved_hi = k_cp0.entry_hi;
    int32_t index;

    k_cp0.entry_hi = ENTRY_HI_INVALID;
    k_cp0.entry_lo0 = 0;
    k_cp0.entry_lo1 = 0;
    for (index = TLB_FLUSH_FIRST; index >= 0; index--) {
        k_cp0.index = (uint32_t)index;
        tlb_write_indexed();
    }
    k_cp0.entry_hi = saved_hi;
}

/* Writes the wired entry: kseg2 (0xC0000000) mapped to the physical window at 0x80000000, valid, 4 KB pages. */
void __osTlbInit(void)
{
    uint32_t saved_hi = k_cp0.entry_hi;

    k_cp0.index = TLB_WIRED_ENTRY;
    k_cp0.page_mask = 0;
    k_cp0.entry_hi = ENTRY_HI_WIRED;
    k_cp0.entry_lo0 = (0x80000000u >> 6) | 0x17u;
    k_cp0.entry_lo1 = 1;
    tlb_write_indexed();
    k_cp0.entry_hi = saved_hi;
}

/* tlbp: the index of the entry that maps entry_hi, or TLB_NOT_FOUND */
static uint32_t tlb_probe(void)
{
    uint32_t i;

    for (i = 0; i < TLB_ENTRIES; i++) {
        const KTlbEntry *e = &k_cp0.tlb[i];
        uint32_t vpn_mask = ~(e->page_mask | 0x1FFFu);
        int global = (e->entry_lo0 & e->entry_lo1 & ENTRY_LO_GLOBAL) != 0;

        if (((e->entry_hi ^ k_cp0.entry_hi) & vpn_mask) == 0 && (global || ((e->entry_hi ^ k_cp0.entry_hi) & 0xFFu) == 0))
            return i;
    }
    return TLB_NOT_FOUND;
}

/* The physical address the TLB maps vaddr to, -1 when no valid entry does. */
int32_t __osProbeTLB(uint32_t vaddr)
{
    uint32_t saved_hi = k_cp0.entry_hi;
    uint32_t index;
    int32_t result = -1;

    k_cp0.entry_hi = (saved_hi & 0xFFu) | (vaddr & ~0x1FFFu);
    index = tlb_probe();
    k_cp0.index = index;
    if ((index & TLB_NOT_FOUND) == 0) {
        const KTlbEntry *e = &k_cp0.tlb[index];
        uint32_t half = (e->page_mask + TLB_PAGE_MIN) >> 1;     /* the size of one page of the pair */
        uint32_t lo = (vaddr & half) == 0 ? e->entry_lo0 : e->entry_lo1;

        k_cp0.entry_lo0 = e->entry_lo0;
        k_cp0.entry_lo1 = e->entry_lo1;
        k_cp0.page_mask = e->page_mask;
        if (lo & ENTRY_LO_VALID)
            result = (int32_t)(((lo & ENTRY_LO_PFN_MASK) << 6) + (vaddr & (half - 1u)));
    }
    k_cp0.entry_hi = saved_hi;
    return result;
}

/* interrupts off for the update of the global mask, restored to what they were */
static uint32_t disable_int(void)
{
    uint32_t was = k_cp0.status & STATUS_IE;

    k_cp0.status &= ~STATUS_IE;
    return was;
}

static void restore_int(uint32_t was)
{
    k_cp0.status = (k_cp0.status & ~STATUS_IE) | was;
}

void __osSetGlobalIntMask(uint32_t mask)
{
    uint32_t was = disable_int();

    __osGlobalIntMask |= mask;
    restore_int(was);
}

void __osResetGlobalIntMask(uint32_t mask)
{
    uint32_t was = disable_int();

    __osGlobalIntMask &= ~(mask & ~0x401u);
    restore_int(was);
}

/* Clears the VI time counters and makes the timer list empty and circular. */
void __osTimerServicesInit(void)
{
    k_vi_time_accum = 0;
    k_vi_last_count = 0;
    k_vi_retrace_count = 0;
    k_timer_head.prev = &k_timer_head;
    k_timer_head.next = k_timer_head.prev;
    k_timer_head.remaining = 0;
    k_timer_head.interval = k_timer_head.remaining;
    k_timer_head.mq = NULL;
    k_timer_head.msg = NULL;
}
