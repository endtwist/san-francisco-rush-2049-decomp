/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B2BDC
 *   ROM addr : 0x800B2BDC   size: 216 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B2BDC.c (byte-matched; lock src/blob/func_800B2BDC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B2BDC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B2BDC(void);

/* func_800B2BDC @ 0x800B2BDC: mechanically ported by port.py */
void pp_func_800B2BDC(void)
{
    {
        s32 i;
        pp_st_u32(0x801392C8u, 0x80138880u);
        for ((i = (s32)(0)); (i < 99); (i++))
            {
                pp_st_u32(((0x80138880u + (u32)(i) * 24u) + 0 /*Node.next*/), (0x80138880u + (u32)((i + 1)) * 24u));
                pp_st_s16(((0x80138880u + (u32)(i) * 24u) + 6 /*Node.field6*/), ((s16)((-1))));
            }
        pp_st_u32(((0x80138880u + (u32)(i) * 24u) + 0 /*Node.next*/), ((u32)(0)));
        pp_st_s16(((0x80138880u + (u32)(i) * 24u) + 6 /*Node.field6*/), ((s16)((-1))));
        pp_st_u32(0x801391F0u, ((u32)(0)));
        pp_st_s16(0x8012E66Cu, ((s16)(0)));
    }
}

PPRet pp_thunk_func_800B2BDC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B2BDC();
    return r;
}
const PPPortInfo pp_info_func_800B2BDC = { "func_800B2BDC", 0x800B2BDCu, "", 'v', 32, pp_thunk_func_800B2BDC, 'g' };
