/*
 * dataGetLayer — MusyX: looks up a layer table by id.
 *
 * Binary-searches the sorted layer table (count 0x8003CE18, 12-byte entries
 * at 0x8003CE20). On a hit it stores the layer's entry count through
 * `auxiliary` (a u16 pointer) and returns the layer data pointer; otherwise
 * returns 0. The last entry found (or 0) is left in 0x8004269C.
 *
 * ROM: 0x80016F80 (152 bytes)
 */
#include "pp_rt.h"

u32 pp_dataGetLayer(u16 key, u32 auxiliary);

u32 pp_dataGetLayer(u16 key, u32 auxiliary)
{
    {
        u32 entry;
        u32 value;
        pp_st_u16(0x80042694u, key);
        entry = pp_call_i(0x8001E864u, "iiiii", "sndBSearch", 5, pp_ai(0x80042690u), pp_ai(0x8003CE20u), pp_ai((u32)pp_ld_s32(0x8003CE18u)), pp_ai(12), pp_ai(0x80016F58u));
        if (entry != 0)
            {
                pp_st_u16(auxiliary, pp_ld_u16(entry + 6 /*LookupEntry.auxiliary*/));
                value = pp_ld_u32(entry + 0 /*LookupEntry.value*/);
                pp_st_u32(0x8004269Cu, entry);
                return value;
            }
        pp_st_u32(0x8004269Cu, entry);
        return 0;
    }
}

PPRet pp_thunk_dataGetLayer(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_dataGetLayer((u16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_dataGetLayer = { "dataGetLayer", 0x80016F80u, "ii", 'i', 32, pp_thunk_dataGetLayer, 'g' };
