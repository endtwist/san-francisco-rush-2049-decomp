/*
 * hud_elapsed_bg_anim — visibility and layout of the elapsed-time background blit.
 *
 * Hidden when its mode (+0x2C: 1 or 2) does not suit the player count (1 only below two players, 2 only from two), or when game state bit 8
 * is set, the race is not running (0x400000) or the clock is off (0x8015723C). Otherwise it measures the digit widths (characters 56 and 58) with font
 * 1 or 2, centres the blit on the anchor from 0x80115C88, sets its crop to 100 and colour from 0x80116187 and calls UpdateBlit.
 *
 * ROM: 0x801073D8 (580 bytes)
 */
#include "pp_rt.h"

s32 pp_hud_elapsed_bg_anim(u32 pad);

s32 pp_hud_elapsed_bg_anim(u32 pad)
{
    {
        s32 disabled;
        s32 width56;
        s32 width58;
        s8 old;
        disabled = (pp_ld_u32(pad + 44 /*.packed*/) == 1 && pp_ld_s16(0x80151AD0u) >= 2) || (pp_ld_u32(pad + 44 /*.packed*/) == 2 && pp_ld_s16(0x80151AD0u) < 2);
        if (disabled != pp_ld_s8(pad + 26 /*.disabled*/))
            {
                pp_st_s8(pad + 26 /*.disabled*/, (s8)disabled);
                pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(pad));
            }
        if (pp_ld_s8(pad + 26 /*.disabled*/))
            {
                pp_st_s32(pad + 40 /*.active*/, 0);
                return 1;
            }
        disabled = (pp_ld_u32(0x801174B4u) & 8) != 0 || (pp_ld_u32(0x801174B4u) & 4194304) == 0 || pp_ld_s8(0x8015723Cu) == 0;
        if (disabled != pp_ld_s8(pad + 26 /*.disabled*/))
            {
                pp_st_s8(pad + 26 /*.disabled*/, (s8)disabled);
                pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(pad));
            }
        if (pp_ld_s8(pad + 26 /*.disabled*/))
            return 1;
        if (pp_ld_s16(0x80151AD0u) == 1)
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                (s8)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(1));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
            }
        else
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                (s8)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(2));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
            }
        width56 = (s32)pp_call_i(0x800BDDFCu, "i", "font_char_width", 1, pp_ai(56)) + 1;
        old = (s8)pp_call_i(0x800B41C0u, "i", "text_spacing_set", 1, pp_ai(0));
        width58 = (s32)pp_call_i(0x800BDDFCu, "i", "font_char_width", 1, pp_ai(58)) + 1;
        (s8)pp_call_i(0x800B41C0u, "i", "text_spacing_set", 1, pp_ai((u32)old));
        pp_st_s16(pad + 14 /*.x*/, (s16)(pp_ld_s32(0x80115C88u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 8u + 0 /*Position8.x*/) - pp_div_s32(width56 * 7 + width58 * 2, 2)));
        pp_st_s16(pad + 16 /*.y*/, (s16)(pp_ld_s32(0x80115C88u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 8u + 4 /*Position8.y*/) - 1));
        pp_st_u16(pad + 18 /*.half18*/, 100);
        pp_st_u8(pad + 24 /*.status*/, pp_ld_u8(0x80116187u));
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(pad));
        return 1;
    }
}

PPRet pp_thunk_hud_elapsed_bg_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hud_elapsed_bg_anim(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hud_elapsed_bg_anim = { "hud_elapsed_bg_anim", 0x801073D8u, "i", 'i', 32, pp_thunk_hud_elapsed_bg_anim, 'g' };
