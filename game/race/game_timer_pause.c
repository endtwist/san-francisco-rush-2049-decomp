/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : game_timer_pause
 *   ROM addr : 0x800FE7A4   size: 164 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/game_timer_pause.c (byte-matched; lock src/blob/game_timer_pause.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/game_timer_pause.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_800FE79C(s32 h);
void pp_game_timer_pause(s32 h);

static /* func_800FE79C @ 0x800FE79C: mechanically ported by port.py */
u32 pp_func_800FE79C(s32 h)
{
    {
        if ((h == (-1)))
            {
                return ((u32)(0));
            }
        if ((pp_ld_u32(((pp_ld_u32(0x80110270u) + (u32)((((u32)(h)) & pp_ld_u32(0x80146104u))) * 60u) + 8 /*Event.handle*/)) != ((u32)(h))))
            {
                return ((u32)(0));
            }
        return (pp_ld_u32(0x80110270u) + (u32)((((u32)(h)) & pp_ld_u32(0x80146104u))) * 60u);
    }
}

/* game_timer_pause @ 0x800FE7A4: mechanically ported by port.py */
void pp_game_timer_pause(s32 h)
{
    {
        u32 e;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (e = (u32)(pp_func_800FE79C(h)));
        if ((e != ((u32)(0))))
            {
                pp_st_u8((e + 14 /*Event.flag14*/), ((u8)(1)));
            }
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_game_timer_pause(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_game_timer_pause((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_game_timer_pause = { "game_timer_pause", 0x800FE7A4u, "i", 'v', 32, pp_thunk_game_timer_pause, 'g' };
