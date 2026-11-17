/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : players_race_update
 *   ROM addr : 0x800D5050   size: 148 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/players_race_update.c (byte-matched; lock src/blob/players_race_update.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/players_race_update.c (see docs/058). */
#include "pp_rt.h"

void pp_players_race_update(void);

/* players_race_update @ 0x800D5050: mechanically ported by port.py */
void pp_players_race_update(void)
{
    {
        u32 r;
        s32 i;
        for (i = 0, r = 0x8014A250u; i != 6; i++, r = r + 2056 * 1u)
            {
                if (pp_ld_s16(r + 1992 * 1u) != 0 && (s8)pp_ld_u8(0x80152818u + (u32)i * 952u + 236 /*.pad0EC*/ + 621 * 1u) < 2)
                    {
                        pp_call_v(0x800D4DFCu, "i", "car_reckon_snapshot", 1, pp_ai(r));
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
