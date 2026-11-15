/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800A5A40
 *   ROM addr : 0x800A5A40   size: 252 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/game_C39/func_800A5A40.bounds.c:func_800A5A40 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800A5A40.c. */
#include "pp_rt.h"

void pp_func_800A5A40(void);

/* func_800A5A40 @ 0x800A5A40: mechanically ported by port.py */
void pp_func_800A5A40(void)
{
    {
        u16 width;
        u16 height;
        pp_st_u8(0x80146204u, ((u8)(1)));
        pp_st_u8(0x8017A63Cu, ((u8)(0)));
        pp_call_v(0x800A5908u, "iiiifffff", "arb_rate_set", 9, pp_ai((u32)(0)), pp_ai((u32)(((u32)(0x8011EA30u)))), pp_ai((u32)(0x80149870u)), pp_ai((u32)(pp_ld_u32(0x80154188u))), pp_af(0x0.0p+0f), pp_af(((f32)(pp_ld_s32(0x8002AFC0u)))), pp_af(((f32)(pp_ld_s32(0x8002AFC4u)))), pp_af(((f32)((pp_div_s32(pp_ld_s32(0x8002AFC0u), 2))))), pp_af(((f32)((pp_div_s32(pp_ld_s32(0x8002AFC4u), 2))))));
        (height = (u16)(pp_ld_u16(0x8002AFC6u)));
        (width = (u16)(pp_ld_u16(0x8002AFC2u)));
        pp_st_u16(((0x80149870u + 0 /*Bounds.value*/) + (u32)(0) * 2u), ((u16)(0)));
        pp_st_u16(((0x80149870u + 0 /*Bounds.value*/) + (u32)(1) * 2u), ((u16)(0)));
        pp_st_u32(((0x8017A510u + (u32)(0) * 72u) + 0 /*Record.first*/), ((u32)(0x8011EA30u)));
        pp_st_u32(((0x8017A510u + (u32)(0) * 72u) + 4 /*Record.bounds*/), 0x80149870u);
        pp_st_u16(((0x80149870u + 0 /*Bounds.value*/) + (u32)(3) * 2u), height);
        pp_st_u16(((0x80149870u + 0 /*Bounds.value*/) + (u32)(2) * 2u), width);
    }
}

PPRet pp_thunk_func_800A5A40(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A5A40();
    return r;
}
const PPPortInfo pp_info_func_800A5A40 = { "func_800A5A40", 0x800A5A40u, "", 'v', 32, pp_thunk_func_800A5A40, 'g' };
