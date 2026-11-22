/*
 * snd_group_insert_macros — MusyX: registers a group's SoundMacros.
 *
 * For each id in the 0xFFFF-terminated list `ids`, finds the macro in the
 * resource pool `resources` and calls dataInsertMacro() with its data.
 *
 * ROM: 0x80014F14 (108 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"
const u8 *pp_snd_pool_find_macro(u16 id, const u8 *resource);
s32 pp_dataInsertMacro(u16 id, u32 payload);

void pp_snd_group_insert_macros(const u8 *ids, const u8 *resources);

void pp_snd_group_insert_macros(const u8 *ids, const u8 *resources)
{
    u16 id;
    const u8 *entry;
    while ((id = mxr_be16(ids)) != 65535) {
        entry = pp_snd_pool_find_macro(id, resources);
        if (entry != NULL) {
            pp_dataInsertMacro(id, nat_map_n64(entry + 8));
        }
        ids += 2;
    }
}

PPRet pp_thunk_snd_group_insert_macros(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_insert_macros(mxr_ptr(a[0].v.i), mxr_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_snd_group_insert_macros = { "snd_group_insert_macros", 0x80014F14u, "ii", 'v', 32, pp_thunk_snd_group_insert_macros, 'g' };
