/* bx_mem.c — mirror binding + scratch allocator (see bx_mem.h). */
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
    u32 a = g_scratch;
    g_scratch = (g_scratch + size + 15u) & ~15u;
    if (g_scratch > BX_SCRATCH_END) g_scratch = BX_SCRATCH_BASE; /* wrap: scratch is per-call */
    return a;
}
void bx_scratch_reset(void) { g_scratch = BX_SCRATCH_BASE; }
