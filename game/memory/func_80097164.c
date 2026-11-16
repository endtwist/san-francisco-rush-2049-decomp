/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_80097164
 *   ROM addr : 0x80097164   size: 344 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/src/blob/groups/audio_frame_sync/group.c:func_80097164 (draft_c candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_80097164.c. */
#include "pp_rt.h"

void pp_func_80097164(s32 ipa_fp);

/* func_80097164 @ 0x80097164: mechanically ported by port.py */
void pp_func_80097164(s32 ipa_fp)
{
    PP_FRAME(_fp, 8);
    {
        u32 var_s0;
        u32 var_s0_2;
        u32 var_s0_3;
        s32 temp_a3;
        s32 temp_s2;
        s32 temp_s3;
        s32 temp_v1;
        u8 temp_v0;
        u32 temp_s1;
        (temp_s1 = (u32)(((u32)(((u32)((((u32)(((ipa_fp * 20))) * 1u + (u32)(((u32)(0x80156D38u)))))))))));
        (temp_v0 = (u8)(pp_ld_u8(((u32)((((u32)(((u32)(temp_s1))) + (u32)((6)) * 1u)))))));
        (temp_a3 = (s32)((((s32)(temp_v0)) * 4)));
        (temp_v1 = (s32)(pp_ld_s32(((0x80123564u) + (u32)(temp_v0) * 4u))));
        if ((temp_v1 == 0))
            {
                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(temp_s1))) + (u32)((5)) * 1u))))))) != 0))
                    {
                        (var_s0 = (u32)(((u32)(pp_ld_s32(pp_ld_u32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((12)) * 1u))))))))));
                    }
                else
                    {
                        (var_s0 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((12)) * 1u)))))));
                    }
                (temp_s2 = (s32)(pp_ld_s32((0x8002E580u + (u32)(temp_v0) * 4u))));
                (temp_s3 = (s32)(pp_ld_s32(((0x8011B5BCu) + (u32)(temp_v0) * 4u))));
                ((s32)pp_call_i(0x80008460u, "iii", "osInvalICache_full", 3, pp_ai((u32)(var_s0)), pp_ai((u32)(temp_s2)), pp_ai((u32)(temp_a3))));
                pp_call_v(0x800084E0u, "ii", "osInvalDCache", 2, pp_ai((u32)(((u32)(var_s0)))), pp_ai((u32)(temp_s2)));
                ((s32)pp_call_i(0x80008630u, "iiiiiii", "__osPiRawStartDma", 7, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(((u32)(temp_s3)))), pp_ai((u32)(((u32)(var_s0)))), pp_ai((u32)(((u32)(temp_s2)))), pp_ai((u32)(((u32)(0x80035410u))))));
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80035410u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
            }
        else
            if ((temp_v1 == 1))
                {
                    if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(temp_s1))) + (u32)((5)) * 1u))))))) != 0))
                        {
                            (var_s0_2 = (u32)(((u32)(pp_ld_s32(pp_ld_u32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((12)) * 1u))))))))));
                        }
                    else
                        {
                            (var_s0_2 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((12)) * 1u)))))));
                        }
                    ((s32)pp_call_i(0x80002660u, "iii", "lzss_decompress", 3, pp_ai((u32)(pp_ld_s32(((0x8011B5BCu) + (u32)(temp_v0) * 4u)))), pp_ai((u32)(var_s0_2)), pp_ai((u32)(temp_a3))));
                }
            else
                {
                    if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(temp_s1))) + (u32)((5)) * 1u))))))) != 0))
                        {
                            (var_s0_3 = (u32)(((u32)(pp_ld_s32(pp_ld_u32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((12)) * 1u))))))))));
                        }
                    else
                        {
                            (var_s0_3 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((12)) * 1u)))))));
                        }
                    ((s32)pp_call_i(0x800026C0u, "iiii", "inflate_decompress", 4, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)((((((u32)(temp_a3)) + 2148663296u)))))) + (u32)(((-19012))) * 1u))))))), pp_ai((u32)(var_s0_3)), pp_ai((u32)(1)), pp_ai((u32)(temp_a3))));
                }
        pp_st_s8(((u32)((((u32)(((u32)(temp_s1))) + (u32)((0)) * 1u)))), ((s8)(1)));
        pp_call_v(0x80096CA8u, "ii", "func_80096CA8", 2, pp_ai((u32)(ipa_fp)), pp_ai((u32)(1)));
    }
}

PPRet pp_thunk_func_80097164(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80097164((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80097164 = { "func_80097164", 0x80097164u, "i", 'v', 32, pp_thunk_func_80097164, 'g' };
