/*
 * dataInsertLayer — MusyX: registers a layer table, or takes another
 * reference on one.
 *
 * Keeps the layer table (layer_count entries of layer_table,
 * {payload, id, parameter, references} each, at most 256) sorted by id under the
 * engine lock. `parameter` is the layer's entry count, returned by
 * the layer lookup. A new id is inserted with one reference and the call
 * returns 1; an id already present has its reference count incremented and
 * returns 0, as does a full table.
 *
 * ROM: 0x80015A0C (512 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"
#include "native/array_bounds.h"


s32 dataInsertLayer(u16 id, const u8 *payload, u16 parameter)
{
    s32 i;
    s32 j;
    LayerEntry *entry;
    MX_CHECK_COUNT(data_registry.layer_count, layer_table);
    hwDisableIrq();
    for (i = 0; i < data_registry.layer_count && ARRAY_AT(layer_table, i).id < id; ++i) {}
    if (i < data_registry.layer_count) {
        entry = &ARRAY_AT(layer_table, i);
        if (entry->id != id) {
            if (data_registry.layer_count < 256) {
                for (j = data_registry.layer_count - 1; j >= i; --j) {
                    layer_table[j + 1] = layer_table[j];
                }
                data_registry.layer_count = data_registry.layer_count + 1;
            } else {
                hwEnableIrq();
                return 0;
            }
        } else {
            entry->references = (u16)(entry->references + 1);
            hwEnableIrq();
            return 0;
        }
    } else if (data_registry.layer_count < 256) {
        entry = &ARRAY_AT(layer_table, i);
        data_registry.layer_count = data_registry.layer_count + 1;
    } else {
        hwEnableIrq();
        return 0;
    }
    entry->payload = (void *)payload;
    entry->id = id;
    entry->parameter = parameter;
    entry->references = 1;
    hwEnableIrq();
    return 1;
}
