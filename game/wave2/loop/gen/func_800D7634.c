/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800D7634
 *   ROM addr : 0x800D7634   size: 1804 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/src/blob/groups/credits_scroll_grp/gr3_e.c:func_800D7634 (draft_c candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800D7634.c. */
#include "pp_rt.h"

void pp_func_800D7634(void);

/* func_800D7634 @ 0x800D7634: mechanically ported by port.py */
void pp_func_800D7634(void)
{
    {
        s32 spF4;
        f32 spF0;
        f32 spEC;
        s32 spE8;
        s32 spE4;
        s32 spD4;
        s32 sp74;
        u32 var_a1;
        s32 temp_t8;
        s32 temp_v0;
        s32 temp_v0_2;
        s32 var_a0;
        s32 var_a0_2;
        s32 var_a2;
        s32 var_a3;
        s32 var_v1;
        u32 temp_v1_2;
        u32 temp_v1;
        if ((pp_ld_s32(0x801174B4u) & 2080636926))
            {
                (var_a1 = (u32)(0x8015695Cu));
                (var_a0 = (s32)(pp_ld_s32(0x8015694Cu)));
                (spEC = (f32)(pp_ld_f32((0x80156958u + 0 /*.unk0*/))));
                (spF0 = (f32)(pp_ld_f32(0x8015695Cu)));
            }
        else
            {
                (var_a1 = (u32)((0x80156958u + 0 /*.unk0*/)));
                (temp_v1 = (u32)(((u32)(((u32)((((u32)(((u32)((0x80156958u + 0 /*.unk0*/)))) + (u32)(((pp_ld_s32(0x8015698Cu) * 8))) * 1u))))))));
                (var_a0 = (s32)(pp_ld_s32((0x80156998u + (u32)(pp_ld_s32(0x8015698Cu)) * 4u))));
                (spEC = (f32)(pp_ld_f32(((u32)((((u32)(((u32)(temp_v1))) + (u32)((0)) * 1u)))))));
                (spF0 = (f32)(pp_ld_f32(((u32)((((u32)(((u32)(temp_v1))) + (u32)((4)) * 1u)))))));
            }
        if ((((s32)(pp_ld_s8(0x8011062Cu))) == 0))
            {
                (spF4 = (s32)(var_a0));
                ((s32)pp_call_i(0x800D71D0u, "ii", "drone_pathfind_main", 2, pp_ai((u32)(var_a0)), pp_ai((u32)(((u32)(var_a1))))));
            }
        if ((var_a0 & 5))
            {
                ((s32)pp_call_i(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai((u32)(var_a0))));
                pp_st_s32(0x8011063Cu, 2);
            }
        else
            if ((var_a0 & 2))
                {
                    if (((((pp_ld_s32(0x80110638u) != 0)) && ((pp_ld_s32(0x80110638u) != 1))) && ((pp_ld_s32(0x80110638u) == 2))))
                        {
                            ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                            (temp_v0 = (s32)(((s32)pp_call_i(0x80091B00u, "", "func_80091B00", 0))));
                            (spD4 = (s32)(temp_v0));
                            pp_st_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((2)) * 1u)))), ((s8)(1)));
                            ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                            ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801427A8u)))), pp_ai((u32)(((u32)(spD4)))), pp_ai((u32)(0))));
                            pp_call_v(0x800C9210u, "iiff", "speed_set", 4, pp_ai((u32)(1)), pp_ai((u32)(0)), pp_af((((f32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x801241D4u)));
                            if ((pp_ld_s32(0x80110640u) < 12))
                                {
                                    pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(pp_ld_s32(0x80110640u))), pp_ai((u32)(1)));
                                }
                            else
                                if ((pp_ld_s32(0x80110640u) == 12))
                                    {
                                        if ((pp_ld_s32(0x801174B4u) & 2080636926))
                                            {
                                                pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(6)), pp_ai((u32)(1)));
                                            }
                                        else
                                            {
                                                ((s32)pp_call_i(0x800D6160u, "ii", "func_800D6160", 2, pp_ai((u32)(6)), pp_ai((u32)(0))));
                                            }
                                    }
                        }
                }
            else
                if ((var_a0 & 3072))
                    {
                        (var_a2 = (s32)(1));
                        if ((var_a0 & 1024))
                            {
                                (var_a2 = (s32)((-1)));
                            }
                        (spE8 = (s32)(var_a2));
                        ((s32)pp_call_i(0x800B5F4Cu, "i", "audio_distance_atten", 1, pp_ai((u32)(var_a0))));
                        (var_v1 = (s32)(pp_ld_s32(0x80110638u)));
                        do
                            {
                                (temp_t8 = (s32)((var_v1 + var_a2)));
                                pp_st_s32(0x80110638u, temp_t8);
                                (var_v1 = (s32)(temp_t8));
                                if ((temp_t8 >= 4))
                                    {
                                        pp_st_s32(0x80110638u, 0);
                                        (var_v1 = (s32)(0));
                                    }
                                else
                                    if ((var_v1 < 0))
                                        {
                                            pp_st_s32(0x80110638u, 3);
                                            (var_v1 = (s32)(3));
                                        }
                            }
                        while ((1 == 0));
                        if ((((var_v1 == 1)) || ((var_v1 == 2))))
                            {
                                pp_call_v(0x800C9210u, "iiff", "speed_set", 4, pp_ai((u32)(1)), pp_ai((u32)(0)), pp_af((((f32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x801241D8u)));
                                if ((pp_ld_s32(0x80110640u) < 12))
                                    {
                                        pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(pp_ld_s32(0x80110640u))), pp_ai((u32)(1)));
                                    }
                                else
                                    if ((pp_ld_s32(0x80110640u) == 12))
                                        {
                                            if ((pp_ld_s32(0x801174B4u) & 2080636926))
                                                {
                                                    pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(6)), pp_ai((u32)(1)));
                                                }
                                            else
                                                {
                                                    ((s32)pp_call_i(0x800D6160u, "ii", "func_800D6160", 2, pp_ai((u32)(6)), pp_ai((u32)(0))));
                                                }
                                        }
                            }
                    }
                else
                    if ((var_a0 & 12288))
                        {
                            (var_a3 = (s32)(1));
                            if ((var_a0 & 4096))
                                {
                                    (var_a3 = (s32)((-1)));
                                }
                            (spE4 = (s32)(var_a3));
                            ((s32)pp_call_i(0x800B5F88u, "i", "audio_doppler", 1, pp_ai((u32)(var_a0))));
                            switch (pp_ld_s32(0x80110638u))
                                {
                                    case 0:
                                        pp_st_u8(((0x80146108u + 0 /*.pad00*/) + (u32)(0) * 1u), ((u8)((((s32)(((s8)(pp_ld_u8(((0x80146108u + 0 /*.pad00*/) + (u32)(0) * 1u)))))) + var_a3))));
                                    if ((((s32)(((s8)(pp_ld_u8(((0x80146108u + 0 /*.pad00*/) + (u32)(0) * 1u)))))) >= 11))
                                        {
                                            pp_st_u8(((0x80146108u + 0 /*.pad00*/) + (u32)(0) * 1u), ((u8)(0)));
                                        }
                                    else
                                        if ((((s32)(((s8)(pp_ld_u8(((0x80146108u + 0 /*.pad00*/) + (u32)(0) * 1u)))))) < 0))
                                            {
                                                pp_st_u8(((0x80146108u + 0 /*.pad00*/) + (u32)(0) * 1u), ((u8)(10)));
                                            }
                                    pp_call_v(0x800C9210u, "iiff", "speed_set", 4, pp_ai((u32)(0)), pp_ai((u32)(1)), pp_af((((f32)(((s8)(pp_ld_u8(((0x80146108u + 0 /*.pad00*/) + (u32)(0) * 1u)))))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x801241DCu)));
                                    break;
                                    case 1:
                                        pp_st_u8((0x80146108u + 12 /*.unk0C*/), ((u8)((((s32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) + var_a3))));
                                    if ((((s32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) >= 11))
                                        {
                                            pp_st_u8((0x80146108u + 12 /*.unk0C*/), ((u8)(0)));
                                        }
                                    else
                                        if ((((s32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) < 0))
                                            {
                                                pp_st_u8((0x80146108u + 12 /*.unk0C*/), ((u8)(10)));
                                            }
                                    pp_call_v(0x800C9210u, "iiff", "speed_set", 4, pp_ai((u32)(1)), pp_ai((u32)(0)), pp_af((((f32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x801241E0u)));
                                    break;
                                    case 2:
                                        (spE4 = (s32)(var_a3));
                                    ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                                    (temp_v0_2 = (s32)(((s32)pp_call_i(0x80091B00u, "", "func_80091B00", 0))));
                                    (sp74 = (s32)(temp_v0_2));
                                    pp_st_s8(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((2)) * 1u)))), ((s8)(1)));
                                    (spE4 = (s32)(var_a3));
                                    ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                                    ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801427A8u)))), pp_ai((u32)(((u32)(sp74)))), pp_ai((u32)(0))));
                                    (var_a0_2 = (s32)((pp_ld_s32(0x80110640u) + var_a3)));
                                    pp_st_s32(0x80110640u, var_a0_2);
                                    if ((var_a0_2 >= 14))
                                        {
                                            pp_st_s32(0x80110640u, 0);
                                            (var_a0_2 = (s32)(0));
                                        }
                                    else
                                        if ((var_a0_2 < 0))
                                            {
                                                (var_a0_2 = (s32)(13));
                                                pp_st_s32(0x80110640u, 13);
                                            }
                                    pp_st_s32(0x80110644u, var_a0_2);
                                    pp_st_u8((0x80146108u + 14 /*.unk0E*/), ((u8)(var_a0_2)));
                                    pp_call_v(0x800C9210u, "iiff", "speed_set", 4, pp_ai((u32)(1)), pp_ai((u32)(0)), pp_af((((f32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x801241E4u)));
                                    if ((pp_ld_s32(0x80110640u) < 12))
                                        {
                                            pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(pp_ld_s32(0x80110640u))), pp_ai((u32)(1)));
                                        }
                                    else
                                        if ((pp_ld_s32(0x80110640u) == 12))
                                            {
                                                if ((pp_ld_s32(0x801174B4u) & 2080636926))
                                                    {
                                                        pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(6)), pp_ai((u32)(1)));
                                                    }
                                                else
                                                    {
                                                        ((s32)pp_call_i(0x800D6160u, "ii", "func_800D6160", 2, pp_ai((u32)(6)), pp_ai((u32)(0))));
                                                    }
                                            }
                                    break;
                                    case 3:
                                        pp_st_s8(((u32)((((u32)(((u32)((((0x8014000Du) + (u32)(24840) * 1u))))) + (u32)((15)) * 1u)))), ((s8)(((((s32)(pp_ld_s8(((u32)((((u32)(((u32)((((0x8014000Du) + (u32)(24840) * 1u))))) + (u32)((15)) * 1u))))))) == 0)))));
                                    ((s32)pp_call_i(0x800D6E00u, "ii", "func_800D6E00", 2, pp_ai((u32)(((s32)(pp_ld_s8(((u32)((((u32)(((u32)((((0x8014000Du) + (u32)(24840) * 1u))))) + (u32)((15)) * 1u))))))))), pp_ai((u32)(3))));
                                    break;
                                }
                        }
        ((s32)pp_call_i(0x800D6914u, "", "func_800D6914", 0));
        if ((pp_ld_s32(0x801174B4u) & 8126464))
            {
                (temp_v1_2 = (u32)(((u32)(((u32)(((pp_ld_s32(0x8015698Cu) * 16))) * 1u + (u32)(0x80156CF0u))))));
                if ((((((s32)(pp_ld_s8(temp_v1_2))) == 0)) != ((s32)(pp_ld_s8(0x8011064Cu)))))
                    {
                        pp_st_s8(0x8011064Cu, ((s8)((((s32)(pp_ld_s8(temp_v1_2))) == 0))));
                        ((s32)pp_call_i(0x800D67C0u, "", "credits_scroll", 0));
                    }
            }
        if ((((s32)(((s8)(pp_ld_u8(0x80157244u))))) != 0))
            {
                ((s32)pp_call_i(0x800D6698u, "", "credits_screen", 0));
                if ((pp_ld_s32(0x801174B4u) & 2080636926))
                    {
                        pp_st_s32(0x801174B8u, 4);
                        return;
                    }
                ((s32)pp_call_i(0x800B4FB0u, "i", "func_800B4FB0", 1, pp_ai((u32)(1))));
                return;
            }
        if ((pp_ld_s32(0x8011063Cu) != 0))
            {
                ((s32)pp_call_i(0x800D6698u, "", "credits_screen", 0));
                if ((pp_ld_s32(0x801174B4u) & 2080636926))
                    {
                        pp_st_s32(0x801174B8u, 16);
                        return;
                    }
                ((s32)pp_call_i(0x800B4FB0u, "i", "func_800B4FB0", 1, pp_ai((u32)(1))));
            }
    }
}

PPRet pp_thunk_func_800D7634(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D7634();
    return r;
}
const PPPortInfo pp_info_func_800D7634 = { "func_800D7634", 0x800D7634u, "", 'v', 32, pp_thunk_func_800D7634, 'g' };
