/*
 * tex_dl_set_image — sets the image address of a texture display list.
 *
 * Stores `value` as the image address (second word) of the first G_SETTIMG
 * (0xFD) in a display list. Commands are 8 bytes; the scan stops at G_ENDDL
 * (0xDF) without writing anything.
 *
 * ROM: 0x800BD080 (132 bytes)
 */
#include "pp_rt.h"

void pp_tex_dl_set_image(u32 dl, u32 value);

void pp_tex_dl_set_image(u32 dl, u32 value)
{
    {
        u8 op;
        for (; ; dl += 2 * 4u)
            {
                op = (u8)((pp_ld_u32(dl + 0 * 4u) & 4278190080u) >> 24);
                if ((op & 192) == 64 || (op & 192) == 128 || (op >= 9 && op < 64) || (op >= 192 && op < 214))
                    {
                        continue;
                    }
                else
                    if (op == 253)
                        {
                            pp_st_u32(dl + 1 * 4u, value);
                            return;
                        }
                    else
                        if (op == 223)
                            {
                                return;
                            }
                        else
                            {
                                continue;
                            }
            }
    }
}

PPRet pp_thunk_tex_dl_set_image(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tex_dl_set_image(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_tex_dl_set_image = { "tex_dl_set_image", 0x800BD080u, "ii", 'v', 32, pp_thunk_tex_dl_set_image, 'g' };
