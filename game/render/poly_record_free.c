/*
 * poly_record_free — releases a polygon record.
 *
 * Clears the record's active field (s16 at +0). If it was the last record in
 * use of the pool at 0x8015B268 (88 bytes each), shrinks the pool count at
 * 0x801613B4 past it and past any inactive records just before it.
 *
 * ROM: 0x8008D0C0 (96 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_poly_record_free(u32 arg0);

void pp_poly_record_free(u32 arg0)
{
    {
        pp_st_s16(arg0, 0);
        if (arg0 + 44 * 2u == 0x8015B268u + (u32)LD(prim_pool.count) * 88u)
            {
                do
                    {
                        ST(prim_pool.count, LD(prim_pool.count) - 1);
                        arg0 -= 44 * 2u;
                        if (pp_ld_s16(arg0))
                            break;
                    }
                while (LD(prim_pool.count) > 0);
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
