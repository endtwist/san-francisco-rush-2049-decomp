/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_branch_remap
 *   ROM addr : 0x800D3430   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/dot_entry_dispatch/group.c (byte-matched; lock src/blob/groups/dot_entry_dispatch/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_branch_remap.c (see docs/058). */
#include "pp_rt.h"

s32 pp_race_branch_remap(s32 index, s32 value, u32 out_index, u32 out_value, s32 flags);

/* race_branch_remap @ 0x800D3430: mechanically ported by port.py */
s32 pp_race_branch_remap(s32 index, s32 value, u32 out_index, u32 out_value, s32 flags)
{
    {
        if (flags && pp_ld_u8(pp_ld_u32(0x801407FCu) + (u32)index * 16u + 0 /*.present*/))
            {
                pp_st_s32(out_index, index);
                pp_st_s32(out_value, value);
                return 1;
            }
        return (s32)pp_call_i(0x800D2FA8u, "iiiiii", "race_branch_map", 6, pp_ai((u32)index), pp_ai((u32)value), pp_ai(out_index), pp_ai(out_value), pp_ai((u32)flags), pp_ai(0));
    }
}

PPRet pp_thunk_race_branch_remap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_race_branch_remap((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_race_branch_remap = { "race_branch_remap", 0x800D3430u, "iiiii", 'i', 32, pp_thunk_race_branch_remap, 'g' };
