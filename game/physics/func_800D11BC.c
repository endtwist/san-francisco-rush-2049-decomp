/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800D11BC
 *   ROM addr : 0x800D11BC   size: 140 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/near-miss/func_800D11BC/base.c:func_800D11BC (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800D11BC.c. */
#include "pp_rt.h"

void pp_func_800D11BC(u32 arg0);

/* func_800D11BC @ 0x800D11BC: mechanically ported by port.py */
void pp_func_800D11BC(u32 arg0)
{
    {
        pp_call_v(0x800D1004u, "i", "func_800D1004", 1, pp_ai((u32)(arg0)));
        {
            f32 z = (f32)(0x0.0p+0f);
            pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((1824)) * 1u)))), z);
            pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((1828)) * 1u)))), z);
            pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((1832)) * 1u)))), z);
            pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((1836)) * 1u)))), 0x1.0000000000000p+0f);
            pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((1840)) * 1u)))), ((s8)(1)));
        }
        pp_call_v(0x800CF06Cu, "i", "func_800CF06C", 1, pp_ai((u32)(arg0)));
        pp_call_v(0x800D0424u, "i", "func_800D0424", 1, pp_ai((u32)(arg0)));
        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((2000)) * 1u)))), ((s16)(pp_f2i_s32((((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((1032)) * 1u))))) * pp_ld_f32(0x8012416Cu)) * pp_ld_f32(0x80124170u)))))));
    }
}

PPRet pp_thunk_func_800D11BC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D11BC((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D11BC = { "func_800D11BC", 0x800D11BCu, "i", 'v', 32, pp_thunk_func_800D11BC, 'g' };
