/*
 * unl_any_circuit — tells whether any active player has a circuit unlocked.
 *
 * Returns 1 when, for any of the num_humans players, the circuit flag field (0..3, 4 per player at unlock_circuits)
 * is set, else 0. The flag is read at byte offset 4 * player + field of the table, so a field of 4 or more reads the flags of
 * the next players, as the original did; an offset outside the 16 bytes of the table reads nothing here (0).
 *
 * ROM: 0x800F7564 (76 bytes)
 */
#include "native/types.h"

s32 pp_unl_any_circuit(s32 field);

s32 pp_unl_any_circuit(s32 field)
{
    const s8 *flags = (const s8 *)unlock_circuits;
    s32 found = 0;
    s32 i;

    for (i = 0; i < num_humans; i++)
        {
            s64 at = (s64)i * 4 + field;

            if (at >= 0 && at < (s64)sizeof unlock_circuits && flags[at])
                found = 1;
        }
    return found;
}
