/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : player_xform_table_clear
 *   ROM addr : 0x800B90F8   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800B90F8.c (byte-matched; lock src/blob/func_800B90F8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/player_xform_table_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_player_xform_table_clear(void);

/* player_xform_table_clear @ 0x800B90F8: mechanically ported by port.py */
void pp_player_xform_table_clear(void)
{
    {
        s32 i;
        for (i = 0; i < (s16)pp_ld_u16(0x80151AD0u); i++)
            {
                pp_st_s32(0x80124FD0u + (u32)i * 4u, 0);
            }
    }
}

PPRet pp_thunk_player_xform_table_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_player_xform_table_clear();
    return r;
}
const PPPortInfo pp_info_player_xform_table_clear = { "player_xform_table_clear", 0x800B90F8u, "", 'v', 32, pp_thunk_player_xform_table_clear, 'g' };
