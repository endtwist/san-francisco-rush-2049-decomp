/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : physics_init_mode1
 *   ROM addr : 0x800D62EC   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/codex_mode_init_a18/group.c (byte-matched; lock src/blob/groups/codex_mode_init_a18/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/physics_init_mode1.c (see docs/058). */
#include "pp_rt.h"

void pp_physics_init_mode1(void);

/* physics_init_mode1 @ 0x800D62EC: mechanically ported by port.py */
void pp_physics_init_mode1(void)
{
    {
        pp_call_v(0x800D6160u, "i", "func_800D6160", 1, pp_ai((u32)(1)));
    }
}

PPRet pp_thunk_physics_init_mode1(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_physics_init_mode1();
    return r;
}
const PPPortInfo pp_info_physics_init_mode1 = { "physics_init_mode1", 0x800D62ECu, "", 'v', 32, pp_thunk_physics_init_mode1, 'g' };
