/*
 * res_debug_hook — empty hook called on every resource slot access.
 *
 * Takes a slot index and two flags and does nothing.
 *
 * ROM: 0x80096288 (16 bytes)
 */
#include "native/types.h"

void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);

void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2)
{
    (void)arg0;
    (void)arg1;
    (void)arg2;
}
