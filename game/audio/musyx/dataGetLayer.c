/*
 * dataGetLayer — MusyX: looks up a layer table by id.
 *
 * Binary-searches the sorted layer table (arr_8003CE20, layer_count entries).
 * On a hit it stores the layer's entry count through `auxiliary` (a u16
 * pointer) and returns the layer data pointer; otherwise returns 0. The
 * address of the last entry found (or 0) is left in unk_8004269C.
 *
 * ROM: 0x80016F80 (152 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_thunk.h"
#include "musyx_native.h"
#include "musyx_search.h"

const u8 *pp_dataGetLayer(u16 key, u16 *auxiliary);

const u8 *pp_dataGetLayer(u16 key, u16 *auxiliary)
{
    arr_8003CE20_t *entry;
    const u8 *value;
    unk_80042694 = key;
    entry = (arr_8003CE20_t *)pp_sndBSearch(&unk_80042694, &arr_8003CE20[0], data_registry.layer_count, sizeof arr_8003CE20[0], snd_entry_id_compare);
    if (entry != NULL) {
        *auxiliary = entry->parameter;
        value = entry->payload;
        unk_8004269C = MX_ADDR(entry);
        return value;
    }
    unk_8004269C = 0;
    return NULL;
}

PPRet pp_thunk_dataGetLayer(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u16 auxiliary = nt_rd16(a[1].v.i);
    const u8 *payload = pp_dataGetLayer((u16)a[0].v.i, &auxiliary);
    r.i = payload != NULL ? MX_ADDR(payload) : 0;
    nt_wr16(a[1].v.i, auxiliary);
    return r;
}
const PPPortInfo pp_info_dataGetLayer = { "dataGetLayer", 0x80016F80u, "ii", 'i', 32, pp_thunk_dataGetLayer, 'g' };
