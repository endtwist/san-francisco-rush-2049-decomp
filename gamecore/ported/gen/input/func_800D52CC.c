/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D52CC
 *   ROM addr : 0x800D52CC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_main_menu_input/main_menu_input.c (byte-matched; lock src/blob/groups/frontier_main_menu_input/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D52CC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D52CC(u32 node);

/* func_800D52CC @ 0x800D52CC: mechanically ported by port.py */
void pp_func_800D52CC(u32 node)
{
    {
        if (node)
            {
            }
        /* if (0) block dropped */
    }
}

PPRet pp_thunk_func_800D52CC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D52CC((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D52CC = { "func_800D52CC", 0x800D52CCu, "i", 'v', 32, pp_thunk_func_800D52CC, 'g' };
