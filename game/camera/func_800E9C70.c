/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E9C70
 *   ROM addr : 0x800E9C70   size: 444 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_motion_norm_c24/group.c (byte-matched; lock src/blob/groups/codex_motion_norm_c24/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E9C70.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E9C70(s16 arg0, u32 arg1, u32 arg2, s32 arg3);
static f32 pp_func_8008B3C8(u32 v);

/* func_800E9C70 @ 0x800E9C70: mechanically ported by port.py */
void pp_func_800E9C70(s16 arg0, u32 arg1, u32 arg2, s32 arg3)
{
    PP_FRAME(_fp, 16);
    {
        f32 temp_f0;
        f32 temp_f2;
        s8 temp_v1;
        u32 temp_v0;
        (temp_v1 = (s8)(pp_ld_s8(((u32)((((u32)(((u32)(arg1))) + (u32)((860)) * 1u)))))));
        if ((((s32)(arg0)) == 0))
            {
                pp_st_s8((0x8012E670u + (u32)(temp_v1) * 1u), ((s8)(0)));
                (temp_v0 = (u32)((0x8012E638u + (u32)(temp_v1) * 12u)));
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((0)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg2))) + (u32)((0)) * 1u))))))));
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg2))) + (u32)((4)) * 1u))))))));
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((8)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg2))) + (u32)((8)) * 1u))))))));
                return;
            }
        if ((((s32)(arg0)) == 1))
            {
                pp_st_s8((0x8012E670u + (u32)(temp_v1) * 1u), ((s8)(1)));
                (temp_v0 = (u32)((0x8012E638u + (u32)(temp_v1) * 12u)));
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((0)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg2))) + (u32)((0)) * 1u))))))));
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg2))) + (u32)((4)) * 1u))))))));
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((8)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg2))) + (u32)((8)) * 1u))))))));
                return;
            }
        (temp_v0 = (u32)((0x8012E638u + (u32)(temp_v1) * 12u)));
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((0)) * 1u))))) - pp_ld_f32(((u32)((((u32)(((u32)(arg2))) + (u32)((0)) * 1u)))))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u))))) - pp_ld_f32(((u32)((((u32)(((u32)(arg2))) + (u32)((4)) * 1u)))))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((8)) * 1u))))) - pp_ld_f32(((u32)((((u32)(((u32)(arg2))) + (u32)((8)) * 1u)))))));
        pp_st_f32((0x80152720u + (u32)(temp_v1) * 4u), 0x0.0p+0f);
        if ((((s32)(pp_ld_s8((0x8012E670u + (u32)(temp_v1) * 1u)))) != 0))
            {
                (temp_f0 = (f32)(pp_func_8008B3C8((_fp + 0))));
                if ((temp_f0 != 0x0.0p+0f))
                    {
                        (temp_f2 = (f32)((((((((temp_f0 - 0x1.9000000000000p+5f)) * pp_ld_f32(0x801244D4u))) + 0x1.4000000000000p+4f)) / temp_f0)));
                        ({ u32 _t1 = ((_fp + 0) + (u32)(0) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(temp_f2))); });
                        ({ u32 _t2 = ((_fp + 0) + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)(temp_f2))); });
                        ({ u32 _t3 = ((_fp + 0) + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)(temp_f2))); });
                    }
            }
        pp_call_v(0x800E8D50u, "iiii", "func_800E8D50", 4, pp_ai((u32)(arg1)), pp_ai((u32)(arg2)), pp_ai((u32)(arg3)), pp_ai((u32)((_fp + 0))));
    }
}

PPRet pp_thunk_func_800E9C70(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E9C70((s16)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E9C70 = { "func_800E9C70", 0x800E9C70u, "iiii", 'v', 32, pp_thunk_func_800E9C70, 'g' };

static /* func_8008B3C8 @ 0x8008B3C8: mechanically ported by port.py */
f32 pp_func_8008B3C8(u32 v)
{
    {
        return sqrtf((((pp_ld_f32((v + (u32)(0) * 4u)) * pp_ld_f32((v + (u32)(0) * 4u))) + (pp_ld_f32((v + (u32)(1) * 4u)) * pp_ld_f32((v + (u32)(1) * 4u)))) + (pp_ld_f32((v + (u32)(2) * 4u)) * pp_ld_f32((v + (u32)(2) * 4u)))));
    }
}
