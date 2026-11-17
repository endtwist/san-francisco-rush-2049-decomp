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

void pp_screen_fade_set(f32 x);

void pp_screen_fade_set(f32 x)
{
    {
        pp_st_f32(0x80114748u, x);
        if (x < 0.0f || x >= 255.0f)
            {
                pp_st_u32(0x80149B88u, pp_ld_u32(0x80149B88u) & (u32)~32);
            }
        else
            {
                pp_st_u32(0x80149B88u, pp_ld_u32(0x80149B88u) | 32);
                pp_call_v(0x8008A38Cu, "i", "ui_fade_apply", 1, pp_ai((u16)pp_f2i_u32(x)));
            }
    }
}

PPRet pp_thunk_screen_fade_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_screen_fade_set(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_screen_fade_set = { "screen_fade_set", 0x800ED66Cu, "f", 'v', 32, pp_thunk_screen_fade_set, 'g' };
