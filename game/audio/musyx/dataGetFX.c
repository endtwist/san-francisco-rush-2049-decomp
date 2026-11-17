/*
 * dataGetFX — MusyX: looks up a sound effect id in all registered SFX
 * groups.
 *
 * Walks the registered SFX groups (count 0x80042228, 8-byte {id, count,
 * entries} records at 0x80042230) and binary-searches each group's 12-byte
 * FX entries for the id. Returns the first matching entry, or 0.
 *
 * ROM: 0x80017040 (200 bytes)
 */
#include "pp_rt.h"

u32 pp_dataGetFX(u16 key);

u32 pp_dataGetFX(u16 key)
{
    {
        s32 i;
        u32 entry;
        pp_st_u16(0x800426A0u, key);
        for (i = 0; i < pp_ld_s32(0x80042228u); i++)
            {
                entry = pp_call_i(0x8001E864u, "iiiii", "sndBSearch", 5, pp_ai(0x800426A0u), pp_ai(pp_ld_u32(0x80042230u + (u32)i * 8u + 4 /*LookupBank.entries*/)), pp_ai((u32)(s32)pp_ld_u16(0x80042230u + (u32)i * 8u + 2 /*LookupBank.count*/)), pp_ai(12), pp_ai(0x80017018u));
                if (entry != 0)
                    {
                        return entry;
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_dataGetFX(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_dataGetFX((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataGetFX = { "dataGetFX", 0x80017040u, "i", 'i', 32, pp_thunk_dataGetFX, 'g' };
