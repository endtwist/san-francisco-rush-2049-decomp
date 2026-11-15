/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800F207C
 *   ROM addr : 0x800F207C   size: 1684 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/dot_billboard_context_20261005/group/func_800F207C.c:func_800F207C (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800F207C.c. */
#include "pp_rt.h"

void pp_func_800F207C(s32 player);

/* func_800F207C @ 0x800F207C: mechanically ported by port.py */
void pp_func_800F207C(s32 player)
{
    {
        s32 row;
        s32 place;
        u32 input;
        u32 name;
        (input = (u32)((0x8014A118u + (u32)(player) * 76u)));
        if ((pp_ld_u32((input + 12 /*InputRecord.repeated*/)) & ((u32)(1024))))
            {
                pp_call_v(0x800B5F4Cu, "i", "audio_distance_atten", 1, pp_ai((u32)(pp_ld_u32((input + 12 /*InputRecord.repeated*/)))));
                if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-1)))
                    pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)(52)));
                else
                    if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-2)))
                        pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)(49)));
                    else
                        if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-3)))
                            pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)(46)));
                        else
                            if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) < 3))
                                pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-3))));
                            else
                                if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) < 6))
                                    pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-2))));
                                else
                                    if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) < 9))
                                        pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-1))));
                                    else
                                        ({ u32 _t1 = (0x80144010u + (u32)(player) * 2u); pp_st_s16(_t1, (s16)((s32)pp_ld_s16(_t1) - (s32)(9))); });
            }
        else
            if ((pp_ld_u32((input + 12 /*InputRecord.repeated*/)) & ((u32)(2048))))
                {
                    pp_call_v(0x800B5F4Cu, "i", "audio_distance_atten", 1, pp_ai((u32)(pp_ld_u32((input + 12 /*InputRecord.repeated*/)))));
                    if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-1)))
                        pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)(7)));
                    else
                        if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-2)))
                            pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)(4)));
                        else
                            if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-3)))
                                pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)(1)));
                            else
                                if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) < 45))
                                    ({ u32 _t2 = (0x80144010u + (u32)(player) * 2u); pp_st_s16(_t2, (s16)((s32)pp_ld_s16(_t2) + (s32)(9))); });
                                else
                                    if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) < 48))
                                        pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-3))));
                                    else
                                        if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) < 51))
                                            pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-2))));
                                        else
                                            pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-1))));
                }
            else
                if ((pp_ld_u32((input + 12 /*InputRecord.repeated*/)) & ((u32)(4096))))
                    {
                        pp_call_v(0x800B5F88u, "i", "audio_doppler", 1, pp_ai((u32)(pp_ld_u32((input + 12 /*InputRecord.repeated*/)))));
                        if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-1)))
                            pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-2))));
                        else
                            if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-2)))
                                pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-3))));
                            else
                                if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-3)))
                                    pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-1))));
                                else
                                    if ((pp_rem_s32(((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))), 9) == 0))
                                        ({ u32 _t3 = (0x80144010u + (u32)(player) * 2u); pp_st_s16(_t3, (s16)((s32)pp_ld_s16(_t3) + (s32)(8))); });
                                    else
                                        ({ u32 _t4 = (0x80144010u + (u32)(player) * 2u); s16 _o = pp_ld_s16(_t4); s16 _n = (s16)(_o - 1); pp_st_s16(_t4, _n); _o; });
                    }
                else
                    if ((pp_ld_u32((input + 12 /*InputRecord.repeated*/)) & ((u32)(8192))))
                        {
                            pp_call_v(0x800B5F88u, "i", "audio_doppler", 1, pp_ai((u32)(pp_ld_u32((input + 12 /*InputRecord.repeated*/)))));
                            if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-1)))
                                pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-3))));
                            else
                                if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-2)))
                                    pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-1))));
                                else
                                    if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-3)))
                                        pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-2))));
                                    else
                                        if ((pp_rem_s32(((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))), 9) == 8))
                                            ({ u32 _t5 = (0x80144010u + (u32)(player) * 2u); pp_st_s16(_t5, (s16)((s32)pp_ld_s16(_t5) - (s32)(8))); });
                                        else
                                            ({ u32 _t6 = (0x80144010u + (u32)(player) * 2u); s16 _o = pp_ld_s16(_t6); s16 _n = (s16)(_o + 1); pp_st_s16(_t6, _n); _o; });
                        }
        if ((((pp_ld_u32((input + 4 /*InputRecord.pressed*/)) & ((u32)(3)))) || ((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0))))
            {
                pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai((u32)(pp_ld_u32((input + 4 /*InputRecord.pressed*/)))));
                if ((((pp_ld_u32((input + 4 /*InputRecord.pressed*/)) & ((u32)(1)))) || ((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0))))
                    {
                        pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-1))));
                    }
                if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-2)))
                    {
                        if ((((s32)(pp_ld_s16((0x80144C40u + (u32)(player) * 2u)))) > 0))
                            {
                                ({ u32 _t7 = (0x80144C40u + (u32)(player) * 2u); s16 _o = pp_ld_s16(_t7); s16 _n = (s16)(_o - 1); pp_st_s16(_t7, _n); _o; });
                                pp_st_u8(((0x80143A50u + (u32)(player) * 13u) + (u32)(pp_ld_s16((0x80144C40u + (u32)(player) * 2u))) * 1u), ((u8)(0)));
                            }
                    }
                else
                    if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-1)))
                        {
                            while ((((s32)(pp_ld_u8(((0x80143A50u + (u32)(player) * 13u) + (u32)((((s32)(pp_ld_s16((0x80144C40u + (u32)(player) * 2u)))) - 1)) * 1u)))) == 32))
                                {
                                    ({ u32 _t8 = (0x80144C40u + (u32)(player) * 2u); s16 _o = pp_ld_s16(_t8); s16 _n = (s16)(_o - 1); pp_st_s16(_t8, _n); _o; });
                                    pp_st_u8(((0x80143A50u + (u32)(player) * 13u) + (u32)(pp_ld_s16((0x80144C40u + (u32)(player) * 2u))) * 1u), ((u8)(0)));
                                }
                            (name = (u32)((0x80143A50u + (u32)(player) * 13u)));
                            ((u8)pp_call_i(0x800F084Cu, "i", "func_800F084C", 1, pp_ai((u32)(((s32)(name))))));
                            pp_st_s8((0x80143F18u + (u32)(player) * 1u), ((s8)(0)));
                            pp_st_s32((0x801424F0u + (u32)(player) * 4u), pp_st_s32((0x801148D4u + (u32)(pp_ld_u8((input + 1 /*InputRecord.player_id*/))) * 4u), ((s32)(((s16)pp_call_i(0x800F1D04u, "i", "func_800F1D04", 1, pp_ai((u32)(name))))))));
                            for ((row = (s32)(0)); (row < 3); (row++))
                                {
                                    for ((place = (s32)(0)); (place < 5); (place++))
                                        {
                                            if ((((s32)(pp_ld_s8(((0x80151AC0u + (u32)(row) * 5u) + (u32)(place) * 1u)))) == player))
                                                {
                                                    pp_st_s32((((0x80151690u + (u32)(pp_ld_s16(0x80142528u)) * 60u) + (u32)(row) * 20u) + (u32)(place) * 4u), pp_ld_s32((0x801424F0u + (u32)(player) * 4u)));
                                                }
                                        }
                                }
                        }
                    else
                        if (((((s32)(pp_ld_s16((0x80144C40u + (u32)(player) * 2u)))) < 12) && (((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) != (-3)) || (((s32)(pp_ld_s16((0x80144C40u + (u32)(player) * 2u)))) > 0)))))
                            {
                                if ((((s32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u)))) == (-3)))
                                    {
                                        pp_st_u8(((0x80143A50u + (u32)(player) * 13u) + (u32)(pp_ld_s16((0x80144C40u + (u32)(player) * 2u))) * 1u), ((u8)(32)));
                                    }
                                else
                                    {
                                        pp_st_u8(((0x80143A50u + (u32)(player) * 13u) + (u32)(pp_ld_s16((0x80144C40u + (u32)(player) * 2u))) * 1u), pp_ld_u8((pp_ld_u32(0x80117420u) + (u32)(pp_ld_s16((0x80144010u + (u32)(player) * 2u))) * 1u)));
                                    }
                                ({ u32 _t9 = (0x80144C40u + (u32)(player) * 2u); s16 _o = pp_ld_s16(_t9); s16 _n = (s16)(_o + 1); pp_st_s16(_t9, _n); _o; });
                                pp_st_u8(((0x80143A50u + (u32)(player) * 13u) + (u32)(pp_ld_s16((0x80144C40u + (u32)(player) * 2u))) * 1u), ((u8)(0)));
                                if ((((s32)(pp_ld_s16((0x80144C40u + (u32)(player) * 2u)))) == 12))
                                    pp_st_s16((0x80144010u + (u32)(player) * 2u), ((s16)((-1))));
                            }
            }
        else
            if ((pp_ld_u32((input + 4 /*InputRecord.pressed*/)) & ((u32)(4))))
                {
                    pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai((u32)(pp_ld_u32((input + 4 /*InputRecord.pressed*/)))));
                    if ((((s32)(pp_ld_s16((0x80144C40u + (u32)(player) * 2u)))) > 0))
                        {
                            ({ u32 _t10 = (0x80144C40u + (u32)(player) * 2u); s16 _o = pp_ld_s16(_t10); s16 _n = (s16)(_o - 1); pp_st_s16(_t10, _n); _o; });
                            pp_st_u8(((0x80143A50u + (u32)(player) * 13u) + (u32)(pp_ld_s16((0x80144C40u + (u32)(player) * 2u))) * 1u), ((u8)(0)));
                        }
                }
    }
}

PPRet pp_thunk_func_800F207C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F207C((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F207C = { "func_800F207C", 0x800F207Cu, "i", 'v', 32, pp_thunk_func_800F207C, 'g' };
