/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : viewport_fullscreen_set
 *   ROM addr : 0x800A5A40   size: 252 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/game_C39/viewport_fullscreen_set.bounds.c:viewport_fullscreen_set (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/camera/viewport_fullscreen_set.c. */
#include "pp_rt.h"

void pp_viewport_fullscreen_set(void);

/* viewport_fullscreen_set @ 0x800A5A40: mechanically ported by port.py */
void pp_viewport_fullscreen_set(void)
{
    {
        u16 width;
        u16 height;
        pp_st_u8(0x80146204u, 1);
        pp_st_u8(0x8017A63Cu, 0);
        pp_call_v(0x800A5908u, "iiiifffff", "view_setup", 9, pp_ai(0), pp_ai(0x8011EA30u), pp_ai(0x80149870u), pp_ai(pp_ld_u32(0x80154188u)), pp_af(0.0f), pp_af((f32)pp_ld_s32(0x8002AFC0u)), pp_af((f32)pp_ld_s32(0x8002AFC4u)), pp_af((f32)pp_div_s32(pp_ld_s32(0x8002AFC0u), 2)), pp_af((f32)pp_div_s32(pp_ld_s32(0x8002AFC4u), 2)));
        height = pp_ld_u16(0x8002AFC6u);
        width = pp_ld_u16(0x8002AFC2u);
        pp_st_u16(0x80149870u + 0 /*Bounds.value*/ + 0 * 2u, 0);
        pp_st_u16(0x80149870u + 0 /*Bounds.value*/ + 1 * 2u, 0);
        pp_st_u32(0x8017A510u + 0 * 72u + 0 /*Record.first*/, 0x8011EA30u);
        pp_st_u32(0x8017A510u + 0 * 72u + 4 /*Record.bounds*/, 0x80149870u);
        pp_st_u16(0x80149870u + 0 /*Bounds.value*/ + 3 * 2u, height);
        pp_st_u16(0x80149870u + 0 /*Bounds.value*/ + 2 * 2u, width);
    }
}

PPRet pp_thunk_viewport_fullscreen_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_viewport_fullscreen_set();
    return r;
}
const PPPortInfo pp_info_viewport_fullscreen_set = { "viewport_fullscreen_set", 0x800A5A40u, "", 'v', 32, pp_thunk_viewport_fullscreen_set, 'g' };
