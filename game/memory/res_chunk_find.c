/*
 * res_chunk_find — finds a chunk entry by its 4-character key.
 *
 * A parsed chunk table has a count (+4) and a pointer to 12-byte entries (+8)
 * whose first word is the key. Returns the address of the first entry with the
 * given key, or 0 if there is none or the table is null.
 *
 * ROM: 0x80096B00 (92 bytes)
 */
#include "pp_rt.h"

u32 pp_res_chunk_find(u32 h, s32 arg1);

/* res_chunk_find @ 0x80096B00 */
u32 pp_res_chunk_find(u32 h, s32 arg1)
{
    {
        s32 i;
        if (h == 0)
            {
                return 0;
            }
        for (i = 0; i < pp_ld_s32(h + 4 /*.count*/); i++)
            {
                if (pp_ld_s32(pp_ld_u32(h + 8 /*.tbl*/) + (u32)i * 12u + 0 /*.key*/) == arg1)
                    {
                        return pp_ld_u32(h + 8 /*.tbl*/) + (u32)i * 12u;
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_res_chunk_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_res_chunk_find(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_res_chunk_find = { "res_chunk_find", 0x80096B00u, "ii", 'i', 32, pp_thunk_res_chunk_find, 'g' };
