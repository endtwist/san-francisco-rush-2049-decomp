/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_item_value_get
 *   ROM addr : 0x800CC804   size: 68 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/menu_cc040_20261004/group.c (byte-matched; lock src/blob/groups/menu_cc040_20261004/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/menu_item_value_get.c (see docs/058). */
#include "pp_rt.h"

s32 pp_menu_item_value_get(u32 h);

/* menu_item_value_get @ 0x800CC804: mechanically ported by port.py */
s32 pp_menu_item_value_get(u32 h)
{
    {
        return ((s32)pp_call_i(0x800CBF2Cu, "iii", "func_800CBF2C", 3, pp_ai((u32)(h)), pp_ai((u32)(1)), pp_ai((u32)(1))));
    }
}

PPRet pp_thunk_menu_item_value_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_menu_item_value_get((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_item_value_get = { "menu_item_value_get", 0x800CC804u, "i", 'i', 32, pp_thunk_menu_item_value_get, 'g' };
