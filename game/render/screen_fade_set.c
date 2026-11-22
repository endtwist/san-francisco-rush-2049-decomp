/*
 * screen_fade_set — sets the screen fade level and its render flag.
 *
 * Sets the screen fade level `x`, stored at 0x80114748. A level from 0 up to
 * but not including 255 sets bit 0x20 of the render flags 0x80149B88 and passes
 * the level, as a u16, to 0x8008A38C; any other level clears the bit.
 *
 * ROM: 0x800ED66C (248 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_ui_fade_apply(u16 arg0);
#undef screen_fade_set   /* rom_calls.h names the registry call; this file defines the function */

void screen_fade_set(f32 amount);

/* Sets the screen fade amount (0..255). Outside [0, 255) the fade is off (text.flags bit 0x20 cleared); inside it is on and the fade is applied. */
void screen_fade_set(f32 amount)
{
    text_801146BC.fade_amount = amount;
    if (amount < 0.0f || amount >= 255.0f) {
        text.flags &= ~32u;
    } else {
        text.flags |= 32;
        pp_ui_fade_apply((u16)pp_f2i_u32(amount));
    }
}

PPRet pp_thunk_screen_fade_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    screen_fade_set(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_screen_fade_set = { "screen_fade_set", 0x800ED66Cu, "f", 'v', 32, pp_thunk_screen_fade_set, 'g' };
