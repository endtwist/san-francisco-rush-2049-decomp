/*
 * res_slot_data_get — returns a resource slot's data word.
 *
 * Calls res_debug_hook and returns the word at +12 of the slot (20 bytes each
 * from 0x80156D38). The file includes a private copy of res_debug_hook.
 *
 * ROM: 0x80096298 (60 bytes)
 */
#include "pp_rt.h"

static void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);
u32 pp_res_slot_data_get(s32 index);

static /* res_debug_hook @ 0x80096288 */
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

/* res_slot_data_get @ 0x80096298 */
u32 pp_res_slot_data_get(s32 index)
{
    {
        pp_res_debug_hook(index, 0, 0);
        return pp_ld_u32(0x80156D38u + (u32)index * 20u + 12 /*ResSlot.data*/);
    }
}

PPRet pp_thunk_res_slot_data_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_res_slot_data_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_slot_data_get = { "res_slot_data_get", 0x80096298u, "i", 'i', 32, pp_thunk_res_slot_data_get, 'g' };
