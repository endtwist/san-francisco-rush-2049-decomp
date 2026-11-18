/*
 * unl_any_circuit — tells whether any active player has a circuit unlocked.
 *
 * Returns 1 when, for any of the num_humans (0x8014A108) players, the circuit flag field (0..3, 4 per player at 0x80150E88)
 * is set, else 0.
 *
 * ROM: 0x800F7564 (76 bytes)
 */
#include "pp_rt.h"
#include "state.h"

s32 pp_unl_any_circuit(s32 field);

s32 pp_unl_any_circuit(s32 field)
{
    {
        s32 found = 0;
        s32 i;
        for (i = 0; i < LD(g_num_humans); i++)
            {
                if (pp_ld_s8(0x80150E88u + (u32)i * 4u + (u32)field * 1u))
                    {
                        found = 1;
                    }
            }
        return found;
    }
}

PPRet pp_thunk_unl_any_circuit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_unl_any_circuit((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_unl_any_circuit = { "unl_any_circuit", 0x800F7564u, "i", 'i', 32, pp_thunk_unl_any_circuit, 'g' };
