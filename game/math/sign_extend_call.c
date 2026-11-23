/*
 * sign_extend_call — scene_node_create with the index sign-extended to 16 bits.
 *
 * Calls scene_node_create(value, data, (s16)index, flags) and returns its result.
 * It exists because the ROM passes the third argument through a 16-bit sign
 * extension.
 *
 * ROM: 0x8008E398 (40 bytes)
 * Native: no state of its own: the node id, the transform and the flags go to scene_node_create (a direct call) unchanged apart from the index's sign extension.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);   /* render/scene_node_create.c */

s32 pp_sign_extend_call(s32 id, Xform *object, s32 index, u32 flags);

/* Calls scene_node_create(id, object, index, flags) with the index sign-extended from 16 bits and returns its result. */
s32 pp_sign_extend_call(s32 id, Xform *object, s32 index, u32 flags)
{
    return scene_node_create(id, object, (s16)index, (s32)flags);
}

PPRet pp_thunk_sign_extend_call(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sign_extend_call((s32)a[0].v.i, (Xform *)nat_map_host(a[1].v.i), (s32)a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_sign_extend_call = { "sign_extend_call", 0x8008E398u, "iiii", 'i', 32, pp_thunk_sign_extend_call, 'o' };
