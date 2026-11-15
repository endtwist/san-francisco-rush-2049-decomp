/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800EF62C
 *   ROM addr : 0x800EF62C   size: 712 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800EF62C.c (byte-matched; lock src/blob/func_800EF62C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800EF62C.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800EF62C(u32 blt);

/* func_800EF62C @ 0x800EF62C: mechanically ported by port.py */
s32 pp_func_800EF62C(u32 blt)
{
    {
        s32 slot;
        s32 kind;
        s32 hide;
        f32 amount;
        (slot = (s32)(((s32)((((pp_ld_u32((blt + 44 /*Blit.AnimID*/)) & ((u32)(240)))) >> 4)))));
        (kind = (s32)(((s32)((pp_ld_u32((blt + 44 /*Blit.AnimID*/)) & ((u32)(15)))))));
        if ((slot >= ((s32)(pp_ld_s16(0x80151AD0u)))))
            {
                if ((slot >= ((s32)(pp_ld_s16(0x8014A108u)))))
                    pp_st_u32((blt + 40 /*Blit.AnimFunc*/), ((u32)(0)));
                if ((((s32)(pp_ld_s8((blt + 26 /*Blit.Hide*/)))) != 1))
                    {
                        pp_st_s8((blt + 26 /*Blit.Hide*/), ((s8)(1)));
                        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
                    }
                return 1;
            }
        (hide = (s32)((((((s32)(pp_ld_s8(0x8015B25Cu))) == 0) || (((s32)(pp_ld_s8(((0x8014A250u + (u32)(slot) * 2056u) + 10 /*.flag*/)))) != 0)) || (((s32)(pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16(((0x8014A250u + (u32)(slot) * 2056u) + 1990 /*.index*/))) * 952u) + 239 /*.mode*/)))) == 1))));
        if ((hide != ((s32)(pp_ld_s8((blt + 26 /*Blit.Hide*/))))))
            {
                pp_st_s8((blt + 26 /*Blit.Hide*/), ((s8)(hide)));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
            }
        if (pp_ld_s8((blt + 26 /*Blit.Hide*/)))
            return 1;
        if ((((s32)(pp_ld_s16(0x80151AD0u))) == 2))
            pp_call_v(0x800EF5B0u, "iii", "func_800EF5B0", 3, pp_ai((u32)(blt)), pp_ai((u32)(((u32)(0x80120D9Cu)))), pp_ai((u32)(0)));
        else
            if ((((s32)(pp_ld_s16(0x80151AD0u))) >= 3))
                pp_call_v(0x800EF5B0u, "iii", "func_800EF5B0", 3, pp_ai((u32)(blt)), pp_ai((u32)(((u32)(0x80120DACu)))), pp_ai((u32)(0)));
        pp_st_s16((blt + 14 /*Blit.X*/), ((s16)((pp_ld_s32((((0x80115B68u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(slot) * 8u) + (u32)(0) * 4u)) - pp_div_s32(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))), 2)))));
        pp_st_s16((blt + 16 /*Blit.Y*/), ((s16)(pp_ld_s32((((0x80115B68u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(slot) * 8u) + (u32)(1) * 4u)))));
        if ((kind == 0))
            pp_st_s16((blt + 30 /*Blit.Bot*/), ((s16)((pp_div_s32(((s32)(pp_ld_s16((blt + 22 /*Blit.Height*/)))), 2) - 1))));
        else
            if ((kind == 1))
                {
                    (amount = (f32)((((((f32)(((s32)(pp_ld_s16(((0x8014A250u + (u32)(slot) * 2056u) + 2000 /*.value*/)))))) * 0x1.59999a0000000p+0f)) * 0x1.a36e2e0000000p-14f)));
                    if ((amount < 0x0.0p+0f))
                        (amount = (f32)((-amount)));
                    if ((amount > 0x1.0000000000000p+0f))
                        (amount = (f32)(0x1.0000000000000p+0f));
                    pp_st_s16((blt + 34 /*Blit.Right*/), ((s16)(pp_f2i_s32(((((f32)(((((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))) - 1)))) * amount))))));
                    pp_st_s16((blt + 28 /*Blit.Top*/), ((s16)(pp_div_s32(((s32)(pp_ld_s16((blt + 22 /*Blit.Height*/)))), 2))));
                    pp_st_s16((blt + 30 /*Blit.Bot*/), ((s16)((((s32)(pp_ld_s16((blt + 22 /*Blit.Height*/)))) - 1))));
                }
        pp_st_u8((blt + 24 /*Blit.Alpha*/), ((u8)(254)));
        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
        return 1;
    }
}

PPRet pp_thunk_func_800EF62C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800EF62C((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800EF62C = { "func_800EF62C", 0x800EF62Cu, "i", 'i', 32, pp_thunk_func_800EF62C, 'g' };
