/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : physics_init_mode0
 *   ROM addr : 0x800D6290   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/codex_mode_init_a18/group.c (byte-matched; lock src/blob/groups/codex_mode_init_a18/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/physics_init_mode0.c (see docs/058). */
#include "pp_rt.h"

void pp_physics_init_mode0(void);

/* physics_init_mode0 @ 0x800D6290: mechanically ported by port.py */
void pp_physics_init_mode0(void)
{
    {
        pp_call_v(0x800D6160u, "i", "func_800D6160", 1, pp_ai((u32)(0)));
    }
}

PPRet pp_thunk_physics_init_mode0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_physics_init_mode0();
    return r;
}
const PPPortInfo pp_info_physics_init_mode0 = { "physics_init_mode0", 0x800D6290u, "", 'v', 32, pp_thunk_physics_init_mode0, 'g' };
