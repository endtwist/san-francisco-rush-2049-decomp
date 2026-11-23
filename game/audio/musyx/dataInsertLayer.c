/*
 * dataInsertLayer — MusyX: registers a layer table, or takes another
 * reference on one.
 *
 * Keeps the layer table (layer_count entries of arr_8003CE20, 12-byte
 * {payload, id, parameter, references} entries, at most 256) sorted by id under the
 * engine lock. `parameter` is the layer's entry count, returned by
 * the layer lookup. A new id is inserted with one reference and the call
 * returns 1; an id already present has its reference count incremented and
 * returns 0, as does a full table.
 *
 * ROM: 0x80015A0C (512 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

s32 pp_dataInsertLayer(u16 id, const u8 *payload, u16 parameter);

s32 pp_dataInsertLayer(u16 id, const u8 *payload, u16 parameter)
{
    s32 i;
    s32 j;
    arr_8003CE20_t *entry;
    MX_CHECK_COUNT(data_registry.layer_count, arr_8003CE20);
    pp_hwDisableIrq();
    for (i = 0; i < data_registry.layer_count && arr_8003CE20[i].id < id; ++i) {}
    if (i < data_registry.layer_count) {
        entry = &arr_8003CE20[i];
        if (entry->id != id) {
            if (data_registry.layer_count < 256) {
                for (j = data_registry.layer_count - 1; j >= i; --j) {
                    arr_8003CE20[j + 1] = arr_8003CE20[j];
                }
                data_registry.layer_count = data_registry.layer_count + 1;
            } else {
                pp_hwEnableIrq();
                return 0;
            }
        } else {
            entry->references = (u16)(entry->references + 1);
            pp_hwEnableIrq();
            return 0;
        }
    } else if (data_registry.layer_count < 256) {
        MX_CHECK(i, arr_8003CE20);
        entry = &arr_8003CE20[i];
        data_registry.layer_count = data_registry.layer_count + 1;
    } else {
        pp_hwEnableIrq();
        return 0;
    }
    entry->payload = (void *)payload;
    entry->id = id;
    entry->parameter = parameter;
    entry->references = 1;
    pp_hwEnableIrq();
    return 1;
}

PPRet pp_thunk_dataInsertLayer(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataInsertLayer((u16)a[0].v.i, mxr_from(a[1].v.i), (u16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_dataInsertLayer = { "dataInsertLayer", 0x80015A0Cu, "iii", 'i', 32, pp_thunk_dataInsertLayer, 'g' };
