/*
 * unl_tire_unlocked — reads one player's "tire unlocked" flag.
 *
 * Returns the byte at unlock_tires + row * 5 + column (5 tires per player).
 *
 * ROM: 0x800F75D0 (28 bytes)
 */
#include "native/types.h"

s8 pp_unl_tire_unlocked(s32 row, s32 column);

s8 pp_unl_tire_unlocked(s32 row, s32 column)
{
    if ((u32)row >= 4 || (u32)column >= 5)
        return 0;
    return unlock_tires[row].tire[column];
}
