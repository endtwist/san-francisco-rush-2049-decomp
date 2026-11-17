/*
 * res_release_by_owner — releases every resource slot with a given id byte.
 *
 * Scans the 64 resource slots (20 bytes each from 0x80156D38) and calls
 * res_slot_release for each slot that has a data word (+12) and whose byte +6
 * equals the argument.
 *
 * ROM: 0x800A4AC4 (124 bytes)
 */
#include "pp_rt.h"

void pp_res_release_by_owner(s32 a);

/* res_release_by_owner @ 0x800A4AC4 */
void pp_res_release_by_owner(s32 a)
{
    {
        s32 i;
        u32 p = 0x80156D38u;
        s32 n = 64;
        for (i = 0; i != n; i++, ({ u32 _o = p; p += 20u; _o; }))
            {
                if (pp_ld_u32(p + 12 /*.h*/) != 0 && pp_ld_u8(p + 6 /*.owner*/) == a)
                    {
                        pp_call_v(0x80096130u, "i", "res_slot_release", 1, pp_ai((u32)i));
                    }
            }
    }
}

PPRet pp_thunk_res_release_by_owner(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_release_by_owner((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_release_by_owner = { "res_release_by_owner", 0x800A4AC4u, "i", 'v', 32, pp_thunk_res_release_by_owner, 'g' };
