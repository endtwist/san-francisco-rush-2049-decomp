/*
 * pp_anim_path_reset -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The animated object is a record of the camera list that no global block is made of: the entry makes the object at its address (nat_obj_at: its control
 * record, scene header and keys follow through the typed pointers).
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"

void pp_anim_path_reset(s32 idx, AnimObj *cam);

static PPRet dc_thunk_pp_anim_path_reset(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    pp_anim_path_reset((s32)a[0].v.i, (AnimObj *)nat_obj_at(NAT_SID_AnimObj, a[1].v.i));
    return r;
}
const PPPortInfo dc_info_pp_anim_path_reset = { "anim_path_reset", 0x800C085Cu, "ii", 'v', 32, dc_thunk_pp_anim_path_reset, 'g' };
