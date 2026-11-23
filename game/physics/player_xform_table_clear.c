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
#include "native/nat_idx.h"
#include "native/types.h"

void player_xform_table_clear(void);

/* player_xform_table_clear @ 0x800B90F8 */
void player_xform_table_clear(void)
{
    s32 i;

    for (i = 0; i < nplayers; i++)
        player_xform[NAT_IDX(i, 4)].xform = NULL;
}
