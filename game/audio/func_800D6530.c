/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800D6530
 *   ROM addr : 0x800D6530   size: 352 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/tiny_A150/func_800D6530.c:func_800D6530 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800D6530.c. */
#include "pp_rt.h"

void pp_func_800D6530(void);

/* func_800D6530 @ 0x800D6530: mechanically ported by port.py */
void pp_func_800D6530(void)
{
    {
        u32 record;
        if ((!((pp_ld_s32(0x801174B4u) & 8))))
            {
                for ((record = (u32)(0x8014A118u)); (record < ((u32)(0x8014A118u) + (u32)(((s32)(pp_ld_s16(0x8014A108u)))) * 76u)); ({ u32 _o = record; record += 76u; _o; }))
                    {
                        if (((pp_ld_s32(0x8014A110u) != 2) || (((s32)(pp_ld_u8(((record + 0 /*.fields*/) + (u32)(0) * 1u)))) == 0)))
                            pp_st_s32((record + 68 /*.message*/), ((s32)pp_call_i(0x800D63ECu, "iiii", "func_800D63EC", 4, pp_ai((u32)(0x801141B0u)), pp_ai((u32)(0x801141B0u)), pp_ai((u32)(0x801141A4u)), pp_ai((u32)(0x80114198u)))));
                        else
                            pp_st_s32((record + 68 /*.message*/), (-1));
                    }
                pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af((((f32)(pp_ld_s8(0x80146115u))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x801241ACu)), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)(1)))));
            }
    }
}

PPRet pp_thunk_func_800D6530(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D6530();
    return r;
}
const PPPortInfo pp_info_func_800D6530 = { "func_800D6530", 0x800D6530u, "", 'v', 32, pp_thunk_func_800D6530, 'g' };
