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

void pp_s3d_running_emitter_add(u32 object, f32 distance);

void pp_s3d_running_emitter_add(u32 object, f32 distance)
{
    {
        s32 i;
        u32 group;
        u32 current;
        u32 previous;
        for (i = 0; i < pp_ld_u8(0x8004FF20u); i++)
            {
                if (pp_ld_u32(0x8004FDA0u + (u32)i * 12u + 0 /*EmitGroup.identifier*/) == pp_ld_u32(object + 56 /*EmitObject.group38*/))
                    break;
            }
        group = 0x8004FDA0u + (u32)i * 12u;
        if (i == pp_ld_u8(0x8004FF20u))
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
            pp_st_u32(group + 8 /*EmitGroup.small*/, 0x800502B0u + pp_ld_u8(0x80050430u) * 12u);
        else
            pp_st_u32(previous + 0 /*SmallNode.next*/, 0x800502B0u + pp_ld_u8(0x80050430u) * 12u);
        pp_st_u32(0x800502B0u + pp_ld_u8(0x80050430u) * 12u + 0 /*SmallNode.next*/, current);
        pp_st_f32(0x800502B0u + pp_ld_u8(0x80050430u) * 12u + 4 /*SmallNode.distance*/, distance);
        pp_st_u32(0x800502B0u + pp_ld_u8(0x80050430u) * 12u + 8 /*SmallNode.object*/, object);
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
