/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BA61C
 *   ROM addr : 0x800BA61C   size: 424 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800BA61C.c (byte-matched; lock src/blob/func_800BA61C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BA61C.c (see docs/058). */
#include "pp_rt.h"

s16 pp_func_800BA61C(s16 arg0);

/* NOTE: func_800BA61C.best: ROM stack slot 18(sp) of the 56-byte frame (data/romslots.txt, verified in retail code) */

/* func_800BA61C @ 0x800BA61C: mechanically ported by port.py */
s16 pp_func_800BA61C(s16 arg0)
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
        pp_st_f32(((_fp + 8) + (u32)(0) * 4u), pp_ld_f32(((0x80151CE8u + (u32)(arg0) * 80u) + 24 /*Obj80.dirx*/)));
        pp_st_f32(((_fp + 8) + (u32)(1) * 4u), pp_ld_f32(((0x80151CE8u + (u32)(arg0) * 80u) + 32 /*Obj80.dirz*/)));
        (minDist = (f32)(0x1.5af1d80000000p+66f));
        for (((i = (s16)(((s16)((-1))))), (j = (s16)(((s16)(0))))); (((s32)(i)) < ((s32)(pp_ld_u16(0x801407F0u)))); ((j++), (i++)))
            {
                if ((((s32)(j)) == ((s32)(pp_ld_u16(0x801407F0u)))))
                    {
                        (j = (s16)(((s16)(0))));
                    }
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (((f32)(((s32)(pp_ld_s16(((pp_ld_u32(0x801407F4u) + (u32)(j) * 6u) + 0 /*PathPt.x*/)))))) - pp_ld_f32(((0x80151CE8u + (u32)(arg0) * 80u) + 12 /*Obj80.x*/))));
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (((f32)(((s32)(pp_ld_s16(((pp_ld_u32(0x801407F4u) + (u32)(j) * 6u) + 4 /*PathPt.z*/)))))) - pp_ld_f32(((0x80151CE8u + (u32)(arg0) * 80u) + 20 /*Obj80.z*/))));
                (dist = (f32)(((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))))));
                if ((((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 8) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 8) + (u32)(1) * 4u)))) < 0x0.0p+0f))
                    {
                        (side = (s16)(((s16)((-1)))));
                    }
                else
                    {
                        (side = (s16)(((s16)(1))));
                    }
                if ((dist < minDist))
                    {
                        (minDist = (f32)(dist));
                        pp_st_s16((_fp_rom + 18), j);
                    }
                if (((((((s32)(i)) >= 0) && (dist <= ((f32)(pp_ld_s32(((0x80151CE8u + (u32)(arg0) * 80u) + 36 /*Obj80.radius*/)))))) && (prevDist <= ((f32)(pp_ld_s32(((0x80151CE8u + (u32)(arg0) * 80u) + 36 /*Obj80.radius*/)))))) && (((s32)(side)) != ((s32)(prevSide)))))
                    {
                        break;
                    }
                (prevDist = (f32)(dist));
                (prevSide = (s16)(side));
            }
        if ((((s32)(i)) == ((s32)(pp_ld_u16(0x801407F0u)))))
            {
                return pp_ld_s16((_fp_rom + 18));
            }
        return j;
    }
}

PPRet pp_thunk_func_800BA61C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800BA61C((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BA61C = { "func_800BA61C", 0x800BA61Cu, "i", 'i', 16, pp_thunk_func_800BA61C, 'g' };
