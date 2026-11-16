/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_frame_players
 *   ROM addr : 0x800EC0DC   size: 180 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/race_init_helper.c (byte-matched; lock src/blob/race_init_helper.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/race_frame_players.c (see docs/058). */
#include "pp_rt.h"

void pp_race_frame_players(void);

/* race_frame_players @ 0x800EC0DC: mechanically ported by port.py */
void pp_race_frame_players(void)
{
    {
        s32 i;
        s32 j;
        pp_call_v(0x800E847Cu, "", "func_800E847C", 0);
        if ((pp_ld_s32(0x8014A110u) == 2))
            {
                for (((i = (s32)(1)), (j = (s32)(0))); (i < ((s32)(pp_ld_s16(0x8014A108u)))); ((i++), (j++)))
                    {
                        pp_call_v(0x8008D6FCu, "iii", "func_8008D6FC", 3, pp_ai((u32)(pp_ld_s16((((u32)((((u32)(((u32)((((u32)(0x80152BD0u)))) + (u32)(((j * 952))) * 1u)) + (u32)(246) * 1u)))))))), pp_ai((u32)(((u32)(((u32)((((u32)(0x80152BD8u)))) + (u32)(((j * 952))) * 1u))))), pp_ai((u32)(((u32)(((u32)((((u32)(0x80152C20u)))) + (u32)(((j * 952))) * 1u))))));
                    }
            }
        ((s32)pp_call_i(0x800EB90Cu, "", "func_800EB90C", 0));
    }
}

PPRet pp_thunk_race_frame_players(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_frame_players();
    return r;
}
const PPPortInfo pp_info_race_frame_players = { "race_frame_players", 0x800EC0DCu, "", 'v', 32, pp_thunk_race_frame_players, 'g' };
