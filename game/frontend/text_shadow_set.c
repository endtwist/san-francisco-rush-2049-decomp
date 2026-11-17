/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : text_shadow_set
 *   ROM addr : 0x800BEA3C   size: 28 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BEA3C.c (byte-matched; lock src/blob/func_800BEA3C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/text_shadow_set.c (see docs/058). */
#include "pp_rt.h"

void pp_text_shadow_set(u32 _a_first_w0, u32 _a_second_w0);

/* text_shadow_set @ 0x800BEA3C: mechanically ported by port.py */
void pp_text_shadow_set(u32 _a_first_w0, u32 _a_second_w0)
{
    PP_FRAME(_fp, 8);
    pp_st_u32(_fp + 0, _a_first_w0);
    pp_st_u32(_fp + 4, _a_second_w0);
    {
        pp_copy(0x80118E28u, _fp + 0, 4u);
        pp_copy(0x80118E2Cu, _fp + 4, 4u);
    }
}

PPRet pp_thunk_text_shadow_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_shadow_set(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_text_shadow_set = { "text_shadow_set", 0x800BEA3Cu, "ii", 'v', 32, pp_thunk_text_shadow_set, 'g' };
