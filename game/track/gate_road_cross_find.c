/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : gate_road_cross_find
 *   ROM addr : 0x800BA61C   size: 424 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800BA61C.c (byte-matched; lock src/blob/func_800BA61C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/gate_road_cross_find.c (see docs/058). */
#include "pp_rt.h"

s16 pp_gate_road_cross_find(s16 arg0);

/* NOTE: gate_road_cross_find.best: ROM stack slot 18(sp) of the 56-byte frame (data/romslots.txt, verified in retail code) */

/* gate_road_cross_find @ 0x800BA61C: mechanically ported by port.py */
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
