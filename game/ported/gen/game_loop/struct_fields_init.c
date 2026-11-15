/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : struct_fields_init
 *   ROM addr : 0x800B0550   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/struct_fields_init.c (byte-matched; lock src/blob/struct_fields_init.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/struct_fields_init.c (see docs/058). */
#include "pp_rt.h"

void pp_struct_fields_init(u32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4);

/* struct_fields_init @ 0x800B0550: mechanically ported by port.py */
void pp_struct_fields_init(u32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4)
{
    {
        pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((12)) * 1u)))), arg1);
        pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))), arg3);
        pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((8)) * 1u)))), arg2);
        pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((0)) * 1u)))), arg4);
        pp_call_v(0x800B04D0u, "i", "pool_linked_list_init", 1, pp_ai((u32)(arg0)));
    }
}

PPRet pp_thunk_struct_fields_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_struct_fields_init((u32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (u8)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_struct_fields_init = { "struct_fields_init", 0x800B0550u, "iiiii", 'v', 32, pp_thunk_struct_fields_init, 'g' };
