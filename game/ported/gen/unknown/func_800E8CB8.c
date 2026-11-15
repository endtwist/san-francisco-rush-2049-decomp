/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E8CB8
 *   ROM addr : 0x800E8CB8   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/func_800EA3F4/group.c (byte-matched; lock src/blob/groups/func_800EA3F4/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E8CB8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E8CB8(u32 car, u32 vel, u32 mat);

/* func_800E8CB8 @ 0x800E8CB8: mechanically ported by port.py */
void pp_func_800E8CB8(u32 car, u32 vel, u32 mat)
{
    PP_FRAME(_fp, 40);
    {
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(mat)), pp_ai((u32)(((u32)((_fp + 0))))));
        if ((((s32)(pp_ld_s8(0x801613ABu))) != 0))
            {
                ({ u32 _t1 = ((_fp + 0) + (u32)(1) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(pp_ld_f32((0x801106C0u + (u32)(pp_ld_s8(0x801613ABu)) * 4u))))); });
                ({ u32 _t2 = ((_fp + 0) + (u32)(4) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)(pp_ld_f32((0x801106C0u + (u32)(pp_ld_s8(0x801613ABu)) * 4u))))); });
                ({ u32 _t3 = ((_fp + 0) + (u32)(7) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)(pp_ld_f32((0x801106C0u + (u32)(pp_ld_s8(0x801613ABu)) * 4u))))); });
            }
        if ((pp_ld_s32(((u32)((((u32)(((u32)(car))) + (u32)(244) * 1u))))) >= 0))
            {
                pp_call_v(0x8008D6FCu, "iii", "func_8008D6FC", 3, pp_ai((u32)(((s16)(pp_ld_s32(((u32)((((u32)(((u32)(car))) + (u32)(244) * 1u))))))))), pp_ai((u32)(vel)), pp_ai((u32)(((u32)((_fp + 0))))));
            }
    }
}

PPRet pp_thunk_func_800E8CB8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E8CB8((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E8CB8 = { "func_800E8CB8", 0x800E8CB8u, "iii", 'v', 32, pp_thunk_func_800E8CB8, 'g' };
