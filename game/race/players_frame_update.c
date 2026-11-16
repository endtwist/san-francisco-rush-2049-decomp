/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : players_frame_update
 *   ROM addr : 0x800D5798   size: 144 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/players_frame_update.c (byte-matched; lock src/blob/players_frame_update.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/players_frame_update.c (see docs/058). */
#include "pp_rt.h"

void pp_players_frame_update(void);

/* players_frame_update @ 0x800D5798: mechanically ported by port.py */
void pp_players_frame_update(void)
{
    {
        s32 i;
        u32 r;
        pp_st_s16(0x801525F0u, ((s16)(0)));
        for (((i = (s32)(0)), (r = (u32)(0x8014A250u))); (i < ((s32)(((s8)(pp_ld_u8(0x80152744u)))))); ((i++), (r = (u32)(((u32)((((u32)(((u32)(r))) + (u32)(2056) * 1u))))))))
            {
                pp_call_v(0x800D5524u, "i", "func_800D5524", 1, pp_ai((u32)(((u32)(r)))));
            }
        if ((!((pp_ld_s32(0x801174B4u) & 8))))
            {
                pp_call_v(0x800A13E8u, "", "check_mpath_save", 0);
            }
    }
}

PPRet pp_thunk_players_frame_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_players_frame_update();
    return r;
}
const PPPortInfo pp_info_players_frame_update = { "players_frame_update", 0x800D5798u, "", 'v', 32, pp_thunk_players_frame_update, 'g' };
