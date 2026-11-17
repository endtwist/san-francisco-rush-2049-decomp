/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; game/tests/oracle_ui/STATUS.md)
 *   function : records_screen
 *   ROM addr : 0x800D58CC   size: 312 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/near-miss/records_screen/base.c : records_screen (attempt, slice)
 *   oracle   : PASS 34/34 differentials on game/tests/oracle_ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in game/save/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_records_screen(void);

/* records_screen @ 0x800D58CC: mechanically ported by port.py */
void pp_records_screen(void)
{
    {
        u32 var_s0;
        s16 temp_v0;
        u32 var_s3;
        s32 var_s2;
        if (pp_ld_s32(0x80154198u) != 0)
            {
                pp_call_v(0x800B45BCu, "i", "sound_handles_clear", 1, pp_ai(1));
                pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)pp_ld_s32(0x80154198u)));
                pp_st_s32(0x80154198u, 0);
                var_s2 = 0;
                if ((s16)pp_ld_u16(0x80151AD0u) > 0)
                    {
                        var_s0 = 0x801541A8u;
                        var_s3 = 0x80154350u;
                        do
                            {
                                temp_v0 = pp_ld_s16(var_s0);
                                pp_st_s32(var_s3, 0);
                                if (temp_v0 != -1)
                                    {
                                        pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)temp_v0), pp_ai(0), pp_ai(0));
                                        pp_st_s16(var_s0, -1);
                                    }
                                if (pp_ld_s16(0x801541DCu) != -1)
                                    {
                                        temp_v0 = pp_ld_s16(0x801541DCu);
                                        pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)temp_v0), pp_ai(0), pp_ai(0));
                                        pp_st_s16(0x801541DCu, -1);
                                    }
                                var_s2 = var_s2 + 1;
                                var_s3 = var_s3 + 1 * 4u;
                            }
                        while (var_s2 < (s16)pp_ld_u16(0x80151AD0u));
                    }
                pp_st_s32(0x80154360u, 0);
            }
        var_s0 = 0x801541DCu + 52 * 2u;
        if (pp_ld_s32(0x801541A0u) != 0)
            {
                pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)pp_ld_s32(0x801541A0u)));
                pp_st_s32(0x801541A0u, 0);
            }
        if (pp_ld_s32(0x8014A110u) == 6 || pp_ld_s32(0x8014A110u) == 4)
            {
                (s32)pp_call_i(0x8039244Cu, "", "func_8039244c", 0);
            }
    }
}

PPRet pp_thunk_records_screen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_records_screen();
    return r;
}
const PPPortInfo pp_info_records_screen = { "records_screen", 0x800D58CCu, "", 'v', 32, pp_thunk_records_screen, 'g' };
