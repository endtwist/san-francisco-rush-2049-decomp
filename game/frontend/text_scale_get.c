/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : text_scale_get
 *   ROM addr : 0x800BEA30   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BEA30.c (byte-matched; lock src/blob/func_800BEA30.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/text_scale_get.c (see docs/058). */
#include "pp_rt.h"

f32 pp_text_scale_get(void);

/* text_scale_get @ 0x800BEA30: mechanically ported by port.py */
f32 pp_text_scale_get(void)
{
    {
        return pp_ld_f32(0x8017A630u);
    }
}

PPRet pp_thunk_text_scale_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_text_scale_get();
    return r;
}
const PPPortInfo pp_info_text_scale_get = { "text_scale_get", 0x800BEA30u, "", 'f', 32, pp_thunk_text_scale_get, 'g' };
