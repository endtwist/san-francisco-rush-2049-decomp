/*
 * screen_fade_set — sets the screen fade level and its render flag.
 *
 * Sets the screen fade level `x`, stored in the second text_depth word. A level from 0 up to but not including 255 sets bit 0x20 of the render
 * flags and passes the level, as a u16, to ui_fade_apply; any other level clears the bit.
 *
 * ROM: 0x800ED66C (248 bytes)
 */
#include "native/types.h"
void pp_ui_fade_apply(u16 arg0);

void screen_fade_set(f32 amount);

/* Sets the screen fade amount (0..255). Outside [0, 255) the fade is off (text.flags bit 0x20 cleared); inside it is on and the fade is applied. */
void screen_fade_set(f32 amount)
{
    text_defaults.fade_amount = amount;
    if (amount < 0.0f || amount >= 255.0f) {
        text.flags &= ~32u;
    } else {
        text.flags |= 32;
        pp_ui_fade_apply((u16)pp_f2i_u32(amount));
    }
}
