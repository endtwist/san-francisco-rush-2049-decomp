/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800B5688
 *   ROM addr : 0x800B5688   size: 196 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/near-miss/func_800B5688/base.c:func_800B5688 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800B5688.c. */
#include "pp_rt.h"

void pp_func_800B5688(void);

/* func_800B5688 @ 0x800B5688: mechanically ported by port.py */
void pp_func_800B5688(void)
{
    {
        u32 var_s0;
        s32 temp_v0;
        u32 new_var;
        if ((((u64)(pp_ld_s8(0x8011AD30u))) != ((((u64)(0)) & 18446744073709551615ull))))
            {
                pp_call_v(0x800B55FCu, "i", "visual_objects_update", 1, pp_ai((u32)(1)));
                (var_s0 = (u32)(0x8011A994u));
                (new_var = (u32)(0x8011AC94u));
                do
                    {
                        (temp_v0 = (s32)(pp_ld_s32((((u32)((((u32)((((u32)(var_s0)))) + (u32)(4) * 1u))))))));
                        if ((temp_v0 != ((-1))))
                            {
                                pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(((s16)(temp_v0)))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                                pp_st_s32((((u32)((((u32)((((u32)(var_s0)))) + (u32)(4) * 1u))))), (-1));
                            }
                        (var_s0 = (u32)(((u32)(var_s0) + (u32)(16) * 4u)));
                    }
                while ((var_s0 != new_var));
                pp_st_s32(0x8011AC94u, 0);
                pp_call_v(0x800B45BCu, "i", "sound_handles_clear", 1, pp_ai((u32)(0)));
                pp_st_s32(0x8011AD68u, 0);
                if ((pp_ld_s32(0x8011AD34u) != 0))
                    {
                        pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(pp_ld_s32(0x8011AD34u))));
                        pp_st_s32(0x8011AD34u, 0);
                    }
                pp_call_v(0x800B557Cu, "", "ambient_sounds_clear", 0);
                pp_st_s8(0x8011AD38u, ((s8)(0)));
                pp_st_s8(0x8011AD30u, ((s8)(0)));
            }
    }
}

PPRet pp_thunk_func_800B5688(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B5688();
    return r;
}
const PPPortInfo pp_info_func_800B5688 = { "func_800B5688", 0x800B5688u, "", 'v', 32, pp_thunk_func_800B5688, 'g' };
