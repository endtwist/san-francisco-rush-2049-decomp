/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : player_flag_clear_process
 *   ROM addr : 0x800BC1E8   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: battle
 *   source   : SFRush2049-decomp/src/blob/player_flag_clear_process.c (byte-matched; lock src/blob/player_flag_clear_process.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/player_flag_clear_process.c (see docs/058). */
#include "pp_rt.h"

void pp_player_flag_clear_process(void);

/* player_flag_clear_process @ 0x800BC1E8: mechanically ported by port.py */
void pp_player_flag_clear_process(void)
{
    {
        pp_st_s8(0x80143A10u, ((s8)(0)));
        ((s32)pp_call_i(0x800BB9B0u, "iii", "func_800BB9B0", 3, pp_ai((u32)(((s32)(pp_ld_s8(0x8014978Cu))))), pp_ai((u32)(0)), pp_ai((u32)(1))));
    }
}

PPRet pp_thunk_player_flag_clear_process(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_player_flag_clear_process();
    return r;
}
const PPPortInfo pp_info_player_flag_clear_process = { "player_flag_clear_process", 0x800BC1E8u, "", 'v', 32, pp_thunk_player_flag_clear_process, 'g' };
