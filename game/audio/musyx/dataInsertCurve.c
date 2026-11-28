/*
 * dataInsertCurve — MusyX: registers a curve, or takes another reference on
 * one.
 *
 * Keeps the curve table (curve_table, curve_count entries of {payload, id,
 * references}, at most 2048) sorted by id under the engine lock. A
 * new id is inserted at its sorted position with one reference and the call
 * returns 1. An id already present just gets its reference count incremented
 * and returns 0, as does a full table.
 *
 * ROM: 0x80015D68 (448 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"
#include "native/array_bounds.h"


s32 dataInsertCurve(u16 id, const u8 *payload)
{
    s32 i;
    s32 j;
    CurveEntry *entry;
    MX_CHECK_COUNT(data_sample_registry.curve_count, curve_table);
    hwDisableIrq();
    for (i = 0; i < data_sample_registry.curve_count && ARRAY_AT(curve_table, i).id < id; ++i) {}
    if (i < data_sample_registry.curve_count) {
        entry = &ARRAY_AT(curve_table, i);
        if (entry->id != id) {
            if (data_sample_registry.curve_count < 2048) {
                for (j = data_sample_registry.curve_count - 1; j >= i; --j) {
                    curve_table[j + 1] = curve_table[j];
                }
                data_sample_registry.curve_count = data_sample_registry.curve_count + 1;
            } else {
                hwEnableIrq();
                return 0;
            }
        } else {
            hwEnableIrq();
            entry->references = (u16)(entry->references + 1);
            return 0;
        }
    } else if (data_sample_registry.curve_count < 2048) {
        entry = &ARRAY_AT(curve_table, i);
        data_sample_registry.curve_count = data_sample_registry.curve_count + 1;
    } else {
        hwEnableIrq();
        return 0;
    }
    entry->payload = (void *)payload;
    entry->id = id;
    entry->references = 1;
    hwEnableIrq();
    return 1;
}
