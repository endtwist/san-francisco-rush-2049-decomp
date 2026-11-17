/*
 * bx_mem — binds the RDRAM mirror for battle code and provides the scratch allocator.
 *
 * Holds the pointer that bx_mem.h's accessors use, and a small bump allocator for
 * scratch buffers (bx_scratch_alloc); the test harness arms a longjmp around a candidate
 * run so a fault stops it.
 *
 * ROM: none (C helper)
 */
#include "bx_mem.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

/* armed by the test harness around a candidate run */
jmp_buf *bx_fault_jmp;
char bx_fault_msg[160];
void bx_fault(const char *what)
{
    snprintf(bx_fault_msg, sizeof bx_fault_msg, "%s", what);
    if (bx_fault_jmp) longjmp(*bx_fault_jmp, 1);
#ifdef BX_ON_PP
    pp_fault(what, 0);              /* longjmps if a driver armed it, else fatal */
#endif
    fprintf(stderr, "FATAL battle: %s\n", what);
    abort();
}

uint8_t *bx_mem;

#define BX_SCRATCH_BASE 0x80800000u
#define BX_SCRATCH_END  0x80830000u   /* oracle stack lives above this */
static u32 g_scratch = BX_SCRATCH_BASE;

u32 bx_scratch_alloc(u32 size)
{
#ifdef BX_ON_PP
    /* Production (app / runner): the ROM keeps these buffers in its own stack frame, so take them from
     * the calling thread's shadow stack. pp_run_port restores pp_sp when the dispatched battle entry
     * returns, which releases them. The fixed range below is the oracle's free scratch, but in the app it
     * is where boot_os keeps every thread's shadow stack: bumping through it overwrote other threads'
     * frames (2P battle: the audio thread's scheduler client -> osSendMesg on a garbage queue). */
    pp_sp = (pp_sp - size) & ~15u;
    if (pp_sp < 0x80800000u) pp_fault("bx_scratch_alloc: shadow stack exhausted", pp_sp);
    return pp_sp;
#endif
    u32 a = g_scratch;
    g_scratch = (g_scratch + size + 15u) & ~15u;
    if (g_scratch > BX_SCRATCH_END) g_scratch = BX_SCRATCH_BASE; /* wrap: scratch is per-call */
    return a;
}
void bx_scratch_reset(void) { g_scratch = BX_SCRATCH_BASE; }
