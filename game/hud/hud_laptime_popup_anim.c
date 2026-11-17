/* wave-2 hand fix (game/hud) — forked from gen/hud_laptime_popup_anim.c.
 *   function : hud_laptime_popup_anim   ROM addr : 0x801084D4   size: 1500 bytes
 *   source   : cloud/work/ipa-groups/catchup_logic/cu.c (NOT byte-matched), one fix:
 *   reason   : per drawn player the ROM ends the 9-glyph time loop with screen_fade_set(-1.0f)
 *              (0x80108A18 lui at,0xBF80 / mtc1 at,f12 / jal 0x800ED66C), which stores -1.0 to
 *              0x80114748 and clears bit 0x20 of 0x80149B88 again after the fade call
 *              screen_fade_set((int)(t*255/3)) of the last 3 seconds. The candidate dropped that
 *              call, leaving the fade value set. Evidence: harvest misc (docs/080 sec. 6) real
 *              entry captures in circuit / ghost / race1p races with a fading time: REF keeps
 *              0x80114748 = -1.0 and 0x80149B8B = 0, the candidate 252.0 and 0x20
 *              (dumps/harvest10/misc/findings.txt). Only change: the added call.
 * Bar: behavioural identity with the ROM (game/tests/oracle_world/test.sh oracle). */
#include "pp_rt.h"

s32 pp_hud_laptime_popup_anim(s32 arg0);

/* hud_laptime_popup_anim @ 0x801084D4: mechanically ported by port.py */
s32 pp_hud_laptime_popup_anim(s32 arg0)
{
    PP_FRAME(_fp, 16);
    {
        s32 d0_;
        s32 f0_;
        s32 f1_;
        s32 f2_;
        s32 f3_;
        s32 f4_;
        s32 f5_;
        s32 f6_;
        s32 f7_;
        s32 f8_;
        s32 f9_;
        s32 f10_;
        s32 j;
        s32 i;
        s32 ms;
        s32 w1;
        s32 w2;
        s32 x;
        s32 y;
        s32 px;
        s32 adv;
        s32 old;
        s32 s;
        f32 t;
        if ((pp_ld_u32(0x801174B4u) & 8) || pp_ld_s8(0x8015723Cu) == 0)
            {
                return 1;
            }
        pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af((f32)0));
        pp_st_s32(0x80118E20u + 1 * 4u, 3);
        pp_st_s32(0x80118E20u + 0 * 4u, 1);
        if (pp_ld_s16(0x80151AD0u) == 1)
            {
                pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                s = (s8)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(1));
                pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
            }
        else
            {
                pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                s = (s8)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(2));
                pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
            }
        w1 = (u8)pp_call_i(0x800BDDFCu, "i", "font_char_width", 1, pp_ai(56)) + 1;
        old = (s8)pp_call_i(0x800B41C0u, "i", "text_spacing_set", 1, pp_ai(0));
        w2 = (u8)pp_call_i(0x800BDDFCu, "i", "font_char_width", 1, pp_ai(58)) + 1;
        (s8)pp_call_i(0x800B41C0u, "i", "text_spacing_set", 1, pp_ai((u32)(s8)old));
        for (i = 0; i < pp_ld_s16(0x80151AD0u); i++)
            {
                if (pp_ld_s32(0x801170FCu) == 0)
                    {
                        pp_st_f32(0x80142740u + (u32)i * 4u, pp_ld_f32(0x80142740u + (u32)i * 4u) - pp_ld_f32(0x8002EB94u));
                    }
                t = pp_ld_f32(0x80142740u + (u32)i * 4u);
                if (t <= 0.0f || pp_ld_s8(0x80152818u + (u32)i * 952u + 239 /*.state*/) == 1)
                    {
                        pp_st_f32(0x80142740u + (u32)i * 4u, 0.0f);
                        continue;
                    }
                x = pp_div_s32(6 * w1 + 2 * w2, 2);
                ms = pp_f2i_s32(pp_ld_f32(0x80142770u + (u32)i * 4u) * 1.0e3f);
                ms = ms < 0 ? 0 : ms;
                pp_st_u8(_fp + 0 + 0 * 1u, (u8)(pp_div_s32(ms, 600000) + 48));
                pp_st_u8(_fp + 0 + 1 * 1u, (u8)(pp_rem_s32(pp_div_s32(ms, 60000), 10) + 48));
                pp_st_u8(_fp + 0 + 2 * 1u, 58);
                pp_st_u8(_fp + 0 + 3 * 1u, (u8)(pp_rem_s32(pp_div_s32(ms, 10000), 6) + 48));
                pp_st_u8(_fp + 0 + 4 * 1u, (u8)(pp_rem_s32(pp_div_s32(ms, 1000), 10) + 48));
                pp_st_u8(_fp + 0 + 5 * 1u, 46);
                pp_st_u8(_fp + 0 + 6 * 1u, (u8)(pp_rem_s32(pp_div_s32(ms, 100), 10) + 48));
                pp_st_u8(_fp + 0 + 7 * 1u, (u8)(pp_rem_s32(pp_div_s32(ms, 10), 10) + 48));
                pp_st_u8(_fp + 0 + 8 * 1u, (u8)(pp_rem_s32(ms, 10) + 48));
                pp_st_u8(_fp + 12 + 1 * 1u, 0);
                if (t < 3.0f)
                    {
                        pp_call_v(0x800ED66Cu, "f", "screen_fade_set", 1, pp_af((f32)pp_f2i_s32((t * 255.0f) / 3.0f)));
                    }
                y = (s16)pp_ld_s32(0x80115EA8u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 32u + (u32)i * 8u + 4 /*.y*/);
                px = pp_ld_s32(0x80115EA8u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 32u + (u32)i * 8u + 0 /*.x*/) - x;
                for (j = 0; j < 9; j++)
                    {
                        pp_st_u8(_fp + 12 + 0 * 1u, pp_ld_u8(_fp + 0 + (u32)j * 1u));
                        if (pp_ld_u8(_fp + 0 + (u32)j * 1u) != 58 && pp_ld_u8(_fp + 0 + (u32)j * 1u) != 46)
                            {
                                pp_st_u8(_fp + 12 + 0 * 1u, 56);
                                pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(0));
                                pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s16)px), pp_ai((u32)(s16)y), pp_ai(_fp + 12));
                                pp_st_u8(_fp + 12 + 0 * 1u, pp_ld_u8(_fp + 0 + (u32)j * 1u));
                            }
                        pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(22));
                        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s16)px), pp_ai((u32)(s16)y), pp_ai(_fp + 12));
                        if (j == 1 || j == 2 || j == 4 || j == 5)
                            {
                                px = px + pp_div_s32(w1 + w2, 2);
                            }
                        else
                            {
                                px = px + w1;
                            }
                    }
                /* ROM 0x80108A18..0x80108A20: after the 9 glyphs, screen_fade_set(-1.0f) */
                pp_call_v(0x800ED66Cu, "f", "screen_fade_set", 1, pp_af(-1.0f));
            }
        pp_st_s32(0x80118E20u + 1 * 4u, 3);
        pp_st_s32(0x80118E20u + 0 * 4u, 0);
        pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
        return 1;
    }
}

PPRet pp_thunk_hud_laptime_popup_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hud_laptime_popup_anim((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hud_laptime_popup_anim = { "hud_laptime_popup_anim", 0x801084D4u, "i", 'i', 32, pp_thunk_hud_laptime_popup_anim, 'g' };
