/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : text_strcat
 *   ROM addr : 0x800BE4F0   size: 436 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BE4F0.c (byte-matched; lock src/blob/func_800BE4F0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/text_strcat.c (see docs/058). */
#include "pp_rt.h"

u32 pp_text_strcat(u32 destination, u32 source);

/* text_strcat @ 0x800BE4F0: mechanically ported by port.py */
u32 pp_text_strcat(u32 destination, u32 source)
{
    PP_FRAME(_fp, 256);
    {
        u32 ret;
        u32 out;
        u32 in;
        u32 p;
        ret = destination;
        out = destination;
        in = source;
        if (pp_ld_u8(destination) == 255 || pp_ld_u8(source) == 255)
            {
                if (pp_ld_u8(destination) == 255)
                    {
                        out++;
                        while (pp_ld_u8(out + 0 * 1u) != 0 || pp_ld_u8(out + 1 * 1u) != 0)
                            {
                                out += 2 * 1u;
                            }
                    }
                else
                    {
                        p = _fp + 0;
                        while (pp_st_u8(p++, pp_ld_u8(ret++)) != 0)
                            {
                            }
                        ret = destination;
                        pp_st_u8(destination++, 255);
                        out = destination;
                        p = _fp + 0;
                        while (pp_ld_u8(p) != 0)
                            {
                                pp_st_u8(out++, 0);
                                pp_st_u8(out++, pp_ld_u8(p++));
                            }
                    }
                if (pp_ld_u8(source) == 255)
                    {
                        in++;
                        while (pp_ld_u8(in + 0 * 1u) != 0 || pp_ld_u8(in + 1 * 1u) != 0)
                            {
                                pp_st_u8(out++, pp_ld_u8(in++));
                                pp_st_u8(out++, pp_ld_u8(in++));
                            }
                    }
                else
                    {
                        while (pp_ld_u8(in))
                            {
                                pp_st_u8(out++, 0);
                                pp_st_u8(out++, pp_ld_u8(in++));
                            }
                    }
                pp_st_u8(out++, 0);
                pp_st_u8(out, 0);
            }
        else
            {
                while (pp_ld_u8(out))
                    {
                        out++;
                    }
                while (pp_st_u8(out++, pp_ld_u8(in++)) != 0)
                    {
                    }
            }
        return ret;
    }
}

PPRet pp_thunk_text_strcat(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_text_strcat(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_text_strcat = { "text_strcat", 0x800BE4F0u, "ii", 'i', 32, pp_thunk_text_strcat, 'g' };
