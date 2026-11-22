/*
 * dataGetKeymap — MusyX: looks up a keymap by id.
 *
 * Binary-searches the sorted keymap table (count 0x8003C610, 8-byte entries
 * at 0x8003C618) and returns the keymap data pointer, or 0 if the id is not
 * registered.
 *
 * ROM: 0x80016EE0 (120 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
u32 pp_sndBSearch(u32 key, u32 base, s32 count, s32 size, u32 compare);

u32 pp_dataGetKeymap(u16 key);

u32 pp_dataGetKeymap(u16 key)
{
    unk_80042684 = key;
    /* the key record starts 4 bytes before its only member */
    data_lookup.keymap_result = MX_PTR(arr_8003C618_t, pp_sndBSearch(MX_ADDR(&unk_80042684) - 4u, MX_ADDR(&arr_8003C618[0]), data_registry.keymap_count, 8, 0x80016E40u));
    if (data_lookup.keymap_result != 0)
        return data_lookup.keymap_result->payload;
    return 0;
}

PPRet pp_thunk_dataGetKeymap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_dataGetKeymap((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataGetKeymap = { "dataGetKeymap", 0x80016EE0u, "i", 'i', 32, pp_thunk_dataGetKeymap, 'g' };
