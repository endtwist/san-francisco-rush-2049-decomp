/*
 * scene_node_create_for_views — thin wrapper that creates a scene node and returns its
 * handle.
 *
 * Calls scene_node_create(arg0, arg1, (s16)arg3, ((arg2 << 8) ^ 0xF00) |
 * arg4) and returns the result; the ROM leaves the callee's return value
 * in v0. The only caller is the car-select stat bar code, which uses the
 * returned handle as the bars' header object. The name is the original's;
 * nothing here computes engine rpm.
 *
 * ROM: 0x800AB70C (68 bytes)
 */
#include "pp_rt.h"

s32 pp_scene_node_create_for_views(s32 arg0, s32 arg1, s16 arg2, s32 arg3, s32 arg4);


s32 pp_scene_node_create_for_views(s32 arg0, s32 arg1, s16 arg2, s32 arg3, s32 arg4)
{
    {
        s16 x;
        x = (s16)arg3;
        return (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai((u32)arg0), pp_ai((u32)arg1), pp_ai((u32)(s32)x), pp_ai((u32)(((arg2 << 8) ^ 3840) | arg4)));
    }
}

PPRet pp_thunk_scene_node_create_for_views(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_scene_node_create_for_views((s32)a[0].v.i, (s32)a[1].v.i, (s16)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_create_for_views = { "scene_node_create_for_views", 0x800AB70Cu, "iiiii", 'i', 32, pp_thunk_scene_node_create_for_views, 'o' };
