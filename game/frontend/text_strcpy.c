/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : text_strcpy
 *   ROM addr : 0x800BE6A4   size: 160 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BE6A4.c (byte-matched; lock src/blob/func_800BE6A4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/text_strcpy.c (see docs/058). */
#include "pp_rt.h"

u32 pp_text_strcpy(u32 destination, u32 source);

/* text_strcpy @ 0x800BE6A4: mechanically ported by port.py */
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
