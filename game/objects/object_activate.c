/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : object_activate
 *   ROM addr : 0x800D52D4   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_main_menu_input/object_activate.c (byte-matched; lock src/blob/groups/frontier_main_menu_input/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/object_activate.c (see docs/058). */
#include "pp_rt.h"

void pp_object_activate(u32 arg0);

/* object_activate @ 0x800D52D4: mechanically ported by port.py */
void pp_object_activate(u32 arg0)
{
    {
        if ((arg0 == ((u32)((-1)))))
            {
                return;
            }
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        pp_call_v(0x800D52CCu, "i", "func_800D52CC", 1, pp_ai((u32)(arg0)));
        if ((((s32)(pp_ld_s8(((((u32)(arg0))) + (u32)(9) * 1u)))) != 0))
            {
                pp_call_v(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai((u32)(0x80146188u)), pp_ai((u32)(arg0)));
                pp_st_s8(((((u32)(arg0))) + (u32)(9) * 1u), ((s8)(0)));
            }
        pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x80146170u)), pp_ai((u32)(arg0)), pp_ai((u32)(pp_ld_u32((0x80146170u + 8 /*List.head*/)))));
        pp_st_s8(((((u32)(arg0))) + (u32)(8) * 1u), ((s8)(1)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_object_activate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_object_activate((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_object_activate = { "object_activate", 0x800D52D4u, "i", 'v', 32, pp_thunk_object_activate, 'g' };
