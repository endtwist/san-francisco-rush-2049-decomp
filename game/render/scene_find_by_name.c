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
#include "native/loaders/nl_objs.h"
#include "scene_native.h"

s16 scene_find_by_name(const char *name);

/* The first 24 bytes of a model record as the resource holds them (big-endian words): the name of 13 to 16 characters runs on into the format word,
 * and the comparison goes on into the radius when a name has no end there. */
static void model_head_bytes(const NlModel *m, char out[25])
{
    u32 fmt = m->fmt;
    f32 radius = m->radius;
    u32 radius_bits;
    s32 i;

    memcpy(&radius_bits, &radius, sizeof radius_bits);
    memcpy(out, m->name, 12);
    for (i = 0; i < 4; i++) {
        out[12 + i] = (char)(fmt >> (24 - 8 * i));
        out[16 + i] = (char)(radius_bits >> (24 - 8 * i));
    }
    out[20] = (char)(m->unk_14 >> 8);
    out[21] = (char)m->unk_14;
    out[22] = (char)((u16)m->nlevels >> 8);
    out[23] = (char)m->nlevels;
    out[24] = '\0';
}

/* The first live node whose model record (88 bytes, in the table the node's id selects: id >> 10, record id & 1023) starts with the given name.
 * A table with no records loaded (NULL) matches nothing. */
s16 scene_find_by_name(const char *name)
{
    s32 i;

    for (i = 0; i < SCENE_NODE_COUNT; i++) {
        u16 id = SCENE_NODE(i).id;
        const model_tabs_t *tab = &NAT_AT(model_tabs, id >> 10);
        char head[25];

        if (tab->ptr == NULL)
            continue;
        model_head_bytes(&tab->ptr[id & 1023], head);
        if (strcmp(name, head) == 0)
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
