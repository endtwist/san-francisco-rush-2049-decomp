/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : main_menu_render
 *   ROM addr : 0x800DEC8C   size: 236 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/main_menu_render.c (byte-matched; lock src/blob/main_menu_render.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/main_menu_render.c (see docs/058). */
#include "pp_rt.h"

void pp_main_menu_render(void);

/* main_menu_render @ 0x800DEC8C: mechanically ported by port.py */
void pp_main_menu_render(void)
{
    {
        s32 i;
        u32 node;
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
            {
                if ((pp_ld_u32(((0x8014A118u + (u32)(i) * 76u) + 68 /*.node*/)) != ((u32)((-1)))))
                    {
                        (node = (u32)(pp_ld_u32(((0x8014A118u + (u32)(i) * 76u) + 68 /*.node*/))));
                        pp_call_v(0x800DEBACu, "iiiii", "main_menu_input", 5, pp_ai((u32)(node)), pp_ai((u32)(((0x8014A250u + (u32)(pp_ld_u8(((0x8014A118u + (u32)(i) * 76u) + 0 /*.model*/))) * 2056u) + 556 /*.pos*/))), pp_ai((u32)(0x801141B0u)), pp_ai((u32)(((0x80150B70u + (u32)(i) * 152u) + 24 /*.b*/))), pp_ai((u32)(((0x80150B70u + (u32)(i) * 152u) + 12 /*.a*/))));
                    }
            }
    }
}

PPRet pp_thunk_main_menu_render(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_main_menu_render();
    return r;
}
const PPPortInfo pp_info_main_menu_render = { "main_menu_render", 0x800DEC8Cu, "", 'v', 32, pp_thunk_main_menu_render, 'g' };
