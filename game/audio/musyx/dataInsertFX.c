/*
 * dataInsertFX — MusyX: registers an SFX group.
 *
 * Appends {id, count, entries} to the group table (fx_group_table, fx_count
 * records, at most 128) unless the id is already there, and sets the
 * parameter field of each of the group's FX descriptors to 31. Returns
 * 1 if added, 0 if the id was already registered or the table is full.
 *
 * ROM: 0x800164D0 (332 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

s32 pp_dataInsertFX(u16 id, FxDescriptor *descriptors, u16 count);

s32 pp_dataInsertFX(u16 id, FxDescriptor *descriptors, u16 count)
{
    s32 i;
    MX_CHECK_COUNT(data_fx_registry.fx_count, fx_group_table);
    for (i = 0; i < data_fx_registry.fx_count && fx_group_table[i].id != id; i++) {}
    if (i == data_fx_registry.fx_count && data_fx_registry.fx_count < 128) {
        pp_hwDisableIrq();
        fx_group_table[data_fx_registry.fx_count].id = id;
        fx_group_table[data_fx_registry.fx_count].count = count;
        fx_group_table[data_fx_registry.fx_count].descriptors = descriptors;
        for (i = 0; i < count; i++) {
            descriptors[i].parameter = 31;
        }
        data_fx_registry.fx_count = data_fx_registry.fx_count + 1;
        pp_hwEnableIrq();
        return 1;
    }
    return 0;
}
