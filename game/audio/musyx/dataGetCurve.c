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
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
u32 pp_sndBSearch(u32 key, u32 base, s32 count, s32 size, u32 compare);

u32 pp_dataGetCurve(u16 key);

u32 pp_dataGetCurve(u16 key)
{
    unk_80042670.key = key;
    /* the key record starts 4 bytes before its only member */
    data_lookup.curve_result = MX_PTR(CurveEntry, pp_sndBSearch(MX_ADDR(&unk_80042670) - 4u, MX_ADDR(curve_table), data_registry_800385A0.curve_count, 8, 0x80016E40u));
    if (data_lookup.curve_result != 0) {
        return data_lookup.curve_result->payload;
    }
    return 0;
}

PPRet pp_thunk_dataGetCurve(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_dataGetCurve((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataGetCurve = { "dataGetCurve", 0x80016E68u, "i", 'i', 32, pp_thunk_dataGetCurve, 'g' };
