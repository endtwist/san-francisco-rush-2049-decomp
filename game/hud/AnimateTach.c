/*
 * AnimateTach — blit callback of the rev meter.
 *
 * AnimID gives the player slot (bits 4..7) and the part (bits 0..3). Hidden when the slot is beyond the player count, the option 0x8015B25C is off, or
 * the car is flagged or finished. It picks the texture for two players (0x80120D9C) or three or more (0x80120DAC), places the blit at the player's
 * anchor (0x80115B68), and for part 1 crops its right edge to |engine value| * 1.35e-4 (at most 1) of its width, so the bar follows the revs.
 *
 * ROM: 0x800EF62C (712 bytes)
 */
#include "pp_rt.h"

s32 pp_AnimateTach(u32 blt);

s32 pp_AnimateTach(u32 blt)
{
    {
        s32 slot;
        s32 kind;
        s32 hide;
        f32 amount;
        slot = (s32)((pp_ld_u32(blt + 44 /*Blit.AnimID*/) & 240) >> 4);
        kind = (s32)(pp_ld_u32(blt + 44 /*Blit.AnimID*/) & 15);
        if (slot >= pp_ld_s16(0x80151AD0u))
            {
                if (slot >= pp_ld_s16(0x8014A108u))
                    pp_st_u32(blt + 40 /*Blit.AnimFunc*/, 0);
                if (pp_ld_s8(blt + 26 /*Blit.Hide*/) != 1)
                    {
                        pp_st_s8(blt + 26 /*Blit.Hide*/, 1);
                        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(blt));
                    }
                return 1;
            }
        hide = pp_ld_s8(0x8015B25Cu) == 0 || pp_ld_s8(0x8014A250u + (u32)slot * 2056u + 10 /*.flag*/) != 0 || pp_ld_s8(0x80152818u + (u32)pp_ld_s16(0x8014A250u + (u32)slot * 2056u + 1990 /*.index*/) * 952u + 239 /*.mode*/) == 1;
        if (hide != pp_ld_s8(blt + 26 /*Blit.Hide*/))
            {
                pp_st_s8(blt + 26 /*Blit.Hide*/, (s8)hide);
                pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(blt));
            }
        if (pp_ld_s8(blt + 26 /*Blit.Hide*/))
            return 1;
        if (pp_ld_s16(0x80151AD0u) == 2)
            pp_call_v(0x800EF5B0u, "iii", "RenameBlit", 3, pp_ai(blt), pp_ai(0x80120D9Cu), pp_ai(0));
        else
            if (pp_ld_s16(0x80151AD0u) >= 3)
                pp_call_v(0x800EF5B0u, "iii", "RenameBlit", 3, pp_ai(blt), pp_ai(0x80120DACu), pp_ai(0));
        pp_st_s16(blt + 14 /*Blit.X*/, (s16)(pp_ld_s32(0x80115B68u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 32u + (u32)slot * 8u + 0 * 4u) - pp_div_s32(pp_ld_s16(blt + 20 /*Blit.Width*/), 2)));
        pp_st_s16(blt + 16 /*Blit.Y*/, (s16)pp_ld_s32(0x80115B68u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 32u + (u32)slot * 8u + 1 * 4u));
        if (kind == 0)
            pp_st_s16(blt + 30 /*Blit.Bot*/, (s16)(pp_div_s32(pp_ld_s16(blt + 22 /*Blit.Height*/), 2) - 1));
        else
            if (kind == 1)
                {
                    amount = ((f32)(s32)pp_ld_s16(0x8014A250u + (u32)slot * 2056u + 2000 /*.value*/) * 1.35f) * 0.0001f;
                    if (amount < 0.0f)
                        amount = -amount;
                    if (amount > 1.0f)
                        amount = 1.0f;
                    pp_st_s16(blt + 34 /*Blit.Right*/, (s16)pp_f2i_s32((f32)(pp_ld_s16(blt + 20 /*Blit.Width*/) - 1) * amount));
                    pp_st_s16(blt + 28 /*Blit.Top*/, (s16)pp_div_s32(pp_ld_s16(blt + 22 /*Blit.Height*/), 2));
                    pp_st_s16(blt + 30 /*Blit.Bot*/, (s16)(pp_ld_s16(blt + 22 /*Blit.Height*/) - 1));
                }
        pp_st_u8(blt + 24 /*Blit.Alpha*/, 254);
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(blt));
        return 1;
    }
}

PPRet pp_thunk_AnimateTach(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_AnimateTach(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_AnimateTach = { "AnimateTach", 0x800EF62Cu, "i", 'i', 32, pp_thunk_AnimateTach, 'g' };
