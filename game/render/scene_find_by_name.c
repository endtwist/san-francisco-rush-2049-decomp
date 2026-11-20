/*
 * scene_find_by_name — finds the scene node whose model name matches a string.
 *
 * Scans the live scene nodes (count at 0x80156990, 68-byte records at
 * 0x8012E700) and compares the given string, with strcmp, against the model
 * name that each node's key (+20) selects in the model tables at 0x801161F4
 * (table = key >> 10, entry = key & 0x3FF). Returns the index of the first
 * match, or -1 when none matches.
 *
 * ROM: 0x800A7C9C (208 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"
#include "rom_calls.h"
#undef scene_find_by_name   /* rom_calls.h names the registry call; this file defines the function */

s16 scene_find_by_name(const char *name);

/* The first live node whose model record (88 bytes, in the table the node's id selects: id >> 10, record id & 1023) starts with the
 * given name. The model records are resource data: the comparison is the host strcmp, called with the record's address word. */
s16 scene_find_by_name(const char *name)
{
    s32 i;

    for (i = 0; i < SCENE_NODE_COUNT; i++) {
        u16 id = SCENE_NODE(i).id;
        const model_tabs_t *tab = &NAT_AT(model_tabs, id >> 10);
        u32 record = (tab->ptr ? nat_map_n64(tab->ptr) : 0) + (u32)(id & 1023) * 88u;

        if (rom_strcmp(nat_map_n64(name), record) == 0)
            return (s16)i;
    }
    return -1;
}

PPRet pp_thunk_scene_find_by_name(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)scene_find_by_name((const char *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_scene_find_by_name = { "scene_find_by_name", 0x800A7C9Cu, "i", 'i', 16, pp_thunk_scene_find_by_name, 'g' };
