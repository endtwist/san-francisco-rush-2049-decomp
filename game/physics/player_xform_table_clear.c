/*
 * player_xform_table_clear — empties the per-player transform pointer table.
 *
 * Zeroes the first N words of the table at 0x80124FD0 where N is the signed
 * halfword at 0x80151AD0 (the number of human players).
 *
 * Native: the table is player_xform[4] (XformSlot, spec: one pointer per slot), the count is nplayers.
 *
 * ROM: 0x800B90F8 (52 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void player_xform_table_clear(void);

/* player_xform_table_clear @ 0x800B90F8 */
void player_xform_table_clear(void)
{
    s32 i;

    for (i = 0; i < nplayers; i++)
        player_xform[NAT_IDX(i, 4)].xform = NULL;
}

PPRet pp_thunk_player_xform_table_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    player_xform_table_clear();
    return r;
}
const PPPortInfo pp_info_player_xform_table_clear = { "player_xform_table_clear", 0x800B90F8u, "", 'v', 32, pp_thunk_player_xform_table_clear, 'g' };
