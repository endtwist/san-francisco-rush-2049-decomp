/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : set_text_rgba
 *   ROM addr : 0x800B7360   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B7360.c (byte-matched; lock src/blob/func_800B7360.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/set_text_rgba.c (see docs/058). */
#include "pp_rt.h"

void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d);

/* set_text_rgba @ 0x800B7360: mechanically ported by port.py */
void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d)
{
    {
        if (a != pp_ld_u8(0x80149B48u + 0 * 1u) || b != pp_ld_u8(0x80149B48u + 1 * 1u) || c != pp_ld_u8(0x80149B48u + 2 * 1u) || d != pp_ld_u8(0x80149B48u + 3 * 1u))
            {
                pp_st_u8(0x80149B48u + 0 * 1u, a);
                pp_st_u8(0x80149B48u + 1 * 1u, b);
                pp_st_u8(0x80149B48u + 2 * 1u, c);
                pp_st_u8(0x80149B48u + 3 * 1u, d);
                pp_st_s32(0x8012E6D0u, 0);
            }
    }
}

PPRet pp_thunk_set_text_rgba(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_set_text_rgba((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_set_text_rgba = { "set_text_rgba", 0x800B7360u, "iiii", 'v', 32, pp_thunk_set_text_rgba, 'g' };
