/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_bank_load
 *   ROM addr : 0x800B0F68   size: 364 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sound_bank_load.c (byte-matched; lock src/blob/sound_bank_load.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sound_bank_load.c (see docs/058). */
#include "pp_rt.h"

u32 pp_sound_bank_load(u32 name, u32 out, s8 lo, s8 hi);

/* sound_bank_load @ 0x800B0F68: mechanically ported by port.py */
u32 pp_sound_bank_load(u32 name, u32 out, s8 lo, s8 hi)
{
    PP_FRAME(_fp, 32);
    {
        s32 i;
        u32 found = (u32)(((u32)(0)));
        pp_call_i(0x800A473Cu, "ii", "func_800A473C", 2, pp_ai((u32)((_fp + 0))), pp_ai((u32)(name)));
        if ((((s32)(lo)) < 0))
            {
                (lo = (s8)(((s8)(0))));
            }
        if (((((s32)(hi)) < 0) || (((s32)(hi)) >= ((s32)(pp_ld_u8(0x80140BDCu))))))
            {
                (hi = (s8)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))));
            }
        for ((i = (s32)(((s32)(lo)))); (i <= ((s32)(hi))); (i++))
            {
                if ((((s32)(((s8)pp_call_i(0x80092D80u, "i", "func_80092D80", 1, pp_ai((u32)(i)))))) == 0))
                    {
                        continue;
                    }
                (found = (u32)(((u32)(pp_call_i(0x80092C58u, "iiiii", "entity_name_copy", 5, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)(pp_ld_u32(((0x80138670u + (u32)(i) * 8u) + 0 /*.base*/)))))), pp_ai((u32)(pp_ld_u32(((0x80138670u + (u32)(i) * 8u) + 4 /*.count*/)))), pp_ai((u32)(((u32)(24)))), pp_ai((u32)(0x8009508Cu)))))));
                if ((found != ((u32)(0))))
                    {
                        break;
                    }
            }
        if ((found == ((u32)(0))))
            {
                pp_st_u16(out, ((u16)(0)));
                return ((u32)(0));
            }
        pp_st_u16(out, ((u16)(((pp_div_s32((((s32)((u32)(found) - (u32)(pp_ld_u32(((0x80138670u + (u32)(i) * 8u) + 0 /*.base*/)))) / 1)), 24)) | ((i << 10))))));
        return found;
    }
}

PPRet pp_thunk_sound_bank_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sound_bank_load((u32)a[0].v.i, (u32)a[1].v.i, (s8)a[2].v.i, (s8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_sound_bank_load = { "sound_bank_load", 0x800B0F68u, "iiii", 'i', 32, pp_thunk_sound_bank_load, 'g' };
