/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : save_load_data
 *   ROM addr : 0x800AF690   size: 436 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/save_load_data.c (byte-matched; lock src/blob/save_load_data.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/save_load_data.c (see docs/058). */
#include "pp_rt.h"

void pp_save_load_data(s16 arg0);

/* save_load_data @ 0x800AF690: mechanically ported by port.py */
void pp_save_load_data(s16 arg0)
{
    {
        u32 temp_s1;
        u32 temp_s2;
        (temp_s2 = (u32)(((u32)(((u32)((((u32)(((((s32)(arg0)) << 6))) * 1u + (u32)((((u32)((0x80139320u)))))))))))));
        (temp_s1 = (u32)((0x80152818u + (u32)(arg0) * 952u)));
        pp_st_s32((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(628) * 1u))))), ((s32)(0x80093B20u)));
        pp_st_s16((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(614) * 1u))))), ((s16)(pp_ld_s32((((u32)((((u32)((((u32)(temp_s2)))) + (u32)(0) * 1u)))))))));
        pp_st_s16((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(616) * 1u))))), arg0);
        ((s32)pp_call_i(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)(((s32)(pp_ld_s16((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(614) * 1u)))))))))), pp_ai((u32)(0)), pp_ai((u32)(15))));
        if ((((s32)(pp_ld_u8((((u32)((0x8014A258u)) + (u32)(((((s32)(arg0)) * 2056))) * 1u))))) == 2))
            {
                pp_st_s32((((u32)((((u32)((((u32)(temp_s2)))) + (u32)(8) * 1u))))), ((s32)pp_call_i(0x800AF5E0u, "iiiiiii", "save_slot_valid", 7, pp_ai((u32)(((s32)(pp_ld_u16(0x8014296Cu))))), pp_ai((u32)(15)), pp_ai((u32)((-1))), pp_ai((u32)(270336)), pp_ai((u32)(((s32)(arg0)))), pp_ai((u32)((-1))), pp_ai((u32)(1)))));
                pp_st_f32((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(888) * 1u))))), 0x1.0000000000000p-2f);
                pp_st_s32((((u32)((((u32)((((u32)(temp_s2)))) + (u32)(12) * 1u))))), ((s32)pp_call_i(0x800AF5E0u, "iiiiiii", "save_slot_valid", 7, pp_ai((u32)(((s32)(pp_ld_u16(0x8014296Eu))))), pp_ai((u32)(15)), pp_ai((u32)((-1))), pp_ai((u32)(270336)), pp_ai((u32)(((s32)(arg0)))), pp_ai((u32)((-1))), pp_ai((u32)(1)))));
                pp_st_f32((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(892) * 1u))))), 0x1.0000000000000p-1f);
                pp_st_s32((((u32)((((u32)((((u32)(temp_s2)))) + (u32)(4) * 1u))))), ((s32)pp_call_i(0x800AF5E0u, "iiiiiii", "save_slot_valid", 7, pp_ai((u32)(((s32)(pp_ld_u16(0x8014296Au))))), pp_ai((u32)(15)), pp_ai((u32)((-1))), pp_ai((u32)(270336)), pp_ai((u32)(((s32)(arg0)))), pp_ai((u32)((-1))), pp_ai((u32)(1)))));
                pp_st_f32((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(884) * 1u))))), 0x1.0000000000000p-2f);
            }
        if ((((((pp_ld_s32(0x8014A110u) == 6)) || ((pp_ld_s32(0x8014A110u) == 4)))) && ((((s32)(pp_ld_s16(0x8014A108u))) >= 3))))
            {
                ((s32)pp_call_i(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32((((u32)((((u32)((((u32)(temp_s2)))) + (u32)(20) * 1u)))))))), pp_ai((u32)(1)), pp_ai((u32)(15))));
            }
    }
}

PPRet pp_thunk_save_load_data(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_save_load_data((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_save_load_data = { "save_load_data", 0x800AF690u, "i", 'v', 32, pp_thunk_save_load_data, 'g' };
