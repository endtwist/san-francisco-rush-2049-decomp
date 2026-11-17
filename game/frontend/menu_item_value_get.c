/*
 * menu_item_value_get — binds a ghost slot for a handle.
 *
 * Returns ghost_slot_bind(h, 1, 1).
 *
 * ROM: 0x800CC804 (68 bytes)
 */
#include "pp_rt.h"

s32 pp_menu_item_value_get(u32 h);

s32 pp_menu_item_value_get(u32 h)
{
    {
        return (s32)pp_call_i(0x800CBF2Cu, "iii", "ghost_slot_bind", 3, pp_ai(h), pp_ai(1), pp_ai(1));
    }
}

PPRet pp_thunk_menu_item_value_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_menu_item_value_get(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_item_value_get = { "menu_item_value_get", 0x800CC804u, "i", 'i', 32, pp_thunk_menu_item_value_get, 'g' };
