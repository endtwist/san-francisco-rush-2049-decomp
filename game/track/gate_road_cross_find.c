/*
 * gate_road_cross_find — finds the path point where a gate crosses the road.
 *
 * arg0 selects an 80-byte gate record at 0x80151CE8 (position +12, +20,
 * direction +24, +32, radius +36). It walks the closed loop of path points
 * (0x801407F4, 6 bytes each, count at 0x801407F0), computing the squared
 * horizontal distance to the gate and which side of the gate's direction each
 * point is on. It returns the index of the first point that, with its
 * predecessor, is within the radius and on the other side; if no crossing is
 * found it returns the index of the nearest point it saw. The best index is
 * kept in a stack slot of the ROM's 56-byte frame, which the port reproduces.
 *
 * ROM: 0x800BA61C (424 bytes)
 */
#include "pp_rt.h"

s16 pp_gate_road_cross_find(s16 arg0);

/* NOTE: gate_road_cross_find.best: ROM stack slot 18(sp) of the 56-byte frame (data/romslots.txt, verified in retail code) */

/* gate_road_cross_find @ 0x800BA61C */
s16 pp_gate_road_cross_find(s16 arg0)
{
    PP_FRAME(_fp, 72);
    u32 _fp_rom = _fp + 16;   /* the ROM's 56-byte frame (data/romslots.txt) */
    {
        f32 unused0;
        f32 prevDist;
        f32 minDist;
        f32 dist;
        s16 unused1;
        s16 prevSide;
        s16 side;
        s16 i;
        s16 j;
        pp_st_f32(_fp + 8 + 0 * 4u, pp_ld_f32(0x80151CE8u + (u32)arg0 * 80u + 24 /*Obj80.dirx*/));
        pp_st_f32(_fp + 8 + 1 * 4u, pp_ld_f32(0x80151CE8u + (u32)arg0 * 80u + 32 /*Obj80.dirz*/));
        minDist = 1.0e20f;
        for (i = -1, j = 0; i < pp_ld_u16(0x801407F0u); j++, i++)
            {
                if (j == pp_ld_u16(0x801407F0u))
                    {
                        j = 0;
                    }
                pp_st_f32(_fp + 0 + 0 * 4u, (f32)(s32)pp_ld_s16(pp_ld_u32(0x801407F4u) + (u32)j * 6u + 0 /*PathPt.x*/) - pp_ld_f32(0x80151CE8u + (u32)arg0 * 80u + 12 /*Obj80.x*/));
                pp_st_f32(_fp + 0 + 1 * 4u, (f32)(s32)pp_ld_s16(pp_ld_u32(0x801407F4u) + (u32)j * 6u + 4 /*PathPt.z*/) - pp_ld_f32(0x80151CE8u + (u32)arg0 * 80u + 20 /*Obj80.z*/));
                dist = pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(_fp + 0 + 1 * 4u);
                if (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 8 + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(_fp + 8 + 1 * 4u) < 0.0f)
                    {
                        side = -1;
                    }
                else
                    {
                        side = 1;
                    }
                if (dist < minDist)
                    {
                        minDist = dist;
                        pp_st_s16(_fp_rom + 18, j);
                    }
                if (i >= 0 && dist <= (f32)pp_ld_s32(0x80151CE8u + (u32)arg0 * 80u + 36 /*Obj80.radius*/) && prevDist <= (f32)pp_ld_s32(0x80151CE8u + (u32)arg0 * 80u + 36 /*Obj80.radius*/) && side != prevSide)
                    {
                        break;
                    }
                prevDist = dist;
                prevSide = side;
            }
        if (i == pp_ld_u16(0x801407F0u))
            {
                return pp_ld_s16(_fp_rom + 18);
            }
        return j;
    }
}

PPRet pp_thunk_gate_road_cross_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_gate_road_cross_find((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_gate_road_cross_find = { "gate_road_cross_find", 0x800BA61Cu, "i", 'i', 16, pp_thunk_gate_road_cross_find, 'g' };
