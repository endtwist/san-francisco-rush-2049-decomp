/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A43FC
 *   ROM addr : 0x800A43FC   size: 212 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A43FC.c (byte-matched; lock src/blob/func_800A43FC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A43FC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A43FC(void);

/* func_800A43FC @ 0x800A43FC: mechanically ported by port.py */
void pp_func_800A43FC(void)
{
    {
        s32 i;
        if (pp_ld_s8(0x8011EAE0u))
            {
                for ((i = (s32)(0)); (i < 4); (i++))
                    {
                        if ((((((s32)(pp_ld_u8(((0x80149440u + (u32)(i) * 4u) + 2 /*OSContStatus.status*/)))) & 1)) && (!((((s32)(pp_ld_u8(((0x80149440u + (u32)(i) * 4u) + 2 /*OSContStatus.status*/)))) & 2)))))
                            {
                                if ((!pp_ld_s8(((0x80144030u + (u32)(i) * 772u) + 2 /*Pak772.inserted*/))))
                                    {
                                        pp_st_s8(((0x80144030u + (u32)(i) * 772u) + 2 /*Pak772.inserted*/), ((s8)(1)));
                                    }
                            }
                        else
                            if (pp_ld_s8(((0x80144030u + (u32)(i) * 772u) + 2 /*Pak772.inserted*/)))
                                {
                                    pp_st_s8(((0x80144030u + (u32)(i) * 772u) + 2 /*Pak772.inserted*/), ((s8)(0)));
                                    pp_st_s8(((0x80144030u + (u32)(i) * 772u) + 3 /*Pak772.changed*/), ((s8)(1)));
                                }
                    }
            }
    }
}

PPRet pp_thunk_func_800A43FC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A43FC();
    return r;
}
const PPPortInfo pp_info_func_800A43FC = { "func_800A43FC", 0x800A43FCu, "", 'v', 32, pp_thunk_func_800A43FC, 'g' };
