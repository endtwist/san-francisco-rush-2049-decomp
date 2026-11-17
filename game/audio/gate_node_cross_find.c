/*
 * gate_node_cross_find — finds where a route's points switch side of a section.
 *
 * Arguments: a section of cp_hdr (80-byte record: position x/z at +12/+20,
 * direction dx/dz at +24/+32, squared range at +36) and a route index. Returns
 * -1 if the route index is not below the count of map_net (0x801407F0). A route
 * record (16 bytes) of type 2 yields 0 for section 0 and -1 otherwise. For
 * other routes it walks the route's 6-byte points: among the points within the
 * squared range of the section it takes the side of each (sign of the dot
 * product with the direction) and returns the index of the first in-range point
 * whose side differs from the first in-range point's, or -1 if none does.
 *
 * ROM: 0x800BA46C (432 bytes)
 */
#include "pp_rt.h"

s32 pp_gate_node_cross_find(s16 who, s16 route);

s32 pp_gate_node_cross_find(s16 who, s16 route)
{
    PP_FRAME(_fp, 16);
    {
        s16 i;
        s16 prev;
        s16 side;
        s16 first;
        u32 r;
        first = 1;
        if (route >= pp_ld_u8(0x801407F0u + 8 /*.count*/))
            {
                return -1;
            }
        r = pp_ld_u32(0x801407F0u + 12 /*.routes*/) + (u32)route * 16u * 1u;
        if (pp_ld_u8(r + 0 /*.type*/) == 2)
            {
                if (who == 0)
                    {
                        return 0;
                    }
                return -1;
            }
        pp_st_f32(_fp + 8 + 0 * 4u, pp_ld_f32(0x80151CE8u + (u32)who * 80u + 24 /*.dx*/));
        pp_st_f32(_fp + 8 + 1 * 4u, pp_ld_f32(0x80151CE8u + (u32)who * 80u + 32 /*.dz*/));
        for (i = 0; i < pp_ld_u16(r + 10 /*.num*/); i++)
            {
                pp_st_f32(_fp + 0 + 0 * 4u, (f32)(s32)pp_ld_s16(pp_ld_u32(r + 12 /*.pts*/) + (u32)i * 6u + 0 /*.x*/) - pp_ld_f32(0x80151CE8u + (u32)who * 80u + 12 /*.x*/));
                pp_st_f32(_fp + 0 + 1 * 4u, (f32)(s32)pp_ld_s16(pp_ld_u32(r + 12 /*.pts*/) + (u32)i * 6u + 4 /*.z*/) - pp_ld_f32(0x80151CE8u + (u32)who * 80u + 20 /*.z*/));
                if (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(_fp + 0 + 1 * 4u) <= (f32)pp_ld_s32(0x80151CE8u + (u32)who * 80u + 36 /*.range*/))
                    {
                        if (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 8 + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(_fp + 8 + 1 * 4u) < 0.0f)
                            {
                                side = -1;
                            }
                        else
                            {
                                side = 1;
                            }
                        if (first)
                            {
                                prev = side;
                                first = 0;
                            }
                        else
                            if (prev != side)
                                {
                                    return i;
                                }
                    }
            }
        return -1;
    }
}

PPRet pp_thunk_gate_node_cross_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_gate_node_cross_find((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_gate_node_cross_find = { "gate_node_cross_find", 0x800BA46Cu, "ii", 'i', 32, pp_thunk_gate_node_cross_find, 'g' };
