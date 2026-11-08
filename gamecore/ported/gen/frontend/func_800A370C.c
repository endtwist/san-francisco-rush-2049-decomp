/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A370C
 *   ROM addr : 0x800A370C   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/menu_save_options/save.c (byte-matched; lock src/blob/groups/menu_save_options/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A370C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A370C(u32 list);

/* func_800A370C @ 0x800A370C: mechanically ported by port.py */
void pp_func_800A370C(u32 list)
{
    {
        pp_st_s32((list + 8 /*ListHead.unk8*/), 0);
        pp_st_s32((list + 12 /*ListHead.unkC*/), 0);
        pp_st_s32((list + 4 /*ListHead.unk4*/), 0);
    }
}

PPRet pp_thunk_func_800A370C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A370C((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A370C = { "func_800A370C", 0x800A370Cu, "i", 'v', 32, pp_thunk_func_800A370C, 'g' };
