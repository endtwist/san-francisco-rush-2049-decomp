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

s16 pp_scene_find_by_name(u32 a);

s16 pp_scene_find_by_name(u32 a)
{
    {
        s32 i;
        u32 e = 0x8012E700u;
        for (i = 0; i < pp_ld_s32(0x80156990u); i++, ({ u32 _o = e; e += 68u; _o; }))
            {
                if ((s32)pp_call_i(0x8008AD04u, "ii", "strcmp", 2, pp_ai(a), pp_ai(pp_ld_u32(0x801161F4u + (u32)(pp_ld_u16(e + 20 /*.key*/) >> 10) * 8u + 0 /*.base*/) + (u32)((pp_ld_u16(e + 20 /*.key*/) & 1023) * 88) * 1u)) == 0)
                    {
                        return (s16)i;
                    }
            }
        return -1;
    }
}

PPRet pp_thunk_scene_find_by_name(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_scene_find_by_name(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scene_find_by_name = { "scene_find_by_name", 0x800A7C9Cu, "i", 'i', 16, pp_thunk_scene_find_by_name, 'g' };
