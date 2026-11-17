/*
 * segment_midpoint_store — stores the midpoint of two points into a destination record.
 *
 * Takes a record whose word +0 points at the destination, with a point at +4
 * and another at +16. Writes their midpoint to destination+16..24, sets
 * destination+32 to 1 and clears the record's destination pointer.
 *
 * ROM: 0x800AF844 (124 bytes)
 */
#include "pp_rt.h"

void pp_segment_midpoint_store(u32 p);

void pp_segment_midpoint_store(u32 p)
{
    {
        s32 i;
        u32 d = pp_ld_u32(p + 0 /*.dest*/);
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(d + 16 /*.midpoint*/ + (u32)i * 4u, (pp_ld_f32(p + 4 /*.first*/ + (u32)i * 4u) + pp_ld_f32(p + 16 /*.second*/ + (u32)i * 4u)) * 0.5f);
            }
        pp_st_u32(d + 32 /*.ready*/, 1);
        pp_st_u32(p + 0 /*.dest*/, 0);
    }
}

PPRet pp_thunk_segment_midpoint_store(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_segment_midpoint_store(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_segment_midpoint_store = { "segment_midpoint_store", 0x800AF844u, "i", 'v', 32, pp_thunk_segment_midpoint_store, 'g' };
