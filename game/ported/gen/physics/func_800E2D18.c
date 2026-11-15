/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E2D18
 *   ROM addr : 0x800E2D18   size: 488 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E2D18.c (byte-matched; lock src/blob/func_800E2D18.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E2D18.c (see docs/058). */
#include "pp_rt.h"

static s16 pp_func_800E2CC0(s32 a, s32 b, s32 rem, s32 total);
s16 pp_func_800E2D18(u32 m, s16 rpm, s16 throttle, u32 torquecurve);

static /* func_800E2CC0 @ 0x800E2CC0: mechanically ported by port.py */
s16 pp_func_800E2CC0(s32 a, s32 b, s32 rem, s32 total)
{
    {
        return ((s16)(((a + (pp_div_s32(((((b - a)) * rem)), total))))));
    }
}

/* func_800E2D18 @ 0x800E2D18: mechanically ported by port.py */
s16 pp_func_800E2D18(u32 m, s16 rpm, s16 throttle, u32 torquecurve)
{
    {
        s16 rindex;
        s16 tindex;
        s16 rrem;
        s16 trem;
        s16 left;
        s16 right;
        u32 low_ptr;
        u32 hi_ptr;
        (rindex = (s16)(((s16)(pp_div_s32(((s32)(rpm)), ((s32)(((s16)(1150)))))))));
        (rrem = (s16)(((s16)(pp_rem_s32(((s32)(rpm)), ((s32)(((s16)(1150)))))))));
        if ((((s32)(rindex)) < 0))
            {
                (rindex = (s16)(((s16)(0))));
                (rrem = (s16)(((s16)(0))));
            }
        if ((((s32)(rindex)) >= 11))
            {
                (rindex = (s16)(((s16)(10))));
                (rrem = (s16)(((s16)((1150 - 1)))));
            }
        (tindex = (s16)(((s16)(pp_div_s32(((s32)(throttle)), ((s32)(((s16)(14)))))))));
        (trem = (s16)(((s16)(pp_rem_s32(((s32)(throttle)), ((s32)(((s16)(14)))))))));
        if ((((s32)(tindex)) >= 9))
            {
                (tindex = (s16)(((s16)(8))));
                (trem = (s16)(((s16)(13))));
            }
        (low_ptr = (u32)(((u32)(((u32)(((u32)(torquecurve))) + (u32)(((((s32)(tindex)) * 12))) * 2u)) + (u32)(((s32)(rindex))) * 2u)));
        (hi_ptr = (u32)(((u32)(((u32)(((u32)(((u32)(torquecurve))) + (u32)(((((s32)(tindex)) * 12))) * 2u)) + (u32)(((s32)(rindex))) * 2u)) + (u32)(1) * 2u)));
        (left = (s16)(pp_func_800E2CC0(((s32)(pp_ld_s16(low_ptr))), ((s32)(pp_ld_s16(hi_ptr))), ((s32)(rrem)), (1150 - 1))));
        (low_ptr = (u32)(((u32)(((u32)(((u32)(torquecurve))) + (u32)(((((((s32)(tindex)) + 1)) * 12))) * 2u)) + (u32)(((s32)(rindex))) * 2u)));
        (hi_ptr = (u32)(((u32)(((u32)(((u32)(((u32)(torquecurve))) + (u32)(((((((s32)(tindex)) + 1)) * 12))) * 2u)) + (u32)(((s32)(rindex))) * 2u)) + (u32)(1) * 2u)));
        (right = (s16)(pp_func_800E2CC0(((s32)(pp_ld_s16(low_ptr))), ((s32)(pp_ld_s16(hi_ptr))), ((s32)(rrem)), (1150 - 1))));
        (right = (s16)(pp_func_800E2CC0(((s32)(left)), ((s32)(right)), ((s32)(trem)), 14)));
        (right = (s16)((f32)right * (f32)((pp_ld_f32((pp_ld_u32((m + 4 /*.unk4*/)) + 8 /*.unk8*/)) * pp_ld_f32(((0x801110C4u + (u32)(pp_ld_s8((m + 12 /*.unkC*/))) * 12u) + (u32)(pp_ld_s8((m + 11 /*.unkB*/))) * 4u))))));
        return right;
    }
}

PPRet pp_thunk_func_800E2D18(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800E2D18((u32)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E2D18 = { "func_800E2D18", 0x800E2D18u, "iiii", 'i', 16, pp_thunk_func_800E2D18, 'g' };
