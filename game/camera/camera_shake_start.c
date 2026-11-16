/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_shake_start
 *   ROM addr : 0x800BDAA8   size: 744 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_shake_start.c (byte-matched; lock src/blob/camera_shake_start.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_shake_start.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_shake_start(void);

/* camera_shake_start @ 0x800BDAA8: mechanically ported by port.py */
void pp_camera_shake_start(void)
{
    PP_FRAME(_fp, 8);
    {
        u32 row;
        u32 sequence;
        u32 resource;
        s32 i;
        s32 unused1;
        s32 unused2;
        if ((((pp_ld_u32(0x801174B4u) & ((u32)(8)))) && (!pp_ld_s8(0x80156994u))))
            return;
        (row = (u32)(pp_ld_u32((0x8011A840u + (u32)(pp_ld_s8(0x8014978Cu)) * 4u))));
        if ((!row))
            goto second;
        while (pp_ld_u32((row + 0 /*Row20.name*/)))
            {
                pp_st_f32((row + 12 /*Row20.time*/), 0x1.1111000000000p-5f);
                if ((((s32)(pp_ld_s8((row + 9 /*Row20.kind*/)))) >= 9))
                    pp_st_u32((row + 16 /*Row20.data*/), pp_ld_u32((pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)(pp_ld_u32((row + 0 /*Row20.name*/)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(1))) + 24 /*Resource32.data*/)));
                else
                    {
                        (resource = (u32)(pp_call_i(0x800B0F68u, "iiiii", "sound_bank_load", 5, pp_ai((u32)(pp_ld_u32((row + 0 /*Row20.name*/)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(1)))));
                        if (resource)
                            pp_st_u32((row + 16 /*Row20.data*/), pp_ld_u32((resource + 20 /*Resource32.bank*/)));
                    }
                ({ u32 _o = row; row += 20u; _o; });
            }
second:
        if (pp_ld_s8(0x80114650u))
            return;
        (sequence = (u32)(pp_ld_u32((0x8011A31Cu + (u32)(pp_ld_s8(0x8014978Cu)) * 4u))));
        if ((!sequence))
            return;
        while (pp_ld_s16((sequence + 0 /*Sequence20.count*/)))
            {
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16((sequence + 0 /*Sequence20.count*/))))); (i++))
                    {
                        if ((((s32)(pp_ld_s8(0x80156994u))) || (((s32)(pp_ld_s8(0x8014978Cu))) >= 6)))
                            {
                                pp_st_u32(((pp_ld_u32((sequence + 16 /*Sequence20.items*/)) + (u32)(i) * 12u) + 4 /*Item12.resource*/), pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)(pp_ld_u32(((pp_ld_u32((sequence + 16 /*Sequence20.items*/)) + (u32)(i) * 12u) + 0 /*Item12.name*/)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(1))));
                            }
                        else
                            if (((((!pp_ld_s8(0x80156994u)) && (((s32)(pp_ld_s8(0x8014978Cu))) >= 0)) && (((s32)(pp_ld_s8(0x8014978Cu))) < 6)) && (pp_ld_u32((sequence + 16 /*Sequence20.items*/)) != 0x8011905Cu)))
                                {
                                    pp_st_u32(((pp_ld_u32((sequence + 16 /*Sequence20.items*/)) + (u32)(i) * 12u) + 4 /*Item12.resource*/), pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)(pp_ld_u32(((pp_ld_u32((sequence + 16 /*Sequence20.items*/)) + (u32)(i) * 12u) + 0 /*Item12.name*/)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(1))));
                                }
                            else
                                continue;
                        (resource = (u32)(pp_ld_u32(((pp_ld_u32((sequence + 16 /*Sequence20.items*/)) + (u32)(i) * 12u) + 4 /*Item12.resource*/))));
                        if ((pp_ld_u32((resource + 28 /*Resource32.flags*/)) & ((u32)(134217728))))
                            pp_st_u32(((pp_ld_u32((sequence + 16 /*Sequence20.items*/)) + (u32)(i) * 12u) + 8 /*Item12.output*/), pp_ld_u32((resource + 24 /*Resource32.data*/)));
                        else
                            pp_st_u32(((pp_ld_u32((sequence + 16 /*Sequence20.items*/)) + (u32)(i) * 12u) + 8 /*Item12.output*/), pp_call_i(0x800BDA24u, "i", "func_800BDA24", 1, pp_ai((u32)(pp_ld_u32((resource + 24 /*Resource32.data*/))))));
                        pp_st_f32((sequence + 8 /*Sequence20.time*/), pp_ld_f32((sequence + 12 /*Sequence20.default_time*/)));
                        pp_st_s16((sequence + 6 /*Sequence20.current*/), pp_ld_s16((sequence + 2 /*Sequence20.maximum*/)));
                    }
                ({ u32 _o = sequence; sequence += 20u; _o; });
            }
    }
}

PPRet pp_thunk_camera_shake_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_shake_start();
    return r;
}
const PPPortInfo pp_info_camera_shake_start = { "camera_shake_start", 0x800BDAA8u, "", 'v', 32, pp_thunk_camera_shake_start, 'g' };
