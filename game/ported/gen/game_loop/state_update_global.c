/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : state_update_global
 *   ROM addr : 0x8010B560   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/state_update_global.c (byte-matched; lock src/blob/state_update_global.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/state_update_global.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_Hidden(u32 blt, s32 hide);
s32 pp_state_update_global(u32 blt);

static /* Hidden @ 0x00000000: mechanically ported by port.py */
s32 pp_Hidden(u32 blt, s32 hide)
{
    {
        if ((hide != ((s32)(pp_ld_s8((blt + 26 /*Blit.Hide*/))))))
            {
                pp_st_s8((blt + 26 /*Blit.Hide*/), ((s8)(hide)));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
            }
        return ((s32)(pp_ld_s8((blt + 26 /*Blit.Hide*/))));
    }
}

/* state_update_global @ 0x8010B560: mechanically ported by port.py */
s32 pp_state_update_global(u32 blt)
{
    {
        if (pp_Hidden(blt, (pp_ld_s32(0x80149D98u) != 0)))
            return 1;
        pp_st_u32((blt + 4 /*Blit.image*/), ((u32)(0x80117358u)));
        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
        pp_st_u32((blt + 40 /*Blit.AnimFunc*/), ((u32)(0)));
        return 1;
    }
}

PPRet pp_thunk_state_update_global(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_state_update_global((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_state_update_global = { "state_update_global", 0x8010B560u, "i", 'i', 32, pp_thunk_state_update_global, 'g' };
