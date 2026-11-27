/*
 * camera_scene_trigger_update -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the callback object is the heap record behind the first argument and the player
 * index is the halfword the second argument points at.
 */
#include "../tools/native/harness/nat_thunk.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "camera_native.h"

s32 camera_scene_trigger_update(AnimObj *cam, s16 player, s32 arg2, s32 arg3);

static PPRet dc_thunk_camera_scene_trigger_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)camera_scene_trigger_update((AnimObj *)nat_obj_at(NAT_SID_AnimObj, a[0].v.i), (s16)nt_rd16(a[1].v.i), (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo dc_info_camera_scene_trigger_update = { "camera_scene_trigger_update", 0x8010C2E4u, "iiii", 'i', 32, dc_thunk_camera_scene_trigger_update, 'g' };
