/*
 * text_strcpy — copies a text string, including its terminator.
 *
 * Handles both string kinds: a string starting with 0xFF is copied two bytes at a time up to and including the zero pair, any other as bytes up to
 * the zero byte. Returns the destination.
 *
 * ROM: 0x800BE6A4 (160 bytes)
 */
#include "pp_rt.h"

u32 pp_text_strcpy(u32 destination, u32 source);

u32 pp_text_strcpy(u32 destination, u32 source)
{
    {
        u32 out;
        u32 in;
        u8 c;
        out = destination;
        in = source;
        if (pp_ld_u8(in) == 255)
            {
                pp_st_u8(out++, pp_ld_u8(in++));
                while (pp_ld_u8(in + 0 * 1u) != 0 || pp_ld_u8(in + 1 * 1u) != 0)
                    {
                        pp_st_u8(out++, pp_ld_u8(in++));
                        pp_st_u8(out++, pp_ld_u8(in++));
                    }
                pp_st_u8(out++, 0);
                pp_st_u8(out, 0);
            }
        else
            {
                while (pp_st_u8(out++, pp_ld_u8(in++)) != 0)
                    {
                    }
            }
        return destination;
    }
}

PPRet pp_thunk_text_strcpy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_text_strcpy(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_text_strcpy = { "text_strcpy", 0x800BE6A4u, "ii", 'i', 32, pp_thunk_text_strcpy, 'g' };
