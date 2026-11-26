/*
 * pp_rt — the runtime state the game library itself needs: the shadow stacks of the threads, the fault exit, the busy-wait hand-off, and the
 * address-range clear of the overlay loaders.
 *
 * The production library links this file and none of the call registry (pp_registry.c, registry_prod.c, the hand-adapter tables, the shim
 * table and its loud-stub fallback): game code calls its functions directly. The registry is test infrastructure (the oracles, diffcheck,
 * regcheck) and lives in libgamecore_registry.a (runtime/Makefile).
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

u8 *pp_scratch;
u32 pp_sp;
u32 pp_frame_top, pp_frame_rom_sp;
jmp_buf *pp_fault_jmp;              /* armed by test drivers and the app's car-update guard */
char pp_fault_msg[200];

void pp_rt_init(void)
{
    gc_rdram_init();
    if (!pp_scratch) {
        pp_scratch = (u8 *)calloc(1, PP_SCRATCH_SIZE);
        if (!pp_scratch) gc_fatal("pp_rt_init: cannot allocate shadow stack");
    }
    if (!pp_sp) pp_sp = PP_STACK_TOP;
}

void pp_fault(const char *what, u32 addr)
{
    snprintf(pp_fault_msg, sizeof pp_fault_msg, "%s (0x%08X)", what, addr);
    if (pp_fault_jmp) longjmp(*pp_fault_jmp, 1);
    gc_fatal("pp_fault: %s", pp_fault_msg);
}

u8 *pp_p_slow(u32 a, u32 n)
{
    u32 p = a & 0x1FFFFFFFu;
    if (a < 0x80000000u || a >= 0xC0000000u) pp_fault("bad address", a);
    if (!gc_rdram) pp_rt_init();
    if (p + n <= GC_RDRAM_SIZE) return gc_rdram + p;
    if (p >= GC_RDRAM_SIZE && p + n <= PP_MEM_SIZE) {
        if (!pp_scratch) pp_rt_init();
        return pp_scratch + (p - GC_RDRAM_SIZE);
    }
    pp_fault("bad address", a);
    return 0;
}

void (*pp_spin_hook)(void);
void pp_spin(void)
{
    if (pp_spin_hook) pp_spin_hook();
    else pp_fault("busy-wait with no other thread to end it (pp_spin_hook unset)", 0);
}

/* bzero (ROM 0x80008590, asm/us/9190.s) of an address range: zero n bytes, n signed (n <= 0: nothing). The overlay loaders clear an
 * overlay's bss with it (track/sync_maxpath_to_checkpoint.c, memory/game_load_overlay.c, modes/playgame_state_change.c) and the mixer start-up
 * its work area (audio/musyx/hw_voices_alloc.c): ranges that span several globals of the native state or a block of mixer scratch. */
void pp_shim_bzero(u32 p, s32 n)
{
    if (n <= 0) return;
    if (gc_mem_ops != 0) gc_mem_ops->zero(p, (u32)n);     /* the native state's address view */
    else memset(pp_p_slow(p, (u32)n), 0, (u32)n);         /* before the switch: the mirror */
}
