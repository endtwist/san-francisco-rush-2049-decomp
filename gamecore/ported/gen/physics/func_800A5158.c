/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A5158
 *   ROM addr : 0x800A5158   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800A5158.c (byte-matched; lock src/blob/func_800A5158.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A5158.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A5158(void);

/* func_800A5158 @ 0x800A5158: mechanically ported by port.py */
void pp_func_800A5158(void)
{
    {
        s8 initialized = (s8)(((s8)(1)));
        if ((((s32)(pp_ld_s8(0x80118EE4u))) == 0))
            {
                pp_st_s8(0x80118EE4u, initialized);
                pp_st_s16(0x8013FEC8u, ((s16)(0)));
                pp_st_u8(0x80140A10u, pp_ld_u8(0x8002E860u));
                pp_st_s32(0x80140AF0u, ((s32)pp_call_i(0x80097798u, "iiiii", "audio_frame_sync", 5, pp_ai((u32)(((s32)(pp_ld_u8(0x8002E860u))))), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(((u32)(0)))))));
                pp_call_v(0x8009638Cu, "i", "display_list_alloc", 1, pp_ai((u32)(pp_ld_s32(0x80140AF0u))));
                pp_call_v(0x800A4E58u, "", "func_800A4E58", 0);
                pp_call_v(0x800A510Cu, "", "func_800A510C", 0);
            }
    }
}

PPRet pp_thunk_func_800A5158(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A5158();
    return r;
}
const PPPortInfo pp_info_func_800A5158 = { "func_800A5158", 0x800A5158u, "", 'v', 32, pp_thunk_func_800A5158, 'g' };
