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
#include "state.h"
#include "rom_calls.h"

s32 pp_dataRemoveFX(u16 id);

s32 pp_dataRemoveFX(u16 id)
{
    {
        s32 i;
        s32 j;
        for (i = 0; i < LD(data_registry.fx_count) && id != LD(arr_80042230, i, id); i++)
            {
            }
        if (i != LD(data_registry.fx_count))
            {
                hwDisableIrq();
                for (j = i + 1; j < LD(data_registry.fx_count); j++)
                    {
                        pp_copy(0x80042230u + (u32)(j - 1) * 8u, 0x80042230u + (u32)j * 8u, 8u);
                    }
                ST(data_registry.fx_count, LD(data_registry.fx_count) - 1);
                hwEnableIrq();
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_dataRemoveFX(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataRemoveFX((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataRemoveFX = { "dataRemoveFX", 0x8001661Cu, "i", 'i', 32, pp_thunk_dataRemoveFX, 'g' };
