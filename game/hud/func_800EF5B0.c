/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800EF5B0
 *   ROM addr : 0x800EF5B0   size: 124 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800EF5B0.c (byte-matched; lock src/blob/func_800EF5B0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800EF5B0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800EF5B0(u32 blit, u32 name, s32 preserve);

/* func_800EF5B0 @ 0x800EF5B0: mechanically ported by port.py */
void pp_func_800EF5B0(u32 blit, u32 name, s32 preserve)
{
    {
        u32 ti;
        pp_st_u32((blit + 0 /*Blit.name*/), name);
        if (preserve)
            {
                if ((!((ti = (u32)(pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)(pp_ld_u32((blit + 0 /*Blit.name*/)))), pp_ai((u32)((blit + 12 /*Blit.texIndex*/))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(1))))))))
                    {
                    }
                pp_st_u32((blit + 8 /*Blit.info*/), ti);
            }
        else
            {
                pp_call_v(0x800B362Cu, "i", "collision_sound_play", 1, pp_ai((u32)(blit)));
            }
        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blit)));
    }
}

PPRet pp_thunk_func_800EF5B0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800EF5B0((u32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800EF5B0 = { "func_800EF5B0", 0x800EF5B0u, "iii", 'v', 32, pp_thunk_func_800EF5B0, 'g' };
