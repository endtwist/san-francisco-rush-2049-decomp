/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : text_mode_set
 *   ROM addr : 0x800B669C   size: 20 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B669C.c (byte-matched; lock src/blob/func_800B669C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/text_mode_set.c (see docs/058). */
#include "pp_rt.h"

void pp_text_mode_set(u32 first, u32 second);

/* text_mode_set @ 0x800B669C: mechanically ported by port.py */
void pp_text_mode_set(u32 first, u32 second)
{
    {
        u32 p = 0x80118E20u;
        pp_st_u32(p + 0 /*.first*/, first);
        pp_st_u32(p + 4 /*.second*/, second);
    }
}

PPRet pp_thunk_text_mode_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_mode_set(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_text_mode_set = { "text_mode_set", 0x800B669Cu, "ii", 'v', 32, pp_thunk_text_mode_set, 'g' };
