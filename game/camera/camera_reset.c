/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_reset
 *   ROM addr : 0x800BB69C   size: 344 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_reset.c (byte-matched; lock src/blob/camera_reset.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_reset.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_reset(void);

/* camera_reset @ 0x800BB69C: mechanically ported by port.py */
void pp_camera_reset(void)
{
    {
        s32 i;
        u32 dst;
        s32 handle;
        s32 val;
        if ((((s32)(pp_ld_s8(0x8013F1D8u))) > 0))
            {
                pp_call_v(0x800B90F8u, "", "func_800B90F8", 0);
                return;
            }
        if ((((((((((((s32)(pp_ld_s8(0x8014978Cu))) == 7) || (((s32)(pp_ld_s8(0x8014978Cu))) == 8)) || (((s32)(pp_ld_s8(0x8014978Cu))) == 9)) || (((s32)(pp_ld_s8(0x8014978Cu))) == 10)) || (((s32)(pp_ld_s8(0x8014978Cu))) == 11)) || (((s32)(pp_ld_s8(0x8014978Cu))) == 12)) || (((s32)(pp_ld_s8(0x8014978Cu))) == 13)) || (((s32)(pp_ld_s8(0x8014978Cu))) == 17)) || (((s32)(pp_ld_s8(0x8014978Cu))) == 18)))
            {
                pp_call_v(0x800B90F8u, "", "func_800B90F8", 0);
                return;
            }
        (dst = (u32)(0x80124FD0u));
        for ((i = (s32)(0)); (i < ((s32)(((s16)(pp_ld_u16(0x80151AD0u)))))); (i++))
            {
                (handle = (s32)(((s32)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)(0x8012120Cu)), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(1))))));
                (val = (s32)(((s32)pp_call_i(0x800A7D6Cu, "", "func_800A7D6C", 0))));
                pp_st_s32(dst, val);
                ((s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(handle)), pp_ai((u32)(val)), pp_ai((u32)((-1))), pp_ai((u32)((((((s32)((((s16)(((1 << ((i) & 31)))))))) << 8)) ^ 3840)))));
                ({ u32 _o = dst; dst += 4u; _o; });
            }
    }
}

PPRet pp_thunk_camera_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_reset();
    return r;
}
const PPPortInfo pp_info_camera_reset = { "camera_reset", 0x800BB69Cu, "", 'v', 32, pp_thunk_camera_reset, 'g' };
