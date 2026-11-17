/*
 * text_color_set — selects the text colour by index.
 *
 * Mode 22 is the pulsing colour: the first time it starts the frame callback text_pulse_update (flag 0x80118E1C) and sets the colour to a blend of
 * the two colours at 0x80118E28 and 0x80118E2C by the pulse amount 0x8017A630. Any other mode looks up the colour in the table at 0x80118E34 (8 bytes per entry)
 * and sets it with set_text_rgba.
 *
 * ROM: 0x800B74A0 (1028 bytes)
 */
#include "pp_rt.h"

void pp_text_color_set(s32 mode);

void pp_text_color_set(s32 mode)
{
    {
        if (mode == 22)
            {
                if (!pp_ld_s8(0x80118E1Cu))
                    {
                        if (!pp_ld_s8(0x80118E1Cu))
                            {
                                pp_st_s8(0x80118E1Cu, 1);
                                pp_call_v(0x800947F0u, "", "text_pulse_update", 0);
                                pp_call_v(0x800B7438u, "i", "frame_callback_add", 1, pp_ai(0x800947F0u));
                            }
                    }
                pp_call_v(0x800B7360u, "iiii", "set_text_rgba", 4, pp_ai(pp_f2i_u8((f32)(s32)pp_ld_u8(0x80118E2Cu + 0 /*Color4.r*/) * (1.0f - pp_ld_f32(0x8017A630u)) + (f32)(s32)pp_ld_u8(0x80118E28u + 0 /*Color4.r*/) * pp_ld_f32(0x8017A630u))), pp_ai(pp_f2i_u8((f32)(s32)pp_ld_u8(0x80118E2Cu + 1 /*Color4.g*/) * (1.0f - pp_ld_f32(0x8017A630u)) + (f32)(s32)pp_ld_u8(0x80118E28u + 1 /*Color4.g*/) * pp_ld_f32(0x8017A630u))), pp_ai(pp_f2i_u8((f32)(s32)pp_ld_u8(0x80118E2Cu + 2 /*Color4.b*/) * (1.0f - pp_ld_f32(0x8017A630u)) + (f32)(s32)pp_ld_u8(0x80118E28u + 2 /*Color4.b*/) * pp_ld_f32(0x8017A630u))), pp_ai(pp_f2i_u8((f32)(s32)pp_ld_u8(0x80118E2Cu + 3 /*Color4.a*/) * (1.0f - pp_ld_f32(0x8017A630u)) + (f32)(s32)pp_ld_u8(0x80118E28u + 3 /*Color4.a*/) * pp_ld_f32(0x8017A630u))));
            }
        else
            {
                pp_call_v(0x800B7360u, "iiii", "set_text_rgba", 4, pp_ai(pp_ld_u8(0x80118E34u + (u32)mode * 8u + 0 /*Color8.color*/ + 0 /*Color4.r*/)), pp_ai(pp_ld_u8(0x80118E34u + (u32)mode * 8u + 0 /*Color8.color*/ + 1 /*Color4.g*/)), pp_ai(pp_ld_u8(0x80118E34u + (u32)mode * 8u + 0 /*Color8.color*/ + 2 /*Color4.b*/)), pp_ai(pp_ld_u8(0x80118E34u + (u32)mode * 8u + 0 /*Color8.color*/ + 3 /*Color4.a*/)));
            }
    }
}

PPRet pp_thunk_text_color_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_color_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_text_color_set = { "text_color_set", 0x800B74A0u, "i", 'v', 32, pp_thunk_text_color_set, 'g' };
