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

s32 pp_dataRemoveFX(u16 id);

s32 pp_dataRemoveFX(u16 id)
{
    {
        s32 i;
        s32 j;
        for (i = 0; i < pp_ld_s32(0x80042228u) && id != pp_ld_u16(0x80042230u + (u32)i * 8u + 0 /*.id*/); i++)
            {
            }
        if (i != pp_ld_s32(0x80042228u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                for (j = i + 1; j < pp_ld_s32(0x80042228u); j++)
                    {
                        pp_copy(0x80042230u + (u32)(j - 1) * 8u, 0x80042230u + (u32)j * 8u, 8u);
                    }
                pp_st_s32(0x80042228u, pp_ld_s32(0x80042228u) - 1);
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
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
