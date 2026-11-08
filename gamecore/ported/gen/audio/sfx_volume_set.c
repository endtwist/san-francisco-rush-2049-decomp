/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sfx_volume_set
 *   ROM addr : 0x800B2828   size: 256 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sfx_volume_set.c (byte-matched; lock src/blob/sfx_volume_set.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sfx_volume_set.c (see docs/058). */
#include "pp_rt.h"

void pp_sfx_volume_set(s16 slot, s16 car, s8 model);

/* sfx_volume_set @ 0x800B2828: mechanically ported by port.py */
void pp_sfx_volume_set(s16 slot, s16 car, s8 model)
{
    PP_FRAME(_fp, 24);
    {
        s32 i;
        s32 j;
        s32 k;
        (k = (s32)((((s32)(slot)) * 3)));
        for ((j = (s32)(0)); (j < 3); ((++j), (++k)))
            {
                ((s32)pp_call_i(0x80004990u, "iiii", "sprintf", 4, pp_ai((u32)((_fp + 0))), pp_ai((u32)(((u32)(0x801233B8u)))), pp_ai((u32)(pp_ld_u32((0x80110D3Cu + (u32)(car) * 4u)))), pp_ai((u32)(pp_ld_u32((0x8011B42Cu + (u32)(j) * 4u))))));
                pp_st_u16((0x801427C0u + (u32)(k) * 2u), ((u16)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)((_fp + 0))), pp_ai((u32)(((s8)(((s32)(model)))))), pp_ai((u32)(((s8)(((s32)(model)))))), pp_ai((u32)(1)))));
            }
    }
}

PPRet pp_thunk_sfx_volume_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sfx_volume_set((s16)a[0].v.i, (s16)a[1].v.i, (s8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_sfx_volume_set = { "sfx_volume_set", 0x800B2828u, "iii", 'v', 32, pp_thunk_sfx_volume_set, 'g' };
