/*
 * dataGetCurve — MusyX: looks up a curve by id.
 *
 * Binary-searches the sorted curve table (count 0x80038608, 8-byte entries
 * at 0x80038610) with sndBSearch() and returns the entry's data pointer, or
 * 0 if the id is not registered. The search key is kept in a static scratch
 * slot.
 *
 * ROM: 0x80016E68 (120 bytes)
 */
#include "pp_rt.h"

u32 pp_dataGetCurve(u16 key);

u32 pp_dataGetCurve(u16 key)
{
    {
        pp_st_u16(0x80042674u, key);
        pp_st_u32(0x80042678u, pp_call_i(0x8001E864u, "iiiii", "sndBSearch", 5, pp_ai(0x80042670u), pp_ai(0x80038610u), pp_ai((u32)pp_ld_s32(0x80038608u)), pp_ai(8), pp_ai(0x80016E40u)));
        if (pp_ld_u32(0x80042678u) != 0)
            {
                return pp_ld_u32(pp_ld_u32(0x80042678u) + 0 /*LookupEntry.value*/);
            }
        return 0;
    }
}

PPRet pp_thunk_dataGetCurve(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_dataGetCurve((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataGetCurve = { "dataGetCurve", 0x80016E68u, "i", 'i', 32, pp_thunk_dataGetCurve, 'g' };
