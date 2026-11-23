/*
 * dataGetFX — MusyX: looks up a sound effect id in all registered SFX
 * groups.
 *
 * Walks the registered SFX groups (fx_count entries of arr_80042230, each
 * {id, count, descriptors}) and binary-searches each group's 12-byte FX
 * descriptors for the id. Returns the first matching descriptor, or NULL.
 *
 * ROM: 0x80017040 (200 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "musyx_search.h"

FxDescriptor *pp_dataGetFX(u16 key);

FxDescriptor *pp_dataGetFX(u16 key)
{
    s32 i;
    FxDescriptor *entry;
    MX_CHECK_COUNT(data_registry_80042228.fx_count, arr_80042230);
    unk_800426A0.key = key;
    for (i = 0; i < data_registry_80042228.fx_count; i++) {
        entry = (FxDescriptor *)pp_sndBSearch(&unk_800426A0.key, arr_80042230[i].descriptors, (s32)arr_80042230[i].count, sizeof(FxDescriptor), snd_fx_compare);
        if (entry != NULL) {
            return entry;
        }
    }
    return NULL;
}

PPRet pp_thunk_dataGetFX(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    FxDescriptor *found = pp_dataGetFX((u16)a[0].v.i);
    r.i = found != NULL ? nat_map_n64(found) : 0;
    return r;
}
const PPPortInfo pp_info_dataGetFX = { "dataGetFX", 0x80017040u, "i", 'i', 32, pp_thunk_dataGetFX, 'g' };
