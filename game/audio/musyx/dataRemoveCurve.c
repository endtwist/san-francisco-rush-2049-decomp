/*
 * dataRemoveCurve — MusyX: drops a reference on a curve.
 *
 * Under the engine lock, decrements the curve's reference count; when it
 * reaches 0 the entry is removed from the sorted table (curve_table) by
 * shifting the rest down. Returns 1 only if the entry was removed, otherwise
 * 0.
 *
 * ROM: 0x80015F28 (308 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


s32 dataRemoveCurve(u16 id)
{
    s32 i;
    s32 j;
    /* a count past the table walks the entries the original's address names past it (ARRAY_AT) */
    hwDisableIrq();
    for (i = 0; i < data_sample_registry.curve_count && id != ARRAY_AT(curve_table, i).id; i++) {}
    if (i != data_sample_registry.curve_count) {
        ARRAY_AT(curve_table, i).references = (u16)(ARRAY_AT(curve_table, i).references - 1);
        if (ARRAY_AT(curve_table, i).references == 0) {
            for (j = i + 1; j < data_sample_registry.curve_count; j++) {
                ARRAY_AT(curve_table, j - 1) = ARRAY_AT(curve_table, j);
            }
            data_sample_registry.curve_count = data_sample_registry.curve_count - 1;
            hwEnableIrq();
            return 1;
        }
    }
    hwEnableIrq();
    return 0;
}
