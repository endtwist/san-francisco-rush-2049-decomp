/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : collision_check_thunk
 *   ROM addr : 0x800EE88C   size: 32 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/collision_check_thunk.c (byte-matched; lock src/blob/collision_check_thunk.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/collision_check_thunk.c (see docs/058). */
#include "pp_rt.h"

void pp_collision_check_thunk(void);

/* collision_check_thunk @ 0x800EE88C: mechanically ported by port.py */
void pp_collision_check_thunk(void)
{
    {
        pp_call_v(0x800B82C8u, "", "particle_velocity_set", 0);
    }
}

PPRet pp_thunk_collision_check_thunk(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_collision_check_thunk();
    return r;
}
const PPPortInfo pp_info_collision_check_thunk = { "collision_check_thunk", 0x800EE88Cu, "", 'v', 32, pp_thunk_collision_check_thunk, 'g' };
