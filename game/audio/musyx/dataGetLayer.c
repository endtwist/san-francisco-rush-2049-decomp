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
#include "native/types.h"
#include "native/nat_thunk.h"
#include "musyx_native.h"
#include "rom_calls.h"
u32 pp_sndBSearch(u32 key, u32 base, s32 count, s32 size, u32 compare);

u32 pp_dataGetLayer(u16 key, u16 *auxiliary);

u32 pp_dataGetLayer(u16 key, u16 *auxiliary)
{
    u32 entry;
    u32 value;
    unk_80042694 = key;
    /* the key record starts 4 bytes before its only member */
    entry = pp_sndBSearch(MX_ADDR(&unk_80042694) - 4u, MX_ADDR(&arr_8003CE20[0]), data_registry.layer_count, 12, 0x80016F58u);
    if (entry != 0) {
        *auxiliary = MX_PTR(arr_8003CE20_t, entry)->parameter;
        value = MX_PTR(arr_8003CE20_t, entry)->payload;
        unk_8004269C = entry;
        return value;
    }
    unk_8004269C = entry;
    return 0;
}

PPRet pp_thunk_dataGetLayer(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u16 auxiliary = nt_rd16(a[1].v.i);
    r.i = pp_dataGetLayer((u16)a[0].v.i, &auxiliary);
    nt_wr16(a[1].v.i, auxiliary);
    return r;
}
const PPPortInfo pp_info_dataGetLayer = { "dataGetLayer", 0x80016F80u, "ii", 'i', 32, pp_thunk_dataGetLayer, 'g' };
