/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : players_race_update
 *   ROM addr : 0x800D5050   size: 148 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/players_race_update.c (byte-matched; lock src/blob/players_race_update.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/players_race_update.c (see docs/058). */
#include "pp_rt.h"

void pp_players_race_update(void);

/* players_race_update @ 0x800D5050: mechanically ported by port.py */
void pp_players_race_update(void)
{
    {
        u32 r;
        s32 i;
        for (((i = (s32)(0)), (r = (u32)(0x8014A250u))); (i != 6); ((i++), (r = (u32)(((u32)((((u32)(((u32)(r))) + (u32)(2056) * 1u))))))))
            {
                if ((((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(r))) + (u32)(1992) * 1u))))))) != 0)) && ((((s32)(((s8)(pp_ld_u8((((0x80152818u + (u32)(i) * 952u) + 236 /*.pad0EC*/) + (u32)(621) * 1u)))))) < 2))))
                    {
                        pp_call_v(0x800D4DFCu, "i", "func_800D4DFC", 1, pp_ai((u32)(((u32)(r)))));
                    }
            }
    }
}

PPRet pp_thunk_players_race_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_players_race_update();
    return r;
}
const PPPortInfo pp_info_players_race_update = { "players_race_update", 0x800D5050u, "", 'v', 32, pp_thunk_players_race_update, 'g' };
