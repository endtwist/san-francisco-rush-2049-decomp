/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : MP_TargetSteerPos
 *   ROM addr : 0x80097AFC   size: 412 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/groups/MP_TargetSteerPos/group.c (byte-matched; lock src/blob/groups/MP_TargetSteerPos/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/MP_TargetSteerPos.c (see docs/058). */
#include "pp_rt.h"

s32 pp_MP_TargetSteerPos(u32 ipa_s0, f32 ipa_f20, f32 ipa_f22);

/* MP_TargetSteerPos @ 0x80097AFC: mechanically ported by port.py */
s32 pp_MP_TargetSteerPos(u32 ipa_s0, f32 ipa_f20, f32 ipa_f22)
{
    {
        if (((pp_st_s32(((u32)((((u32)(((u32)(ipa_s0))) + (u32)((16)) * 1u)))), ((s32)pp_call_i(0x80020174u, "iii", "func_80020174", 3, pp_ai((u32)(pp_ld_u16(((u32)((((u32)(((u32)(ipa_s0))) + (u32)((14)) * 1u))))))), pp_ai((u32)(255)), pp_ai((u32)(255)))))) == (-1)))
            {
                return 0;
            }
        ((s32)pp_call_i(0x8001FEA4u, "ii", "func_8001fea4", 2, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(ipa_s0))) + (u32)((16)) * 1u))))))), pp_ai((u32)(((s32)(((u8)(pp_f2i_u32(((ipa_f20 * 0x1.fc00000000000p+6f)))))))))));
        ((s32)pp_call_i(0x8001FFF4u, "ii", "func_8001fff4", 2, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(ipa_s0))) + (u32)((16)) * 1u))))))), pp_ai((u32)(((s32)(((u8)(pp_f2i_u32((((((ipa_f22 + 0x1.0000000000000p+0f)) * 0x1.0000000000000p-1f) * 0x1.fc00000000000p+6f)))))))))));
        pp_st_s8(((u32)((((u32)(((u32)(ipa_s0))) + (u32)((1)) * 1u)))), ((s8)(1)));
        return 1;
    }
}

PPRet pp_thunk_MP_TargetSteerPos(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_MP_TargetSteerPos((u32)a[0].v.i, (f32)a[1].v.f, (f32)a[2].v.f);
    return r;
}
const PPPortInfo pp_info_MP_TargetSteerPos = { "MP_TargetSteerPos", 0x80097AFCu, "iff", 'i', 32, pp_thunk_MP_TargetSteerPos, 'g' };
