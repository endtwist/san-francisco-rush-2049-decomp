/*
 * text_style_defaults — resets a text style record to its defaults.
 *
 * Sets the colour at rgba to 230, 230, 230, 255, amount to -1.0, x and y to 0, and bank, mode and variant to -1.
 *
 * ROM: 0x800B6748 (64 bytes)
 */
#include "pp_rt.h"
#include "records.h"

void pp_text_style_defaults(u32 rgba, u32 amount, u32 x, u32 y, u32 bank, u32 mode, u32 variant);

void pp_text_style_defaults(u32 rgba, u32 amount, u32 x, u32 y, u32 bank, u32 mode, u32 variant)
{
    {
        pp_st_u8(rgba + 0 * 1u, pp_st_u8(rgba + 1 * 1u, pp_st_u8(rgba + 2 * 1u, 230)));
        pp_st_u8(rgba + 3 * 1u, 255);
        STR(unk_80114744_4, amount, amount, -1.0f);
        pp_st_s16(x, 0);
        pp_st_s16(y, 0);
        pp_st_s8(bank, -1);
        pp_st_s8(mode, -1);
        pp_st_s8(variant, -1);
    }
}

PPRet pp_thunk_text_style_defaults(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_style_defaults(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i);
    return r;
}
const PPPortInfo pp_info_text_style_defaults = { "text_style_defaults", 0x800B6748u, "iiiiiii", 'v', 32, pp_thunk_text_style_defaults, 'g' };
