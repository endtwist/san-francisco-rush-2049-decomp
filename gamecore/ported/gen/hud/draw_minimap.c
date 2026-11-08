/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : draw_minimap
 *   ROM addr : 0x800C9404   size: 124 bytes   image: game (0x80086A50)
 *   subsystem: hud
 *   source   : SFRush2049-decomp/src/blob/draw_minimap.c (byte-matched; lock src/blob/draw_minimap.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/draw_minimap.c (see docs/058). */
#include "pp_rt.h"

void pp_draw_minimap(void);

/* draw_minimap @ 0x800C9404: mechanically ported by port.py */
void pp_draw_minimap(void)
{
    {
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x80150F88u)))), pp_ai((u32)(0)), pp_ai((u32)(1152u)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x80151410u)))), pp_ai((u32)(0)), pp_ai((u32)(256u)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x80151578u)))), pp_ai((u32)(0)), pp_ai((u32)(96u)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x801515F8u)))), pp_ai((u32)(0)), pp_ai((u32)(24u)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x80151618u)))), pp_ai((u32)(0)), pp_ai((u32)(112u)));
    }
}

PPRet pp_thunk_draw_minimap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_draw_minimap();
    return r;
}
const PPPortInfo pp_info_draw_minimap = { "draw_minimap", 0x800C9404u, "", 'v', 32, pp_thunk_draw_minimap, 'g' };
