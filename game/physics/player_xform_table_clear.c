/*
 * player_xform_table_clear -- empties the per-player transform pointer table.
 *
 * Zeroes the first nplayers entries of player_xform[4] (an XformSlot: one pointer per slot), where nplayers is the number of human players.
 *
 * ROM: 0x800B90F8
 */
#include "native/array_idx.h"
#include "native/types.h"

void player_xform_table_clear(void);

void player_xform_table_clear(void)
{
    s32 i;

    for (i = 0; i < nplayers; i++)
        player_xform[ARRAY_IDX(i, 4)].xform = NULL;
}
