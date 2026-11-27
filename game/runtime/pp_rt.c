/*
 * pp_rt — the runtime state the game library itself needs: the shadow stacks of the threads, the fault exit and the busy-wait hand-off.
 *
 * The production library links this file and none of the call registry (pp_registry.c, registry_prod.c, the hand-adapter tables, the shim
 * table and its loud-stub fallback, pp_shadow.c): game code calls its functions directly. The registry is test infrastructure (the oracles,
 * diffcheck, regcheck) and lives in libgamecore_registry.a (runtime/Makefile).
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

static u8 shadow_stacks[PP_SCRATCH_SIZE];
u8 *pp_scratch = shadow_stacks;
u8 *pp_sp;
u8 *pp_frame_top, *pp_frame_rom_sp;
jmp_buf *pp_fault_jmp;              /* armed by test drivers and the app's car-update guard */
char pp_fault_msg[200];

void pp_rt_init(void)
{
    if (!pp_sp) pp_sp = PP_STACK_TOP;
}

void pp_fault(const char *what, u32 addr)
{
    snprintf(pp_fault_msg, sizeof pp_fault_msg, "%s (0x%08X)", what, addr);
    if (pp_fault_jmp) longjmp(*pp_fault_jmp, 1);
    gc_fatal("pp_fault: %s", pp_fault_msg);
}

void (*pp_spin_hook)(void);
void pp_spin(void)
{
    if (pp_spin_hook) pp_spin_hook();
    else pp_fault("busy-wait with no other thread to end it (pp_spin_hook unset)", 0);
}
