/*
 * lookup_with_output — looks up a chunk by key and returns its offset.
 *
 * Finds the 12-byte chunk entry with the given key in a parsed chunk table
 * (res_chunk_find; a null table is a miss). On a hit it returns the entry's
 * offset word (+4) and, if out is non-null, stores the entry's third word
 * (+8, a count or a byte size depending on the chunk) there. On a miss it
 * returns 0 and stores 0 to out.
 *
 * ROM: 0x80096B5C (96 bytes)
 */
#include "pp_rt.h"

s32 pp_lookup_with_output(u32 arg0, s32 arg1, u32 arg2);

/* lookup_with_output @ 0x80096B5C */
s32 pp_lookup_with_output(u32 arg0, s32 arg1, u32 arg2)
{
    {
        u32 var_v1;
        var_v1 = 0;
        if (arg0 != 0)
            {
                var_v1 = pp_call_i(0x80096B00u, "ii", "res_chunk_find", 2, pp_ai(arg0), pp_ai((u32)arg1));
            }
        if (var_v1 == 0)
            {
                if (arg2 != 0)
                    {
                        pp_st_s32(arg2, 0);
                    }
                return 0;
            }
        if (arg2 != 0)
            {
                pp_st_s32(arg2, pp_ld_s32(var_v1 + 8 * 1u));
            }
        return pp_ld_s32(var_v1 + 4 * 1u);
    }
}

PPRet pp_thunk_lookup_with_output(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_lookup_with_output(a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_lookup_with_output = { "lookup_with_output", 0x80096B5Cu, "iii", 'i', 32, pp_thunk_lookup_with_output, 'g' };
