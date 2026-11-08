/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B0618
 *   ROM addr : 0x800B0618   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800B0618.c (byte-matched; lock src/blob/func_800B0618.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B0618.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B0618(void);

/* func_800B0618 @ 0x800B0618: mechanically ported by port.py */
void pp_func_800B0618(void)
{
    {
        u32 p;
        while ((((p = (u32)(pp_ld_u32(0x801391F0u)))) != ((u32)(0))))
            {
                pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(p)), pp_ai((u32)(1)));
            }
        pp_call_v(0x800B0580u, "", "func_800B0580", 0);
    }
}

PPRet pp_thunk_func_800B0618(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B0618();
    return r;
}
const PPPortInfo pp_info_func_800B0618 = { "func_800B0618", 0x800B0618u, "", 'v', 32, pp_thunk_func_800B0618, 'g' };
