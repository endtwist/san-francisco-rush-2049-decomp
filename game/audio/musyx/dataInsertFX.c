/*
 * dataInsertFX — MusyX: registers an SFX group.
 *
 * Appends {id, count, entries} to the group table (count 0x80042228, 8-byte
 * records at 0x80042230, at most 128) unless the id is already there, and
 * writes 31 into byte +9 of each of the group's 12-byte FX entries. Returns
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
    MX_CHECK_COUNT(data_registry_80042228.fx_count, arr_80042230);
    for (i = 0; i < data_registry_80042228.fx_count && arr_80042230[i].id != id; i++) {}
    if (i == data_registry_80042228.fx_count && data_registry_80042228.fx_count < 128) {
        pp_hwDisableIrq();
        arr_80042230[data_registry_80042228.fx_count].id = id;
        arr_80042230[data_registry_80042228.fx_count].count = count;
        arr_80042230[data_registry_80042228.fx_count].descriptors = MX_ADDR(descriptors);
        for (i = 0; i < count; i++) {
            descriptors[i].parameter = 31;
        }
        data_registry_80042228.fx_count = data_registry_80042228.fx_count + 1;
        pp_hwEnableIrq();
        return 1;
    }
    return 0;
}

PPRet pp_thunk_dataInsertFX(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataInsertFX((u16)a[0].v.i, (FxDescriptor *)nat_ptr(a[1].v.i), (u16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_dataInsertFX = { "dataInsertFX", 0x800164D0u, "iii", 'i', 32, pp_thunk_dataInsertFX, 'g' };
