/*
 * res_debug_hook — empty hook called on every resource slot access.
 *
 * Takes a slot index and two flags and does nothing.
 *
 * ROM: 0x80096288 (16 bytes)
 */
#include "native/types.h"

void pp_res_debug_hook(s32 slot, s32 flag_a, s32 flag_b);

void pp_res_debug_hook(s32 slot, s32 flag_a, s32 flag_b)
{
    (void)slot;
    (void)flag_a;
    (void)flag_b;
}
