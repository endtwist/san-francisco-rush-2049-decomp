/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BA2B8
 *   ROM addr : 0x800BA2B8   size: 436 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BA2B8.c (byte-matched; lock src/blob/func_800BA2B8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BA2B8.c (see docs/058). */
#include "pp_rt.h"

s16 pp_func_800BA2B8(s16 gate, s16 path);

/* NOTE: func_800BA2B8.closest: ROM stack slot 18(sp) of the 56-byte frame (data/romslots.txt, verified in retail code) */

/* func_800BA2B8 @ 0x800BA2B8: mechanically ported by port.py */
s16 pp_func_800BA2B8(s16 gate, s16 path)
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
        pp_st_f32(((_fp + 8) + (u32)(0) * 4u), pp_ld_f32((((0x80151CE8u + (u32)(gate) * 80u) + 24 /*Gate.dir*/) + (u32)(0) * 4u)));
        pp_st_f32(((_fp + 8) + (u32)(1) * 4u), pp_ld_f32((((0x80151CE8u + (u32)(gate) * 80u) + 24 /*Gate.dir*/) + (u32)(2) * 4u)));
        (best = (f32)(0x1.5af1d80000000p+66f));
        for (((n = (s16)(((s16)((-1))))), (i = (s16)(((s16)(0))))); (((s32)(n)) < ((s32)(pp_ld_u16(((0x8012E5E8u + (u32)(path) * 8u) + 0 /*PathDesc.count*/))))); ((i++), (n++)))
            {
                if ((((s32)(i)) == ((s32)(pp_ld_u16(((0x8012E5E8u + (u32)(path) * 8u) + 0 /*PathDesc.count*/))))))
                    {
                        (i = (s16)(((s16)(0))));
                    }
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (((f32)(((s32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(path) * 8u) + 4 /*PathDesc.points*/)) + (u32)(i) * 8u) + 0 /*PathPoint.x*/)))))) - pp_ld_f32((((0x80151CE8u + (u32)(gate) * 80u) + 12 /*Gate.pos*/) + (u32)(0) * 4u))));
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (((f32)(((s32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(path) * 8u) + 4 /*PathDesc.points*/)) + (u32)(i) * 8u) + 4 /*PathPoint.z*/)))))) - pp_ld_f32((((0x80151CE8u + (u32)(gate) * 80u) + 12 /*Gate.pos*/) + (u32)(2) * 4u))));
                (dist = (f32)(((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))))));
                if ((((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 8) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 8) + (u32)(1) * 4u)))) < 0x0.0p+0f))
                    {
                        (sign = (s16)(((s16)((-1)))));
                    }
                else
                    {
                        (sign = (s16)(((s16)(1))));
                    }
                if ((dist < best))
                    {
                        (best = (f32)(dist));
                        pp_st_s16((_fp_rom + 18), i);
                    }
                if (((((((s32)(n)) >= 0) && (dist <= ((f32)(pp_ld_s32(((0x80151CE8u + (u32)(gate) * 80u) + 36 /*Gate.radius*/)))))) && (lastDist <= ((f32)(pp_ld_s32(((0x80151CE8u + (u32)(gate) * 80u) + 36 /*Gate.radius*/)))))) && (((s32)(sign)) != ((s32)(lastSign)))))
                    {
                        break;
                    }
                (lastDist = (f32)(dist));
                (lastSign = (s16)(sign));
            }
        if ((((s32)(n)) == ((s32)(pp_ld_u16(((0x8012E5E8u + (u32)(path) * 8u) + 0 /*PathDesc.count*/))))))
            {
                return pp_ld_s16((_fp_rom + 18));
            }
        return i;
    }
}

PPRet pp_thunk_func_800BA2B8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800BA2B8((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BA2B8 = { "func_800BA2B8", 0x800BA2B8u, "ii", 'i', 16, pp_thunk_func_800BA2B8, 'g' };
