/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008A644
 *   ROM addr : 0x8008A644   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008A644.c (byte-matched; lock src/blob/func_8008A644.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008A644.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008A644(u16 arg0);

/* func_8008A644 @ 0x8008A644: mechanically ported by port.py */
void pp_func_8008A644(u16 arg0)
{
    {
        s32 temp_v1;
        if ((((s32)(((u16)(pp_ld_s16(0x8012E67Au))))) != ((s32)(arg0))))
            {
                (temp_v1 = (s32)(pp_ld_s32(0x80149438u)));
                pp_st_s32(0x80149438u, (temp_v1 + 8));
                if ((((s32)(arg0)) << 16))
                    {
                    }
                pp_st_s32((((u32)(((temp_v1 + 0))))), ((s32)(3992977408u)));
                pp_st_s32((((u32)(((temp_v1 + 4))))), ((s32)(((((((((u32)(arg0)) & ((u32)(65535)))) << 16)) | ((u32)(0)))))));
                pp_st_s16(0x8012E67Au, ((s16)(arg0)));
            }
        pp_call_v(0x800878E0u, "i", "func_800878E0", 1, pp_ai((u32)(16)));
    }
}

PPRet pp_thunk_func_8008A644(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008A644((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008A644 = { "func_8008A644", 0x8008A644u, "i", 'v', 32, pp_thunk_func_8008A644, 'g' };
