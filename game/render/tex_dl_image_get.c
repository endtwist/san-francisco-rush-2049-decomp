/*
 * tex_dl_image_get — reads the image address of a texture display list.
 *
 * Returns the image address of the first G_SETTIMG (0xFD) in a display list,
 * reading it from the second word of the command. Commands are 8 bytes; the scan
 * ends at G_ENDDL (0xDF), where it returns 0xDF, the value the original leaves
 * in its result register there (not zero).
 *
 * ROM: 0x800BDA24 (132 bytes)
 */
#include "pp_rt.h"

u32 pp_tex_dl_image_get(u32 dl);

u32 pp_tex_dl_image_get(u32 dl)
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
                            return pp_ld_u32(dl + 1 * 4u);
                        }
                    else
                        if (op == 223)
                            {
                                return op;  /* the ROM returns the stale op (0xDF) here */
                            }
                        else
                            {
                                continue;
                            }
            }
    }
}

PPRet pp_thunk_tex_dl_image_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_tex_dl_image_get(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_tex_dl_image_get = { "tex_dl_image_get", 0x800BDA24u, "i", 'i', 32, pp_thunk_tex_dl_image_get, 'o' };
