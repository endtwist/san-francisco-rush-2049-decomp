/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : hud_crossbones_anim
 *   ROM addr : 0x80105DA8   size: 256 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80105DA8.c (byte-matched; lock src/blob/func_80105DA8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/hud/hud_crossbones_anim.c (see docs/058). */
#include "pp_rt.h"

s32 pp_hud_crossbones_anim(u32 arg0);

/* hud_crossbones_anim @ 0x80105DA8: mechanically ported by port.py */
s32 pp_hud_crossbones_anim(u32 arg0)
{
    {
        s32 temp_v0;
        u32 temp_v1;
        if ((s8)pp_ld_u8(0x80142760u) == 0 || (temp_v1 = pp_ld_u32(arg0 + 44 * 1u), temp_v1 >= (u32)(s16)pp_ld_u16(0x80151AD0u)) || pp_ld_s8(0x80152907u + (u32)(pp_ld_s16(0x8014AA16u + temp_v1 * 2056 * 1u) * 952) * 1u) == 1)
            {
                if (pp_ld_s8(arg0 + 26 * 1u) != 1)
                    {
                        pp_st_s8(arg0 + 26 * 1u, 1);
                        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(arg0));
                    }
                return pp_ld_s8(arg0 + 26 * 1u);
            }
        temp_v0 = (s32)(temp_v1 * 8);
        pp_st_s16(arg0 + 14 * 1u, (s16)(pp_ld_s32(0x801160C8u + (u32)((s16)pp_ld_u16(0x80151AD0u) << 5) * 1u + (u32)temp_v0 * 1u + (u32)-32 * 1u) - pp_div_s32(pp_ld_s16(arg0 + 20 * 1u), 2)));
        pp_st_s16(arg0 + 16 * 1u, (s16)pp_ld_s32(0x801160C8u + (u32)((s16)pp_ld_u16(0x80151AD0u) << 5) * 1u + (u32)temp_v0 * 1u + (u32)-28 * 1u));
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(arg0));
        return 1;
    }
}

PPRet pp_thunk_hud_crossbones_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hud_crossbones_anim(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hud_crossbones_anim = { "hud_crossbones_anim", 0x80105DA8u, "i", 'i', 32, pp_thunk_hud_crossbones_anim, 'g' };
