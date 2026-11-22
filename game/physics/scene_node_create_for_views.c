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
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef scene_node_create
s32 scene_node_create(s32 id, u32 object, s16 parent, s32 flags);
#undef scene_node_create_for_views   /* rom_calls.h names the callers' macro; this file defines the function */

s32 scene_node_create_for_views(s32 parent, s32 model, s16 view, s32 mask, s32 flags);

s32 scene_node_create_for_views(s32 parent, s32 model, s16 view, s32 mask, s32 flags)
{
    s16 mask16 = (s16)mask;

    return scene_node_create(parent, model, (s32)mask16, ((view << 8) ^ 3840) | flags);
}

PPRet pp_thunk_scene_node_create_for_views(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)scene_node_create_for_views((s32)a[0].v.i, (s32)a[1].v.i, (s16)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_create_for_views = { "scene_node_create_for_views", 0x800AB70Cu, "iiiii", 'i', 32, pp_thunk_scene_node_create_for_views, 'o' };
