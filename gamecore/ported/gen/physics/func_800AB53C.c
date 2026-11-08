/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AB53C
 *   ROM addr : 0x800AB53C   size: 252 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800AB53C.c (byte-matched; lock src/blob/func_800AB53C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AB53C.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800AB53C(u32 position);

/* func_800AB53C @ 0x800AB53C: mechanically ported by port.py */
s32 pp_func_800AB53C(u32 position)
{
    PP_FRAME(_fp, 16);
    {
        u32 base = (u32)(pp_ld_u32(0x80149B80u));
        u32 box = (u32)(base);
        s32 next;
        for (; ; )
            {
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32((position + (u32)(0) * 4u)) - pp_ld_f32(((box + 52 /*Box104.origin*/) + (u32)(0) * 4u))));
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32((position + (u32)(1) * 4u)) - pp_ld_f32(((box + 52 /*Box104.origin*/) + (u32)(1) * 4u))));
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32((position + (u32)(2) * 4u)) - pp_ld_f32(((box + 52 /*Box104.origin*/) + (u32)(2) * 4u))));
                if ((((((pp_ld_f32(((box + 80 /*Box104.minimum*/) + (u32)(0) * 4u)) <= pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))) && (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) <= pp_ld_f32(((box + 92 /*Box104.maximum*/) + (u32)(0) * 4u)))) && (pp_ld_f32(((box + 80 /*Box104.minimum*/) + (u32)(1) * 4u)) <= pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)))) && (pp_ld_f32(((box + 80 /*Box104.minimum*/) + (u32)(2) * 4u)) <= pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)))) && (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) <= pp_ld_f32(((box + 92 /*Box104.maximum*/) + (u32)(2) * 4u)))))
                    return ((s32)pp_call_i(0x800A7C9Cu, "i", "car_gear_shift", 1, pp_ai((u32)(box))));
                (next = (s32)(((s32)(pp_ld_s16((box + 68 /*Box104.next*/))))));
                if ((next < 0))
                    break;
                (box = (u32)((base + (u32)(next) * 104u)));
            }
        return (-1);
    }
}

PPRet pp_thunk_func_800AB53C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800AB53C((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800AB53C = { "func_800AB53C", 0x800AB53Cu, "i", 'i', 32, pp_thunk_func_800AB53C, 'g' };
