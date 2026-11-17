/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : slot_deactivate
 *   ROM addr : 0x800AC840   size: 88 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/groups/slot_sound/group.c (byte-matched; lock src/blob/groups/slot_sound/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/slot_deactivate.c (see docs/058). */
#include "pp_rt.h"

static void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);
void pp_slot_deactivate(s32 index);

static /* res_debug_hook @ 0x80096288: mechanically ported by port.py */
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

/* slot_deactivate @ 0x800AC840: mechanically ported by port.py */
void pp_slot_deactivate(s32 index)
{
    {
        u32 slot;
        pp_res_debug_hook(index, 0, 0);
        slot = 0x80156D38u + (u32)index * 20u;
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai(pp_ld_u32(slot + 12 /*ResSlot.data*/)), pp_ai(1));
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
