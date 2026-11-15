/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80106D94
 *   ROM addr : 0x80106D94   size: 1604 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80106D94.c (byte-matched; lock src/blob/func_80106D94.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80106D94.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_80106D94(u32 blt);

/* func_80106D94 @ 0x80106D94: mechanically ported by port.py */
s32 pp_func_80106D94(u32 blt)
{
    {
        s32 slot;
        s32 digit;
        s32 unused0;
        s32 itenths;
        s32 hide;
        s32 unused1;
        s32 unused2;
        f32 dist;
        f32 frac;
        f32 tenths;
        (slot = (s32)(((s32)((((pp_ld_u32((blt + 44 /*Blit.AnimID*/)) & ((u32)(240)))) >> 4)))));
        (digit = (s32)(((s32)((pp_ld_u32((blt + 44 /*Blit.AnimID*/)) & ((u32)(15)))))));
        (frac = (f32)(0x0.0p+0f));
        (dist = (f32)(pp_ld_f32(((0x80152818u + (u32)(slot) * 952u) + 264 /*.distance*/))));
        if (pp_ld_s8(0x80146111u))
            {
                (dist = (f32)((dist / 0x1.3333340000000p-1f)));
            }
        if (((!((slot < ((s32)(pp_ld_s16(0x80151AD0u)))))) || (pp_ld_s32(0x8014A110u) == 5)))
            {
                pp_st_s32((blt + 40 /*Blit.AnimDTA*/), 0);
                if ((((s32)(pp_ld_s8((blt + 26 /*Blit.Hide*/)))) != 1))
                    {
                        pp_st_s8((blt + 26 /*Blit.Hide*/), ((s8)(1)));
                        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
                    }
                return 1;
            }
        (hide = (s32)(((((s32)(pp_ld_s8(0x8015F734u))) == 0) || (((s32)(pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16(((0x8014A250u + (u32)(slot) * 2056u) + 1990 /*.unk7C6*/))) * 952u) + 239 /*.unkEF*/)))) == 1))));
        if ((hide != ((s32)(pp_ld_s8((blt + 26 /*Blit.Hide*/))))))
            {
                pp_st_s8((blt + 26 /*Blit.Hide*/), ((s8)(hide)));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
            }
        (hide = (s32)(((s32)(pp_ld_s8((blt + 26 /*Blit.Hide*/))))));
        if (hide)
            {
                return 1;
            }
        (tenths = (f32)((dist / 0x1.0800000000000p+9f)));
        (itenths = (s32)(pp_f2i_s32(tenths)));
        if ((pp_rem_s32(itenths, 10) == 9))
            {
                (frac = (f32)((tenths - ((f32)(itenths)))));
            }
        switch (digit)
            {
                case 0:
                    pp_st_s16((blt + 14 /*Blit.X*/), ((s16)((pp_ld_s32((((0x80115AE8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(slot) * 8u) + 0 /*.x*/)) - ((pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2)) * 2)))));
                pp_st_s16((blt + 16 /*Blit.Y*/), ((s16)(pp_ld_s32((((0x80115AE8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(slot) * 8u) + 4 /*.y*/)))));
                pp_st_s16((blt + 32 /*Blit.Left*/), ((s16)(0)));
                pp_st_s16((blt + 28 /*Blit.Top*/), ((s16)(((pp_rem_s32(pp_f2i_s32(((dist / 0x1.01d0000000000p+19f))), 10)) * (pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2))))));
                if ((((pp_rem_s32(pp_f2i_s32(((dist / 0x1.9c80000000000p+15f))), 10) == 9) && (pp_rem_s32(pp_f2i_s32(((dist / 0x1.4a00000000000p+12f))), 10) == 9)) && (pp_rem_s32(itenths, 10) == 9)))
                    {
                        pp_st_s16((blt + 28 /*Blit.Top*/), pp_f2i_s16((((f32)(((s32)(pp_ld_s16((blt + 28 /*Blit.Top*/)))))) + (frac * ((f32)((pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2))))))));
                    }
                break;
                case 1:
                    pp_st_s16((blt + 14 /*Blit.X*/), ((s16)((pp_ld_s32((((0x80115AE8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(slot) * 8u) + 0 /*.x*/)) - (pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2))))));
                pp_st_s16((blt + 16 /*Blit.Y*/), ((s16)(pp_ld_s32((((0x80115AE8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(slot) * 8u) + 4 /*.y*/)))));
                pp_st_s16((blt + 32 /*Blit.Left*/), ((s16)(0)));
                pp_st_s16((blt + 28 /*Blit.Top*/), ((s16)(((pp_rem_s32(pp_f2i_s32(((dist / 0x1.9c80000000000p+15f))), 10)) * (pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2))))));
                if (((pp_rem_s32(pp_f2i_s32(((dist / 0x1.4a00000000000p+12f))), 10) == 9) && (pp_rem_s32(itenths, 10) == 9)))
                    {
                        pp_st_s16((blt + 28 /*Blit.Top*/), pp_f2i_s16((((f32)(((s32)(pp_ld_s16((blt + 28 /*Blit.Top*/)))))) + (frac * ((f32)((pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2))))))));
                    }
                break;
                case 2:
                    pp_st_s16((blt + 14 /*Blit.X*/), ((s16)(pp_ld_s32((((0x80115AE8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(slot) * 8u) + 0 /*.x*/)))));
                pp_st_s16((blt + 16 /*Blit.Y*/), ((s16)(pp_ld_s32((((0x80115AE8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(slot) * 8u) + 4 /*.y*/)))));
                pp_st_s16((blt + 32 /*Blit.Left*/), ((s16)(0)));
                pp_st_s16((blt + 28 /*Blit.Top*/), ((s16)(((pp_rem_s32(pp_f2i_s32(((dist / 0x1.4a00000000000p+12f))), 10)) * (pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2))))));
                if ((pp_rem_s32(itenths, 10) == 9))
                    {
                        pp_st_s16((blt + 28 /*Blit.Top*/), pp_f2i_s16((((f32)(((s32)(pp_ld_s16((blt + 28 /*Blit.Top*/)))))) + (frac * ((f32)((pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2))))))));
                    }
                break;
                case 3:
                    pp_st_s16((blt + 14 /*Blit.X*/), ((s16)((pp_ld_s32((((0x80115AE8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(slot) * 8u) + 0 /*.x*/)) + (pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2))))));
                pp_st_s16((blt + 16 /*Blit.Y*/), ((s16)(pp_ld_s32((((0x80115AE8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(slot) * 8u) + 4 /*.y*/)))));
                pp_st_s16((blt + 32 /*Blit.Left*/), ((s16)((pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2)))));
                pp_st_s16((blt + 28 /*Blit.Top*/), pp_f2i_s16((((f32)((pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2)))) * (((((f32)(pp_rem_s32(itenths, 10))) + tenths) - ((f32)(itenths)))))));
                break;
            }
        pp_st_s16((blt + 34 /*Blit.Right*/), ((s16)(((((s32)(pp_ld_s16((blt + 32 /*Blit.Left*/)))) + (pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2))) - 1))));
        pp_st_s16((blt + 30 /*Blit.Bot*/), ((s16)(((((s32)(pp_ld_s16((blt + 28 /*Blit.Top*/)))) + (pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2))) - 1))));
        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
        return 1;
    }
}

PPRet pp_thunk_func_80106D94(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80106D94((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80106D94 = { "func_80106D94", 0x80106D94u, "i", 'i', 32, pp_thunk_func_80106D94, 'g' };
