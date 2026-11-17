/*
 * gate_route_cross_find — finds the point of a path where a gate crosses it.
 *
 * Like gate_road_cross_find, but it walks a path's 8-byte points (set "path" at
 * 0x8012E5E8 + 8 * path) instead of the road points. The gate record is 80
 * bytes at 0x80151CE8 (direction at +24 and +32, radius at +36). It returns the
 * first point that, with its predecessor, is within the radius and on the other
 * side of the gate; failing that, the nearest point seen. The best index is
 * kept in a stack slot of the ROM's 56-byte frame, which the port reproduces.
 *
 * ROM: 0x800BA2B8 (436 bytes)
 */
#include "pp_rt.h"

s16 pp_gate_route_cross_find(s16 gate, s16 path);

/* NOTE: gate_route_cross_find.closest: ROM stack slot 18(sp) of the 56-byte frame (data/romslots.txt, verified in retail code) */

/* gate_route_cross_find @ 0x800BA2B8 */
s16 pp_gate_route_cross_find(s16 gate, s16 path)
{
    PP_FRAME(_fp, 72);
    u32 _fp_rom = _fp + 16;   /* the ROM's 56-byte frame (data/romslots.txt) */
    {
        f32 best;
        f32 lastDist;
        f32 dist;
        f32 dot;
        s16 n;
        s16 lastSign;
        s16 i;
        s16 sign;
        pp_st_f32(_fp + 8 + 0 * 4u, pp_ld_f32(0x80151CE8u + (u32)gate * 80u + 24 /*Gate.dir*/ + 0 * 4u));
        pp_st_f32(_fp + 8 + 1 * 4u, pp_ld_f32(0x80151CE8u + (u32)gate * 80u + 24 /*Gate.dir*/ + 2 * 4u));
        best = 1.0e20f;
        for (n = -1, i = 0; n < pp_ld_u16(0x8012E5E8u + (u32)path * 8u + 0 /*PathDesc.count*/); i++, n++)
            {
                if (i == pp_ld_u16(0x8012E5E8u + (u32)path * 8u + 0 /*PathDesc.count*/))
                    {
                        i = 0;
                    }
                pp_st_f32(_fp + 0 + 0 * 4u, (f32)(s32)pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)path * 8u + 4 /*PathDesc.points*/) + (u32)i * 8u + 0 /*PathPoint.x*/) - pp_ld_f32(0x80151CE8u + (u32)gate * 80u + 12 /*Gate.pos*/ + 0 * 4u));
                pp_st_f32(_fp + 0 + 1 * 4u, (f32)(s32)pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)path * 8u + 4 /*PathDesc.points*/) + (u32)i * 8u + 4 /*PathPoint.z*/) - pp_ld_f32(0x80151CE8u + (u32)gate * 80u + 12 /*Gate.pos*/ + 2 * 4u));
                dist = pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(_fp + 0 + 1 * 4u);
                if (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 8 + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(_fp + 8 + 1 * 4u) < 0.0f)
                    {
                        sign = -1;
                    }
                else
                    {
                        sign = 1;
                    }
                if (dist < best)
                    {
                        best = dist;
                        pp_st_s16(_fp_rom + 18, i);
                    }
                if (n >= 0 && dist <= (f32)pp_ld_s32(0x80151CE8u + (u32)gate * 80u + 36 /*Gate.radius*/) && lastDist <= (f32)pp_ld_s32(0x80151CE8u + (u32)gate * 80u + 36 /*Gate.radius*/) && sign != lastSign)
                    {
                        break;
                    }
                lastDist = dist;
                lastSign = sign;
            }
        if (n == pp_ld_u16(0x8012E5E8u + (u32)path * 8u + 0 /*PathDesc.count*/))
            {
                return pp_ld_s16(_fp_rom + 18);
            }
        return i;
    }
}

PPRet pp_thunk_gate_route_cross_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_gate_route_cross_find((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_gate_route_cross_find = { "gate_route_cross_find", 0x800BA2B8u, "ii", 'i', 16, pp_thunk_gate_route_cross_find, 'g' };
