/*
 * slot_deactivate — marks a resource slot inactive.
 *
 * Calls res_debug_hook, then heap_block_use_count_adjust(data, 1) on the slot's data word
 * (+12), which for a block with no owner slot drops the lock count, and clears
 * the slot's active byte (+2). The file includes a private copy of
 * res_debug_hook.
 *
 * ROM: 0x800AC840 (88 bytes)
 */
#include "pp_rt.h"

static void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);
void pp_slot_deactivate(s32 index);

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

/* slot_deactivate @ 0x800AC840 */
void pp_slot_deactivate(s32 index)
{
    {
        u32 slot;
        pp_res_debug_hook(index, 0, 0);
        slot = 0x80156D38u + (u32)index * 20u;
        pp_call_v(0x800962D4u, "ii", "heap_block_use_count_adjust", 2, pp_ai(pp_ld_u32(slot + 12 /*ResSlot.data*/)), pp_ai(1));
        do
            {
                pp_st_u8(slot + 2 /*ResSlot.active*/, 0);
            }
        while (0);
    }
}

PPRet pp_thunk_slot_deactivate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_slot_deactivate((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_slot_deactivate = { "slot_deactivate", 0x800AC840u, "i", 'v', 32, pp_thunk_slot_deactivate, 'g' };
