/*
 * s3d_starting_emitter_add — MusyX 3D sound: queues an emitter to be
 * started.
 *
 * Finds or creates the emitter's group (at most 32) and inserts a 28-byte
 * node {next, value, four parameters, emitter} into the group's start queue,
 * loudest value first. Nodes come from the array at 0x8004FF28 (at most 32).
 * Returns 1, or 0 if the groups or nodes are full.
 *
 * ROM: 0x8001DA74 (404 bytes)
 */
#include "pp_rt.h"

s32 pp_s3d_starting_emitter_add(u32 object, f32 distance, f32 first, f32 second, f32 third, f32 fourth);

s32 pp_s3d_starting_emitter_add(u32 object, f32 distance, f32 first, f32 second, f32 third, f32 fourth)
{
    {
        s32 i;
        u32 group;
        u32 current;
        u32 head;
        u32 next;
        u32 node;
        for (i = 0; i < pp_ld_u8(0x8004FF20u); i++)
            {
                if (pp_ld_u32(0x8004FDA0u + (u32)i * 12u + 0 /*EmitGroup.identifier*/) == pp_ld_u32(object + 56 /*EmitObject.group38*/))
                    break;
            }
        if (i == pp_ld_u8(0x8004FF20u))
            {
                if (pp_ld_u8(0x8004FF20u) == 32)
                    return 0;
                group = 0x8004FDA0u + (u32)i * 12u;
                pp_st_u32(group + 4 /*EmitGroup.large*/, 0);
                pp_st_u32(group + 8 /*EmitGroup.small*/, 0);
                pp_st_u32(group + 0 /*EmitGroup.identifier*/, pp_ld_u32(object + 56 /*EmitObject.group38*/));
                ({ u32 _t1 = 0x8004FF20u; u8 _o = pp_ld_u8(_t1); u8 _n = (u8)(_o + 1); pp_st_u8(_t1, _n); _n; });
            }
        if (pp_ld_u8(0x800502A8u) == 32)
            return 0;
        group = 0x8004FDA0u + (u32)i * 12u;
        head = pp_ld_u32(group + 4 /*EmitGroup.large*/);
        current = head;
        if (head != 0)
            {
                next = pp_ld_u32(current + 0 /*LargeNode.next*/);
                while (next != 0)
                    {
                        if (pp_ld_f32(current + 4 /*LargeNode.distance*/) < distance)
                            break;
                        current = next;
                        next = pp_ld_u32(current + 0 /*LargeNode.next*/);
                    }
                node = 0x8004FF28u + pp_ld_u8(0x800502A8u) * 28u;
                pp_st_u32(node + 0 /*LargeNode.next*/, next);
                pp_st_u32(current + 0 /*LargeNode.next*/, node);
            }
        else
            {
                node = 0x8004FF28u + pp_ld_u8(0x800502A8u) * 28u;
                pp_st_u32(node + 0 /*LargeNode.next*/, head);
                pp_st_u32(group + 4 /*EmitGroup.large*/, node);
            }
        node = 0x8004FF28u + pp_ld_u8(0x800502A8u) * 28u;
        pp_st_f32(node + 4 /*LargeNode.distance*/, distance);
        pp_st_f32(node + 8 /*LargeNode.first*/, first);
        pp_st_f32(node + 12 /*LargeNode.second*/, second);
        pp_st_f32(node + 16 /*LargeNode.third*/, third);
        pp_st_f32(node + 20 /*LargeNode.fourth*/, fourth);
        pp_st_u32(node + 24 /*LargeNode.object*/, object);
        ({ u32 _t2 = 0x800502A8u; u8 _o = pp_ld_u8(_t2); u8 _n = (u8)(_o + 1); pp_st_u8(_t2, _n); _n; });
        return 1;
    }
}

PPRet pp_thunk_s3d_starting_emitter_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_s3d_starting_emitter_add(a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f);
    return r;
}
const PPPortInfo pp_info_s3d_starting_emitter_add = { "s3d_starting_emitter_add", 0x8001DA74u, "ifffff", 'i', 32, pp_thunk_s3d_starting_emitter_add, 'g' };
