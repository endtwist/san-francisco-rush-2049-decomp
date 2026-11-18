/*
 * text_style_defaults — resets a text style record to its defaults.
 *
 * Sets the colour at rgba to 230, 230, 230, 255, amount to -1.0, x and y to 0, and bank, mode and variant to -1.
 *
 * ROM: 0x800B6748 (64 bytes)
 * Native: the record members arrive as typed pointers (the colour is a big-endian word, red in the top byte), resolved by the thunk through the address map.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_text_style_defaults(u32 *rgba, f32 *amount, s16 *x, s16 *y, s8 *bank, s8 *mode, s8 *variant);

void pp_text_style_defaults(u32 *rgba, f32 *amount, s16 *x, s16 *y, s8 *bank, s8 *mode, s8 *variant)
{
    *rgba = 0xE6E6E6FFu;   /* 230, 230, 230, 255 */
    *amount = -1.0f;
    *x = 0;
    *y = 0;
    *bank = -1;
    *mode = -1;
    *variant = -1;
}

PPRet pp_thunk_text_style_defaults(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_style_defaults((u32 *)nat_ptr(a[0].v.i), (f32 *)nat_ptr(a[1].v.i), (s16 *)nat_ptr(a[2].v.i), (s16 *)nat_ptr(a[3].v.i),
                           (s8 *)nat_ptr(a[4].v.i), (s8 *)nat_ptr(a[5].v.i), (s8 *)nat_ptr(a[6].v.i));
    return r;
}
const PPPortInfo pp_info_text_style_defaults = { "text_style_defaults", 0x800B6748u, "iiiiiii", 'v', 32, pp_thunk_text_style_defaults, 'g' };
