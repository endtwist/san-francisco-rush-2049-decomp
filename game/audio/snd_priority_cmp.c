/*
 * snd_priority_cmp — comparator of the sound priority tree.
 *
 * Each argument is a tree node; its object pointer (+8) points to a sound node
 * whose priority is at +28. Returns the first priority minus the second.
 *
 * ROM: 0x8009539C (24 bytes)
 */
#include "pp_rt.h"

s32 pp_snd_priority_cmp(u32 arg0, u32 arg1);

s32 pp_snd_priority_cmp(u32 arg0, u32 arg1)
{
    {
        return pp_ld_s32(pp_ld_u32(arg0 + 8 * 1u) + 28 * 1u) - pp_ld_s32(pp_ld_u32(arg1 + 8 * 1u) + 28 * 1u);
    }
}

PPRet pp_thunk_snd_priority_cmp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_priority_cmp(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_priority_cmp = { "snd_priority_cmp", 0x8009539Cu, "ii", 'i', 32, pp_thunk_snd_priority_cmp, 'g' };
