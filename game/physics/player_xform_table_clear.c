/*
 * player_xform_table_clear — empties the per-player transform pointer table.
 *
 * Zeroes the first N words of the table at 0x80124FD0 where N is the signed
 * halfword at 0x80151AD0 (the number of human players).
 *
 * ROM: 0x800B90F8 (52 bytes)
 */
#include "pp_rt.h"

void pp_player_xform_table_clear(void);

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
