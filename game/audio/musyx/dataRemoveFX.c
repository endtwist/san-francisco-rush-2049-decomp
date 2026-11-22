/*
 * dataRemoveFX — MusyX: unregisters an SFX group.
 *
 * Finds the group by id in the table at 0x80042230 and removes it by
 * shifting the later groups down, under the engine lock. Returns 1 if
 * removed, 0 if the id was not registered.
 *
 * ROM: 0x8001661C (256 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

s32 pp_dataRemoveFX(u16 id);

s32 pp_dataRemoveFX(u16 id)
{
    s32 i;
    s32 j;
    assert(data_registry_80042228.fx_count <= MX_COUNT(arr_80042230));
    for (i = 0; i < data_registry_80042228.fx_count && id != arr_80042230[i].id; i++) {}
    if (i != data_registry_80042228.fx_count) {
        pp_hwDisableIrq();
        for (j = i + 1; j < data_registry_80042228.fx_count; j++) {
            arr_80042230[j - 1] = arr_80042230[j];
        }
        data_registry_80042228.fx_count = data_registry_80042228.fx_count - 1;
        pp_hwEnableIrq();
        return 1;
    }
    return 0;
}

PPRet pp_thunk_dataRemoveFX(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataRemoveFX((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataRemoveFX = { "dataRemoveFX", 0x8001661Cu, "i", 'i', 32, pp_thunk_dataRemoveFX, 'g' };
