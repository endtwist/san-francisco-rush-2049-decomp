/*
 * dataRemoveCurve — MusyX: drops a reference on a curve.
 *
 * Under the engine lock, decrements the curve's reference count; when it
 * reaches 0 the entry is removed from the sorted table (0x80038610) by
 * shifting the rest down. Returns 1 only if the entry was removed, otherwise
 * 0.
 *
 * ROM: 0x80015F28 (308 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

s32 pp_dataRemoveCurve(u16 id);

s32 pp_dataRemoveCurve(u16 id)
{
    s32 i;
    s32 j;
    MX_CHECK_COUNT(data_registry_800385A0.curve_count, curve_table);
    pp_hwDisableIrq();
    for (i = 0; i < data_registry_800385A0.curve_count && id != curve_table[i].id; i++) {}
    if (i != data_registry_800385A0.curve_count) {
        curve_table[i].references = (u16)(curve_table[i].references - 1);
        if (curve_table[i].references == 0) {
            for (j = i + 1; j < data_registry_800385A0.curve_count; j++) {
                curve_table[j - 1] = curve_table[j];
            }
            data_registry_800385A0.curve_count = data_registry_800385A0.curve_count - 1;
            pp_hwEnableIrq();
            return 1;
        }
    }
    pp_hwEnableIrq();
    return 0;
}

PPRet pp_thunk_dataRemoveCurve(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataRemoveCurve((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataRemoveCurve = { "dataRemoveCurve", 0x80015F28u, "i", 'i', 32, pp_thunk_dataRemoveCurve, 'g' };
