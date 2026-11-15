/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : tire_sound_update
 *   ROM addr : 0x800B338C   size: 504 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/tire_sound_update.c (byte-matched; lock src/blob/tire_sound_update.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/tire_sound_update.c (see docs/058). */
#include "pp_rt.h"

void pp_tire_sound_update(void);

/* NOTE: string "MINEG1": 2 copies in the image; the retail code of tire_sound_update addresses 0x8012325C */

/* tire_sound_update @ 0x800B338C: mechanically ported by port.py */
void pp_tire_sound_update(void)
{
    {
        s32 i;
        for ((i = (s32)(157)); (i < 216); (i++))
            {
                pp_st_u16((0x801427C0u + (u32)(i) * 2u), ((u16)(((s32)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)(pp_ld_u32((0x8011B02Cu + (u32)((i - 157)) * 4u)))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)(((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))))), pp_ai((u32)(((s8)(0)))))))));
            }
        for (; (i < 224); (i++))
            {
                pp_st_u16((0x801427C0u + (u32)(i) * 2u), ((u16)(((s32)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)(pp_ld_u32((0x8011AFDCu + (u32)((i - 216)) * 4u)))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)(((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))))), pp_ai((u32)(((s8)(0)))))))));
            }
        for (; (i < 236); (i++))
            {
                pp_st_u16((0x801427C0u + (u32)(i) * 2u), ((u16)(((s32)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)(pp_ld_u32((0x8011AFFCu + (u32)((i - 224)) * 4u)))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)(((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))))), pp_ai((u32)(((s8)(0)))))))));
            }
        if ((((s32)(pp_ld_s8(0x8013FECCu))) || ((s32)(pp_ld_s8(0x8013FECDu)))))
            {
                pp_st_u16((0x801427C0u + (u32)(i) * 2u), ((u16)(((s32)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)(0x8012325Cu)), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)(((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))))), pp_ai((u32)(((s8)(0)))))))));
                (i++);
            }
        for (; (i < 386); (i++))
            {
                pp_st_u16((0x801427C0u + (u32)(i) * 2u), ((u16)(((s32)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)(pp_ld_u32((0x8011B118u + (u32)((i - 236)) * 4u)))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)(((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))))), pp_ai((u32)(((s8)(0)))))))));
            }
        pp_call_v(0x800B2DF8u, "", "engine_sound_update", 0);
    }
}

PPRet pp_thunk_tire_sound_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tire_sound_update();
    return r;
}
const PPPortInfo pp_info_tire_sound_update = { "tire_sound_update", 0x800B338Cu, "", 'v', 32, pp_thunk_tire_sound_update, 'g' };
