/*
 * dataRemoveFX — MusyX: unregisters an SFX group.
 *
 * Finds the group by id in fx_group_table and removes it by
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
    assert(data_fx_registry.fx_count <= MX_COUNT(fx_group_table));
    for (i = 0; i < data_fx_registry.fx_count && id != fx_group_table[i].id; i++) {}
    if (i != data_fx_registry.fx_count) {
        pp_hwDisableIrq();
        for (j = i + 1; j < data_fx_registry.fx_count; j++) {
            fx_group_table[j - 1] = fx_group_table[j];
        }
        data_fx_registry.fx_count = data_fx_registry.fx_count - 1;
        pp_hwEnableIrq();
        return 1;
    }
    return 0;
}
