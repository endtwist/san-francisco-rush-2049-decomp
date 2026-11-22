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
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
u32 pp_sndBSearch(u32 key, u32 base, s32 count, s32 size, u32 compare);

u32 pp_dataGetFX(u16 key);

u32 pp_dataGetFX(u16 key)
{
    {
        s32 i;
        u32 entry;
        unk_800426A0.key = key;
        for (i = 0; i < data_registry_80042228.fx_count; i++)
            {
                entry = pp_sndBSearch(nat_map_n64(&unk_800426A0), arr_80042230[i].descriptors, (s32)arr_80042230[i].count, 12, 0x80017018u);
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
