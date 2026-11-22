/*
 * dataRemoveLayer — MusyX: drops a reference on a layer table.
 *
 * Under the engine lock, decrements the layer's reference count; when it
 * reaches 0 the entry is removed from the sorted table (0x8003CE20) by
 * shifting the rest down. Returns 1 only if the entry was removed, otherwise
 * 0.
 *
 * ROM: 0x80015C0C (348 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

s32 pp_dataRemoveLayer(u16 id);

s32 pp_dataRemoveLayer(u16 id)
{
    s32 i;
    s32 j;
    MX_CHECK_COUNT(data_registry.layer_count, arr_8003CE20);
    pp_hwDisableIrq();
    for (i = 0; i < data_registry.layer_count && arr_8003CE20[i].id != id; i++) {}
    if (i != data_registry.layer_count) {
        arr_8003CE20[i].references = (u16)(arr_8003CE20[i].references - 1);
        if (arr_8003CE20[i].references == 0) {
            for (j = i + 1; j < data_registry.layer_count; j++) {
                arr_8003CE20[j - 1] = arr_8003CE20[j];
            }
            data_registry.layer_count = data_registry.layer_count - 1;
            pp_hwEnableIrq();
            return 1;
        }
    }
    pp_hwEnableIrq();
    return 0;
}

PPRet pp_thunk_dataRemoveLayer(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataRemoveLayer((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataRemoveLayer = { "dataRemoveLayer", 0x80015C0Cu, "i", 'i', 32, pp_thunk_dataRemoveLayer, 'g' };
