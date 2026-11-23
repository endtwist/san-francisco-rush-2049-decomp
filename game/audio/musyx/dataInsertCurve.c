/*
 * dataInsertCurve — MusyX: registers a curve, or takes another reference on
 * one.
 *
 * Keeps the curve table (count 0x80038608, 8-byte {payload, id, references}
 * entries at 0x80038610, at most 2048) sorted by id under the engine lock. A
 * new id is inserted at its sorted position with one reference and the call
 * returns 1. An id already present just gets its reference count incremented
 * and returns 0, as does a full table.
 *
 * ROM: 0x80015D68 (448 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

s32 pp_dataInsertCurve(u16 id, const u8 *payload);

s32 pp_dataInsertCurve(u16 id, const u8 *payload)
{
    s32 i;
    s32 j;
    CurveEntry *entry;
    MX_CHECK_COUNT(data_registry_800385A0.curve_count, curve_table);
    pp_hwDisableIrq();
    for (i = 0; i < data_registry_800385A0.curve_count && curve_table[i].id < id; ++i) {}
    if (i < data_registry_800385A0.curve_count) {
        entry = &curve_table[i];
        if (entry->id != id) {
            if (data_registry_800385A0.curve_count < 2048) {
                for (j = data_registry_800385A0.curve_count - 1; j >= i; --j) {
                    curve_table[j + 1] = curve_table[j];
                }
                data_registry_800385A0.curve_count = data_registry_800385A0.curve_count + 1;
            } else {
                pp_hwEnableIrq();
                return 0;
            }
        } else {
            pp_hwEnableIrq();
            entry->references = (u16)(entry->references + 1);
            return 0;
        }
    } else if (data_registry_800385A0.curve_count < 2048) {
        MX_CHECK(i, curve_table);
        entry = &curve_table[i];
        data_registry_800385A0.curve_count = data_registry_800385A0.curve_count + 1;
    } else {
        pp_hwEnableIrq();
        return 0;
    }
    entry->payload = (void *)payload;
    entry->id = id;
    entry->references = 1;
    pp_hwEnableIrq();
    return 1;
}

PPRet pp_thunk_dataInsertCurve(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataInsertCurve((u16)a[0].v.i, mxr_from(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_dataInsertCurve = { "dataInsertCurve", 0x80015D68u, "ii", 'i', 32, pp_thunk_dataInsertCurve, 'g' };
