/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : slot_value_get
 *   ROM addr : 0x80096298   size: 60 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/groups/slot_sound/group.c (byte-matched; lock src/blob/groups/slot_sound/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/slot_value_get.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_80096288(s32 arg0, s32 arg1, s32 arg2);
u32 pp_slot_value_get(s32 index);

static /* func_80096288 @ 0x80096288: mechanically ported by port.py */
void pp_func_80096288(s32 arg0, s32 arg1, s32 arg2)
{
    {
        s32 t;
        if (arg0)
            {
            }
        if (arg1)
            {
            }
        (t = (s32)((!arg2)));
        if ((arg2 != 0))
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

/* slot_value_get @ 0x80096298: mechanically ported by port.py */
u32 pp_slot_value_get(s32 index)
{
    {
        pp_func_80096288(index, 0, 0);
        return pp_ld_u32(((0x80156D38u + (u32)(index) * 20u) + 12 /*ResSlot.data*/));
    }
}

PPRet pp_thunk_slot_value_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_slot_value_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_slot_value_get = { "slot_value_get", 0x80096298u, "i", 'i', 32, pp_thunk_slot_value_get, 'g' };
