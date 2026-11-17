/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : hud_obj_pool_init
 *   ROM addr : 0x800A5488   size: 116 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A5488.c (byte-matched; lock src/blob/func_800A5488.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/hud/hud_obj_pool_init.c (see docs/058). */
#include "pp_rt.h"

void pp_hud_obj_pool_init(void);

/* hud_obj_pool_init @ 0x800A5488: mechanically ported by port.py */
void pp_hud_obj_pool_init(void)
{
    {
        s32 i;
        for (i = 0; i < 200; i++)
            {
                pp_st_s32(0x80149450u + (u32)i * 4u, (s32)(0x80146210u + (u32)(i << 6) * 1u));
            }
        pp_st_s32(0x80149788u, 0);
        pp_st_s32(0x801146E8u, 0);
    }
}

PPRet pp_thunk_hud_obj_pool_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hud_obj_pool_init();
    return r;
}
const PPPortInfo pp_info_hud_obj_pool_init = { "hud_obj_pool_init", 0x800A5488u, "", 'v', 32, pp_thunk_hud_obj_pool_init, 'g' };
