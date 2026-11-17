/*
 * object_byte71_set_sync — sets byte 71 of a pak note record and marks it dirty.
 *
 * Follows arg0 -> +44 -> first word to a record. If arg1 differs from the
 * byte at +71 it stores arg1 there and calls pak_note_mark_dirty on that byte
 * (length 1).
 *
 * ROM: 0x800CDA90 (80 bytes)
 */
#include "pp_rt.h"

void pp_object_byte71_set_sync(u32 arg0, s32 arg1);

/* object_byte71_set_sync @ 0x800CDA90 */
void pp_object_byte71_set_sync(u32 arg0, s32 arg1)
{
    {
        u32 p;
        p = pp_ld_u32(pp_ld_u32(pp_ld_u32(arg0) + 44 * 1u));
        if (arg1 != pp_ld_u8(p + 71 * 1u))
            {
                pp_st_u8(p + 71 * 1u, (u8)arg1);
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u)), pp_ai(pp_ld_u32(pp_ld_u32(pp_ld_u32(arg0) + 44 * 1u)) + 71 * 1u), pp_ai(1));
            }
    }
}

PPRet pp_thunk_object_byte71_set_sync(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_object_byte71_set_sync(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_object_byte71_set_sync = { "object_byte71_set_sync", 0x800CDA90u, "ii", 'v', 32, pp_thunk_object_byte71_set_sync, 'g' };
