/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : game_mode_handler
 *   ROM addr : 0x800C9AE0   size: 256 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/game_mode_handler.c (byte-matched; lock src/blob/game_mode_handler.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/game_mode_handler.c (see docs/058). */
#include "pp_rt.h"

void pp_game_mode_handler(void);

/* game_mode_handler @ 0x800C9AE0: mechanically ported by port.py */
void pp_game_mode_handler(void)
{
    PP_FRAME(_fp, 40);
    {
        pp_st_u8(0x80035472u, ((u8)(1)));
        pp_st_s16(((_fp + 0) + 0 /*.type*/), ((s16)(2750)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x8002ECF8u)), pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(1))));
        pp_st_u8(0x80035471u, ((u8)(0)));
        if ((((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x8002ECC0u)), pp_ai((u32)((_fp + 32))), pp_ai((u32)(0)))) == (-1)))
            {
            }
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x8002ECC0u)), pp_ai((u32)((_fp + 32))), pp_ai((u32)(1))));
        while ((((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x8002ECC0u)), pp_ai((u32)((_fp + 32))), pp_ai((u32)(0)))) != (-1)))
            {
            }
        pp_st_u8(0x80035471u, ((u8)(1)));
        pp_st_u8(0x80035470u, ((u8)(0)));
        pp_st_s32(0x801497F4u, pp_ld_s32(0x801497C8u));
        pp_call_v(0x800013F4u, "", "viUpdateTime", 0);
        pp_call_v(0x800C997Cu, "", "process_inputs", 0);
        ((s32)pp_call_i(0x800C9528u, "", "input_init_flag_get", 0));
    }
}

PPRet pp_thunk_game_mode_handler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_game_mode_handler();
    return r;
}
const PPPortInfo pp_info_game_mode_handler = { "game_mode_handler", 0x800C9AE0u, "", 'v', 32, pp_thunk_game_mode_handler, 'g' };
