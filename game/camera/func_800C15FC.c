/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C15FC
 *   ROM addr : 0x800C15FC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/groups/camera_aspect_ratio/group.c (byte-matched; lock src/blob/groups/camera_aspect_ratio/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C15FC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C15FC(s32 slot, u16 v);

/* func_800C15FC @ 0x800C15FC: mechanically ported by port.py */
void pp_func_800C15FC(s32 slot, u16 v)
{
    {
        u32 base;
        u32 p;
        (base = (u32)(((u32)(0x8012E714u))));
        (p = (u32)(((u32)((((u32)(base) + (u32)((slot * 68)) * 1u))))));
        pp_st_u16(p, v);
    }
}

PPRet pp_thunk_func_800C15FC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C15FC((s32)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C15FC = { "func_800C15FC", 0x800C15FCu, "ii", 'v', 32, pp_thunk_func_800C15FC, 'g' };
