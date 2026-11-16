/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : scene_cleanup_slots
 *   ROM addr : 0x800C70BC   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/scene_cleanup_slots.c (byte-matched; lock src/blob/scene_cleanup_slots.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/scene_cleanup_slots.c (see docs/058). */
#include "pp_rt.h"

void pp_scene_cleanup_slots(void);

/* scene_cleanup_slots @ 0x800C70BC: mechanically ported by port.py */
void pp_scene_cleanup_slots(void)
{
    {
        pp_call_v(0x800AC840u, "i", "slot_deactivate", 1, pp_ai((u32)(((s32)pp_call_i(0x80097694u, "ii", "func_80097694", 2, pp_ai((u32)(54)), pp_ai((u32)(((s8)((-1))))))))));
        pp_call_v(0x800AC840u, "i", "slot_deactivate", 1, pp_ai((u32)(((s32)pp_call_i(0x80097694u, "ii", "func_80097694", 2, pp_ai((u32)(58)), pp_ai((u32)(((s8)((-1))))))))));
        pp_call_v(0x800AC840u, "i", "slot_deactivate", 1, pp_ai((u32)(((s32)pp_call_i(0x80097694u, "ii", "func_80097694", 2, pp_ai((u32)(59)), pp_ai((u32)(((s8)((-1))))))))));
    }
}

PPRet pp_thunk_scene_cleanup_slots(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_cleanup_slots();
    return r;
}
const PPPortInfo pp_info_scene_cleanup_slots = { "scene_cleanup_slots", 0x800C70BCu, "", 'v', 32, pp_thunk_scene_cleanup_slots, 'g' };
