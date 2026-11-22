/*
 * unl_engine_unlocked — reads one player's "engine unlocked" flag.
 *
 * Returns the byte at 0x80150ED8 + row * 9 + column (9 engines per player).
 *
 * ROM: 0x800F7604 (28 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

s8 pp_unl_engine_unlocked(s32 row, s32 column);

s8 pp_unl_engine_unlocked(s32 row, s32 column)
{
    if ((u32)row >= 4 || (u32)column >= 9)
        return 0;
    return unlock_engines[row].engine[column];
}
