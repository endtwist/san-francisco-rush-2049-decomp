/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : transmission_shift
 *   ROM addr : 0x800ABBD0   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/transmission_shift.c (byte-matched; lock src/blob/transmission_shift.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/transmission_shift.c (see docs/058). */
#include "pp_rt.h"

void pp_transmission_shift(u32 arg0, s32 arg1);

/* transmission_shift @ 0x800ABBD0: mechanically ported by port.py */
void pp_transmission_shift(u32 arg0, s32 arg1)
{
    {
        u32 out = (u32)(((u32)(arg0)));
        u32 e = (u32)(((u32)(0x8012E700u)));
        s32 idx;
        pp_st_f32((out + (u32)(0) * 4u), pp_ld_f32((((u32)((((u32)(pp_ld_u32(((e + (u32)(arg1) * 68u) + 8 /*.obj*/))) + (u32)(36) * 1u)))))));
        pp_st_f32((out + (u32)(1) * 4u), pp_ld_f32((((u32)((((u32)(pp_ld_u32(((e + (u32)(arg1) * 68u) + 8 /*.obj*/))) + (u32)(40) * 1u)))))));
        pp_st_f32((out + (u32)(2) * 4u), pp_ld_f32((((u32)((((u32)(pp_ld_u32(((e + (u32)(arg1) * 68u) + 8 /*.obj*/))) + (u32)(44) * 1u)))))));
        (idx = (s32)(((s32)(((s16)pp_call_i(0x800A7BF8u, "i", "func_800A7BF8", 1, pp_ai((u32)(((s16)(arg1))))))))));
        while ((idx != (-1)))
            {
                ({ u32 _t1 = (out + (u32)(0) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_ld_f32((((u32)((((u32)(pp_ld_u32(((e + (u32)(idx) * 68u) + 8 /*.obj*/))) + (u32)(36) * 1u))))))))); });
                ({ u32 _t2 = (out + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(pp_ld_f32((((u32)((((u32)(pp_ld_u32(((e + (u32)(idx) * 68u) + 8 /*.obj*/))) + (u32)(40) * 1u))))))))); });
                ({ u32 _t3 = (out + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(pp_ld_f32((((u32)((((u32)(pp_ld_u32(((e + (u32)(idx) * 68u) + 8 /*.obj*/))) + (u32)(44) * 1u))))))))); });
                (idx = (s32)(((s32)(((s16)pp_call_i(0x800A7BF8u, "i", "func_800A7BF8", 1, pp_ai((u32)(((s16)(idx))))))))));
            }
    }
}

PPRet pp_thunk_transmission_shift(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_transmission_shift((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_transmission_shift = { "transmission_shift", 0x800ABBD0u, "ii", 'v', 32, pp_thunk_transmission_shift, 'g' };
