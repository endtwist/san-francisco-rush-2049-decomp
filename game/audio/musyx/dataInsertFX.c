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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

s32 pp_dataInsertFX(u16 id, u32 descriptors, u16 count);

s32 pp_dataInsertFX(u16 id, u32 descriptors, u16 count)
{
    {
        s32 i;
        for (i = 0; i < LD(data_registry.fx_count) && LD(arr_80042230, i, id) != id; i++)
            {
            }
        if (i == LD(data_registry.fx_count) && LD(data_registry.fx_count) < 128)
            {
                hwDisableIrq();
                ST(arr_80042230, LD(data_registry.fx_count), id, id);
                ST(arr_80042230, LD(data_registry.fx_count), count, count);
                ST(arr_80042230, LD(data_registry.fx_count), descriptors, descriptors);
                for (i = 0; i < count; i++)
                    {
                        STR(heap_80097798_6880, descriptors, parameter, 31);
                        ({ u32 _o = descriptors; descriptors += 12u; _o; });
                    }
                ST(data_registry.fx_count, LD(data_registry.fx_count) + 1);
                hwEnableIrq();
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_dataInsertFX(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataInsertFX((u16)a[0].v.i, a[1].v.i, (u16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_dataInsertFX = { "dataInsertFX", 0x800164D0u, "iii", 'i', 32, pp_thunk_dataInsertFX, 'g' };
