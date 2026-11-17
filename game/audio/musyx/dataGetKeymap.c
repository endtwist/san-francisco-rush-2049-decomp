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

u32 pp_dataGetKeymap(u16 key);

u32 pp_dataGetKeymap(u16 key)
{
    {
        pp_st_u16(0x80042684u, key);
        pp_st_u32(0x80042688u, pp_call_i(0x8001E864u, "iiiii", "sndBSearch", 5, pp_ai(0x80042680u), pp_ai(0x8003C618u), pp_ai((u32)pp_ld_s32(0x8003C610u)), pp_ai(8), pp_ai(0x80016E40u)));
        if (pp_ld_u32(0x80042688u) != 0)
            {
                return pp_ld_u32(pp_ld_u32(0x80042688u) + 0 /*LookupEntry.value*/);
            }
        return 0;
    }
}

PPRet pp_thunk_dataGetKeymap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_dataGetKeymap((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataGetKeymap = { "dataGetKeymap", 0x80016EE0u, "i", 'i', 32, pp_thunk_dataGetKeymap, 'g' };
