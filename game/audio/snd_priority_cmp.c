/*
 * snd_priority_cmp — comparator of the sound priority tree.
 *
 * Each argument is a tree node; its object pointer (+8) points to a sound node
 * whose priority is at +28. Returns the first priority minus the second.
 *
 * ROM: 0x8009539C (24 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

s32 pp_snd_priority_cmp(heap_800992AC_960 *arg0, heap_800992AC_960 *arg1);

s32 pp_snd_priority_cmp(heap_800992AC_960 *arg0, heap_800992AC_960 *arg1)
{
    return arg0->sound->priority - arg1->sound->priority;
}

PPRet pp_thunk_snd_priority_cmp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_priority_cmp((heap_800992AC_960 *)nat_obj_at(NAT_SID_heap_800992AC_960, a[0].v.i),
                                   (heap_800992AC_960 *)nat_obj_at(NAT_SID_heap_800992AC_960, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_snd_priority_cmp = { "snd_priority_cmp", 0x8009539Cu, "ii", 'i', 32, pp_thunk_snd_priority_cmp, 'g' };
