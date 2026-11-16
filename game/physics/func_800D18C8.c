/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D18C8
 *   ROM addr : 0x800D18C8   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_path_D169C/path.c (byte-matched; lock src/blob/groups/frontier_path_D169C/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D18C8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D18C8(s32 index);

/* func_800D18C8 @ 0x800D18C8: mechanically ported by port.py */
void pp_func_800D18C8(s32 index)
{
    {
        if ((((s32)(pp_ld_s16(0x8014AA14u))) < index))
            {
                pp_st_s16(0x8014AA14u, ((s16)(index)));
            }
    }
}

PPRet pp_thunk_func_800D18C8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D18C8((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D18C8 = { "func_800D18C8", 0x800D18C8u, "i", 'v', 32, pp_thunk_func_800D18C8, 'g' };
