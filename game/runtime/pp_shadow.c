/*
 * pp_shadow — the N64 view of RDRAM and the shadow stacks for test and tool infrastructure (pp_shadow.h): the accessors' slow path and the
 * address-range clear of the shims. Linked into libgamecore_registry.a, not into the production library.
 *
 * ROM: none (C helper)
 */
#include "pp_shadow.h"

u8 *pp_p_slow(u32 a, u32 n)
{
    u32 p = a & 0x1FFFFFFFu;
    if (a < 0x80000000u || a >= 0xC0000000u) pp_fault("bad address", a);
    if (!gc_rdram) { gc_rdram_init(); pp_rt_init(); }
    if (p + n <= GC_RDRAM_SIZE) return gc_rdram + p;
    if (p >= GC_RDRAM_SIZE && p + n <= PP_MEM_SIZE) return pp_scratch + (p - GC_RDRAM_SIZE);
    pp_fault("bad address", a);
    return 0;
}

/* bzero (ROM: 0x80008590, asm/us/9190.s) of an N64 address range: zero n bytes, n signed (n <= 0: nothing) */
void pp_shim_bzero(u32 p, s32 n)
{
    if (n <= 0) return;
    if (gc_mem_ops != 0) gc_mem_ops->zero(p, (u32)n);     /* the native state's address view */
    else memset(pp_p_slow(p, (u32)n), 0, (u32)n);         /* before the switch: the mirror */
}
