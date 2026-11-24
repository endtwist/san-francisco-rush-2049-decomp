/*
 * text_color_set — selects the text colour by index.
 *
 * Mode 22 is the pulsing colour: the first time it starts the frame callback text_pulse_update (flag text_pulse_started) and sets the colour to a
 * blend of the two shadow colours of text_shadow by the pulse amount text_pulse. Any other mode (0 to 21) looks the colour up in text_colors and sets
 * it with set_text_rgba.
 *
 * ROM: 0x800B74A0 (1028 bytes)
 */
#include <assert.h>
#include "native/types.h"
#include "frontend/text_native.h"

void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d);
void pp_frame_callback_add(s32 arg0);   /* boot/frame_callback_add.c */

/* byte `i` (0 = red) of a big-endian colour word */
static u8 color_byte(u32 word, int i)
{
    return (u8)(word >> (24 - 8 * i));
}

/* byte `i` of the blend of the colours `from` and `to` by `amount` */
static u8 blend_byte(u32 from, u32 to, int i, f32 amount)
{
    return pp_f2i_u8((f32)(s32)color_byte(from, i) * (1.0f - amount) + (f32)(s32)color_byte(to, i) * amount);
}

void pp_text_color_set(s32 mode)
{
    if (mode == 22) {
        f32 amount;
        u32 from, to;
        if (!text_pulse_started) {
            text_pulse_started = 1;
            pp_text_pulse_update();
            pp_frame_callback_add(0x800947F0);      /* the per-frame callback text_pulse_update, as the code address the callback list holds */
        }
        from = text_shadow.shadow_color_b;
        to = text_shadow.shadow_color_a;
        amount = text_pulse;
        pp_set_text_rgba(blend_byte(from, to, 0, amount), blend_byte(from, to, 1, amount), blend_byte(from, to, 2, amount), blend_byte(from, to, 3, amount));
    } else {
        assert(mode >= 0 && mode < 22);
        pp_set_text_rgba(text_colors[mode].rgba[0], text_colors[mode].rgba[1], text_colors[mode].rgba[2], text_colors[mode].rgba[3]);
    }
}
