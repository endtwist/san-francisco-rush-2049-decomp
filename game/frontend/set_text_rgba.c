/*
 * set_text_rgba — sets the current text colour.
 *
 * When any of the four bytes differs from the stored colour at 0x80149B48, stores the new colour and clears 0x8012E6D0.
 *
 * ROM: 0x800B7360 (132 bytes)
 * Native: the stored colour is the big-endian word text.color (r in the top byte); the cleared word at 0x8012E6D0 is arr_8012E6C8[4..5] of native/types.h (two s16 members).
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d);

void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d)
{
    u32 rgba = ((u32)a << 24) | ((u32)b << 16) | ((u32)c << 8) | d;
    if (rgba != text.color) {
        text.color = rgba;
        arr_8012E6C8[4] = 0;
        arr_8012E6C8[5] = 0;
    }
}

PPRet pp_thunk_set_text_rgba(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_set_text_rgba((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_set_text_rgba = { "set_text_rgba", 0x800B7360u, "iiii", 'v', 32, pp_thunk_set_text_rgba, 'g' };
