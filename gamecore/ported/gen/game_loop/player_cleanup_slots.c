/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : player_cleanup_slots
 *   ROM addr : 0x800C90E0   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/player_cleanup_slots.c (byte-matched; lock src/blob/player_cleanup_slots.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/player_cleanup_slots.c (see docs/058). */
#include "pp_rt.h"

void pp_player_cleanup_slots(void);

/* player_cleanup_slots @ 0x800C90E0: mechanically ported by port.py */
void pp_player_cleanup_slots(void)
{
    {
        s32 temp_v0;
        s32 temp_v0_2;
        s32 var_s0;
        (var_s0 = (s32)(0));
        do
            {
                (temp_v0 = (s32)(((s32)pp_call_i(0x80097694u, "ii", "func_80097694", 2, pp_ai((u32)((var_s0 + 38))), pp_ai((u32)(((s8)((-1)))))))));
                if ((temp_v0 >= 0))
                    {
                        pp_call_v(0x800AC840u, "i", "slot_deactivate", 1, pp_ai((u32)(temp_v0)));
                    }
                (temp_v0_2 = (s32)(((s32)pp_call_i(0x80097694u, "ii", "func_80097694", 2, pp_ai((u32)((var_s0 + 22))), pp_ai((u32)(((s8)((-1)))))))));
                if ((temp_v0_2 >= 0))
                    {
                        pp_call_v(0x800AC840u, "i", "slot_deactivate", 1, pp_ai((u32)(temp_v0_2)));
                    }
                (var_s0 = (s32)((s32)var_s0 + (s32)(1)));
            }
        while ((var_s0 != 16));
    }
}

PPRet pp_thunk_player_cleanup_slots(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_player_cleanup_slots();
    return r;
}
const PPPortInfo pp_info_player_cleanup_slots = { "player_cleanup_slots", 0x800C90E0u, "", 'v', 32, pp_thunk_player_cleanup_slots, 'g' };
