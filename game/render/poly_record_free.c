/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : poly_record_free
 *   ROM addr : 0x8008D0C0   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008D0C0.c (byte-matched; lock src/blob/func_8008D0C0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/poly_record_free.c (see docs/058). */
#include "pp_rt.h"

void pp_poly_record_free(u32 arg0);

/* poly_record_free @ 0x8008D0C0: mechanically ported by port.py */
void pp_poly_record_free(u32 arg0)
{
    {
        pp_st_s16(arg0, 0);
        if (arg0 + 44 * 2u == 0x8015B268u + (u32)pp_ld_s32(0x801613B4u) * 88u)
            {
                do
                    {
                        pp_st_s32(0x801613B4u, pp_ld_s32(0x801613B4u) - 1);
                        arg0 -= 44 * 2u;
                        if (pp_ld_s16(arg0))
                            break;
                    }
                while (pp_ld_s32(0x801613B4u) > 0);
            }
    }
}

PPRet pp_thunk_poly_record_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_poly_record_free(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_poly_record_free = { "poly_record_free", 0x8008D0C0u, "i", 'v', 32, pp_thunk_poly_record_free, 'g' };
