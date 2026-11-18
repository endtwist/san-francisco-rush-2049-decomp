/*
 * s3d_running_emitter_add — MusyX 3D sound: records a playing emitter in its
 * group.
 *
 * Finds or creates the group for the emitter's group id (up to 32 groups,
 * records from 0x8004FDA0) and inserts a 12-byte node {next, value, emitter}
 * into the group's running list, which is kept in ascending order of the
 * value passed (the emitter's volume). Nodes come from the array at
 * 0x800502B0, counted at 0x80050430.
 *
 * ROM: 0x8001D944 (304 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_s3d_running_emitter_add(u32 object, f32 distance);

void pp_s3d_running_emitter_add(u32 object, f32 distance)
{
    {
        s32 i;
        u32 group;
        u32 current;
        u32 previous;
        for (i = 0; i < LD(s3d.group_count); i++)
            {
                if (LD(arr_8004FDA0, i, identifier) == pp_ld_u32(object + 56 /*EmitObject.group38*/))
                    break;
            }
        group = 0x8004FDA0u + (u32)i * 12u;
        if (i == LD(s3d.group_count))
            {
                pp_st_u32(group + 4 /*EmitGroup.large*/, 0);
                pp_st_u32(group + 8 /*EmitGroup.small*/, 0);
                pp_st_u32(group + 0 /*EmitGroup.identifier*/, pp_ld_u32(object + 56 /*EmitObject.group38*/));
                ({ u32 _t1 = 0x8004FF20u; u8 _o = pp_ld_u8(_t1); u8 _n = (u8)(_o + 1); pp_st_u8(_t1, _n); _n; });
            }
        previous = 0;
        current = pp_ld_u32(group + 8 /*EmitGroup.small*/);
        while (current != 0)
            {
                if (distance < pp_ld_f32(current + 4 /*SmallNode.distance*/))
                    break;
                previous = current;
                current = pp_ld_u32(current + 0 /*SmallNode.next*/);
            }
        if (previous == 0)
            pp_st_u32(group + 8 /*EmitGroup.small*/, 0x800502B0u + LD(s3d.running_entry_count) * 12u);
        else
            pp_st_u32(previous + 0 /*SmallNode.next*/, 0x800502B0u + LD(s3d.running_entry_count) * 12u);
        ST(arr_800502B0, LD(s3d.running_entry_count), next, current);
        ST(arr_800502B0, LD(s3d.running_entry_count), distance, distance);
        ST(arr_800502B0, LD(s3d.running_entry_count), object, object);
        ({ u32 _t2 = 0x80050430u; u8 _o = pp_ld_u8(_t2); u8 _n = (u8)(_o + 1); pp_st_u8(_t2, _n); _n; });
    }
}

PPRet pp_thunk_s3d_running_emitter_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3d_running_emitter_add(a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_s3d_running_emitter_add = { "s3d_running_emitter_add", 0x8001D944u, "if", 'v', 32, pp_thunk_s3d_running_emitter_add, 'g' };
