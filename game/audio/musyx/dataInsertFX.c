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

s32 pp_dataInsertFX(u16 id, u32 descriptors, u16 count);

s32 pp_dataInsertFX(u16 id, u32 descriptors, u16 count)
{
    {
        s32 i;
        for (i = 0; i < pp_ld_s32(0x80042228u) && pp_ld_u16(0x80042230u + (u32)i * 8u + 0 /*.id*/) != id; i++)
            {
            }
        if (i == pp_ld_s32(0x80042228u) && pp_ld_s32(0x80042228u) < 128)
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                pp_st_u16(0x80042230u + (u32)pp_ld_s32(0x80042228u) * 8u + 0 /*.id*/, id);
                pp_st_u16(0x80042230u + (u32)pp_ld_s32(0x80042228u) * 8u + 2 /*.count*/, count);
                pp_st_u32(0x80042230u + (u32)pp_ld_s32(0x80042228u) * 8u + 4 /*.descriptors*/, descriptors);
                for (i = 0; i < count; i++)
                    {
                        pp_st_u8(descriptors + 9 /*.state*/, 31);
                        ({ u32 _o = descriptors; descriptors += 12u; _o; });
                    }
                pp_st_s32(0x80042228u, pp_ld_s32(0x80042228u) + 1);
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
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
