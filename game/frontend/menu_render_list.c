/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_render_list
 *   ROM addr : 0x800CB9A0   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/menu_render_list.c (byte-matched; lock src/blob/menu_render_list.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/menu_render_list.c (see docs/058). */
#include "pp_rt.h"

void pp_menu_render_list(u32 arg0);

/* menu_render_list @ 0x800CB9A0: mechanically ported by port.py */
void pp_menu_render_list(u32 arg0)
{
    {
        u32 temp_a1;
        (temp_a1 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((4)) * 1u)))))));
        if ((temp_a1 != ((u32)((((u32)(0)))))))
            {
                pp_call_v(0x800A2680u, "i", "AdjustSpeed", 1, pp_ai((u32)(temp_a1)));
            }
    }
}

PPRet pp_thunk_menu_render_list(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_render_list((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_render_list = { "menu_render_list", 0x800CB9A0u, "i", 'v', 32, pp_thunk_menu_render_list, 'g' };
