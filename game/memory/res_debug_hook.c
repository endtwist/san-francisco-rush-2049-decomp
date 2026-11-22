/*
 * res_debug_hook — empty hook called on every resource slot access.
 *
 * Takes a slot index and two flags and does nothing.
 *
 * ROM: 0x80096288 (16 bytes)
 */
#include "pp_rt.h"

void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);

/* res_debug_hook @ 0x80096288 */
void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2)
{
    {
        s32 t;
        if (arg0)
            {
            }
        if (arg1)
            {
            }
        t = !arg2;
        if (arg2 != 0)
            {
                if (t)
                    {
                    }
                if (t)
                    {
                    }
            }
        if (t)
            {
            }
        /* if (0) block dropped */
    }
}
