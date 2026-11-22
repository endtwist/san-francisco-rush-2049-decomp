/*
 * unl_trans_unlocked — reads one player's "transmission unlocked" flag.
 *
 * Returns the byte at 0x80150EB8 + row * 8 + column (8 transmissions per player).
 *
 * ROM: 0x800F75EC (24 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

s8 pp_unl_trans_unlocked(s32 row, s32 column);

s8 pp_unl_trans_unlocked(s32 row, s32 column)
{
    if ((u32)row >= 4 || (u32)column >= 8)
        return 0;
    return unlock_trans[row].trans[column];
}
