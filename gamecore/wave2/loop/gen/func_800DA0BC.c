/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800DA0BC
 *   ROM addr : 0x800DA0BC   size: 184 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/near-miss/func_800DA0BC/base.c:func_800DA0BC (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800DA0BC.c. */
#include "pp_rt.h"

void pp_func_800DA0BC(void);

/* func_800DA0BC @ 0x800DA0BC: mechanically ported by port.py */
void pp_func_800DA0BC(void)
{
    {
        u32 new_var;
        u8 new_var2;
        u32 var_s0;
        s32 temp_v0;
        if ((!((pp_ld_s32(0x801174B4u) & 2080636926))))
            {
                pp_call_v(0x800B45BCu, "i", "sound_handles_clear", 1, pp_ai((u32)(0)));
                pp_st_s32(0x80116DA4u, 0);
            }
        do
            {
                if ((pp_ld_s32(0x80116D98u) != 0))
                    {
                        pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(pp_ld_s32(0x80116D98u))));
                        pp_st_s32(0x80116D98u, 0);
                    }
                (new_var2 = (u8)(((u8)(0))));
                pp_call_v(0x800B557Cu, "", "ambient_sounds_clear", 0);
                (var_s0 = (u32)(0x8011650Cu));
                do
                    {
                        (temp_v0 = (s32)(pp_ld_s32((((u32)((((u32)((((u32)(var_s0)))) + (u32)(4) * 1u))))))));
                        (new_var = (u32)(((u32)((((u32)((((u32)(var_s0)))) + (u32)(4) * 1u))))));
                        if ((temp_v0 != ((-1))))
                            {
                                pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(((s16)(temp_v0)))), pp_ai((u32)(((s32)(new_var2)))), pp_ai((u32)(((s32)(new_var2)))));
                                pp_st_s32(new_var, (-1));
                            }
                        (var_s0 = (u32)(((u32)(var_s0) + (u32)(16) * 4u)));
                    }
                while ((var_s0 != (0x80116D0Cu)));
            }
        while ((0 != 0));
        pp_st_s32(0x80116D0Cu, ((s32)(new_var2)));
        pp_st_s8(0x80116D94u, ((s8)(new_var2)));
    }
}

PPRet pp_thunk_func_800DA0BC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DA0BC();
    return r;
}
const PPPortInfo pp_info_func_800DA0BC = { "func_800DA0BC", 0x800DA0BCu, "", 'v', 32, pp_thunk_func_800DA0BC, 'g' };
