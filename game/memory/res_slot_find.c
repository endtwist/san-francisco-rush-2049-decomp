/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : res_slot_find
 *   ROM addr : 0x80097694   size: 260 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/resource_slot_clear/audio.c (byte-matched; lock src/blob/groups/resource_slot_clear/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/res_slot_find.c (see docs/058). */
#include "pp_rt.h"

s32 pp_res_slot_find(s32 arg0, s8 arg1);

/* res_slot_find @ 0x80097694: mechanically ported by port.py */
s32 pp_res_slot_find(s32 arg0, s8 arg1)
{
    {
        s32 i;
        for (i = 0; i < 64; i++)
            {
                if (pp_ld_u32(0x80156D38u + (u32)i * 20u + 12 /*.ptr*/) != 0 && arg0 == pp_ld_u8(0x80156D38u + (u32)i * 20u + 6 /*.id*/) && (arg1 < 0 || arg1 == pp_ld_s8(0x80156D38u + (u32)i * 20u + 5 /*.sub*/)))
                    {
                        return i;
                    }
            }
        return -1;
    }
}

PPRet pp_thunk_res_slot_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_res_slot_find((s32)a[0].v.i, (s8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_res_slot_find = { "res_slot_find", 0x80097694u, "ii", 'i', 32, pp_thunk_res_slot_find, 'g' };
