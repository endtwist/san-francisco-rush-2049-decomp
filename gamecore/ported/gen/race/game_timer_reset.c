/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : game_timer_reset
 *   ROM addr : 0x800FE520   size: 144 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/game_timer_reset.c (byte-matched; lock src/blob/game_timer_reset.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/game_timer_reset.c (see docs/058). */
#include "pp_rt.h"

void pp_game_timer_reset(u32 config, s16 dx, s16 dy);

/* game_timer_reset @ 0x800FE520: mechanically ported by port.py */
void pp_game_timer_reset(u32 config, s16 dx, s16 dy)
{
    {
        if (config)
            {
                ({ u32 _t1 = (config + 14 /*Config64.x*/); pp_st_s16(_t1, (s16)((s32)pp_ld_s16(_t1) + (s32)(((s32)(dx))))); });
                ({ u32 _t2 = (config + 16 /*Config64.y*/); pp_st_s16(_t2, (s16)((s32)pp_ld_s16(_t2) + (s32)(((s32)(dy))))); });
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(((u32)(config)))));
                pp_game_timer_reset(pp_ld_u32((config + 60 /*Config64.next*/)), dx, dy);
            }
    }
}

PPRet pp_thunk_game_timer_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_game_timer_reset((u32)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_game_timer_reset = { "game_timer_reset", 0x800FE520u, "iii", 'v', 32, pp_thunk_game_timer_reset, 'g' };
