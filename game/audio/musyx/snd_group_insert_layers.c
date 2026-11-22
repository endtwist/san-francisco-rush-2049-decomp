/*
 * snd_group_insert_layers — MusyX: registers a group's layer tables.
 *
 * For each id in the 0xFFFF-terminated list `ids`, finds the layer in the
 * resource pool `resources` and calls dataInsertLayer() with its data and
 * entry count.
 *
 * ROM: 0x80015058 (112 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"
const u8 *pp_snd_pool_find_layer(u16 id, const u8 *resource);
s32 pp_dataInsertLayer(u16 id, u32 payload, u16 parameter);

void pp_snd_group_insert_layers(const u8 *ids, const u8 *resources);

void pp_snd_group_insert_layers(const u8 *ids, const u8 *resources)
{
    u16 id;
    const u8 *entry;
    while ((id = mxr_be16(ids)) != 65535) {
        entry = pp_snd_pool_find_layer(id, resources);
        if (entry != NULL) {
            pp_dataInsertLayer(id, nat_map_n64(entry + 12), mxr_be16(entry + 10));
        }
        ids += 2;
    }
}

PPRet pp_thunk_snd_group_insert_layers(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_insert_layers(mxr_ptr(a[0].v.i), mxr_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_snd_group_insert_layers = { "snd_group_insert_layers", 0x80015058u, "ii", 'v', 32, pp_thunk_snd_group_insert_layers, 'g' };
