/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008A38C
 *   ROM addr : 0x8008A38C   size: 88 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/func_8008A38C.c (byte-matched; lock src/blob/func_8008A38C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008A38C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008A38C(u16 arg0);

/* func_8008A38C @ 0x8008A38C: mechanically ported by port.py */
void pp_func_8008A38C(u16 arg0)
{
    {
        if ((((s32)(pp_ld_u8((0x8011EACCu + 3 /*.d*/)))) != ((s32)(arg0))))
            {
                pp_st_u8((0x8011EACCu + 3 /*.d*/), ((u8)(arg0)));
                pp_st_s32(0x8012E6D0u, 0);
            }
        pp_call_v(0x8008A148u, "iiii", "func_8008A148", 4, pp_ai((u32)(((u32)(0x8011EACCu)))), pp_ai((u32)(4)), pp_ai((u32)(1)), pp_ai((u32)(0)));
        pp_call_v(0x800878E0u, "i", "func_800878E0", 1, pp_ai((u32)(32)));
    }
}

PPRet pp_thunk_func_8008A38C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008A38C((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008A38C = { "func_8008A38C", 0x8008A38Cu, "i", 'v', 32, pp_thunk_func_8008A38C, 'g' };
