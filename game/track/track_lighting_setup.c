/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : track_lighting_setup
 *   ROM addr : 0x800F5EF8   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/codex_dispatch_a111/group.c (byte-matched; lock src/blob/groups/codex_dispatch_a111/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/track_lighting_setup.c (see docs/058). */
#include "pp_rt.h"

void pp_track_lighting_setup(void);

/* track_lighting_setup @ 0x800F5EF8: mechanically ported by port.py */
void pp_track_lighting_setup(void)
{
    {
        switch (pp_ld_s32(0x8014A110u))
            {
                case 0:
                    case 3:
                        pp_call_v(0x800F56E0u, "", "func_800F56E0", 0);
                break;
                case 1:
                    pp_call_v(0x800F54C0u, "", "place_cars_in_order", 0);
                break;
                case 2:
                    pp_call_v(0x800F4FECu, "", "assign_drones", 0);
                break;
                case 4:
                    pp_call_v(0x800F4D94u, "", "audio_update_a", 0);
                break;
                case 5:
                    pp_call_v(0x800F4B8Cu, "", "graphics_chunk_b", 0);
                break;
                case 6:
                    pp_call_v(0x800F497Cu, "", "graphics_chunk", 0);
                break;
            }
    }
}

PPRet pp_thunk_track_lighting_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_lighting_setup();
    return r;
}
const PPPortInfo pp_info_track_lighting_setup = { "track_lighting_setup", 0x800F5EF8u, "", 'v', 32, pp_thunk_track_lighting_setup, 'g' };
