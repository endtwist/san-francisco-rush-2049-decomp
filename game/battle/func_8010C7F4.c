/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010C7F4
 *   ROM addr : 0x8010C7F4   size: 384 bytes   image: game (0x80086A50)
 *   subsystem: battle
 *   source   : SFRush2049-decomp/src/blob/func_8010C7F4.c (byte-matched; lock src/blob/func_8010C7F4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010C7F4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8010C7F4(u32 arg0);

/* func_8010C7F4 @ 0x8010C7F4: mechanically ported by port.py */
void pp_func_8010C7F4(u32 arg0)
{
    PP_FRAME(_fp, 24);
    {
        s32 pad;
        u32 car;
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(0x8014A890u))) + (u32)((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((92)) * 1u))))))) * 2056)) * 1u))))))) == 0))
            {
                (car = (u32)((0x80152818u + (u32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((92)) * 1u)))))) * 952u)));
                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(car))) + (u32)((900)) * 1u))))))) == 5))
                    {
                        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((68)) * 1u))))) - pp_ld_f32(((u32)((((u32)(((u32)(car))) + (u32)((8)) * 1u)))))));
                        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((72)) * 1u))))) - pp_ld_f32(((u32)((((u32)(((u32)(car))) + (u32)((12)) * 1u)))))));
                        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((76)) * 1u))))) - pp_ld_f32(((u32)((((u32)(((u32)(car))) + (u32)((16)) * 1u)))))));
                        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))), pp_ai((u32)(((u32)(((u32)(car))) + (u32)(44) * 1u))));
                        if ((pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)) >= 0x0.0p+0f))
                            {
                                ((s32)pp_call_i(0x8038D3A4u, "iii", "func_8038d3a4", 3, pp_ai((u32)((0x80152818u + (u32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((101)) * 1u)))))) * 952u))), pp_ai((u32)(car)), pp_ai((u32)(280))));
                            }
                        else
                            {
                                ((s32)pp_call_i(0x8038D3A4u, "iii", "func_8038d3a4", 3, pp_ai((u32)((0x80152818u + (u32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((101)) * 1u)))))) * 952u))), pp_ai((u32)(car)), pp_ai((u32)(800))));
                            }
                    }
                else
                    {
                        ((s32)pp_call_i(0x8038D3A4u, "iii", "func_8038d3a4", 3, pp_ai((u32)((0x80152818u + (u32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((101)) * 1u)))))) * 952u))), pp_ai((u32)(car)), pp_ai((u32)(800))));
                    }
                ({ u32 _t1 = ((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))); pp_st_u8(_t1, (u8)((s32)pp_ld_u8(_t1) & (s32)(65533))); });
                pp_call_v(0x800FEA00u, "iiii", "stat_lap_split", 4, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(0x8011754Cu))) + (u32)((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u))))))) * 48)) * 1u))))))), pp_ai((u32)(((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((92)) * 1u))))))))), pp_ai((u32)(((u32)(((u32)(arg0))) + (u32)(56) * 1u))), pp_ai((u32)(2)));
            }
    }
}

PPRet pp_thunk_func_8010C7F4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010C7F4((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010C7F4 = { "func_8010C7F4", 0x8010C7F4u, "i", 'v', 32, pp_thunk_func_8010C7F4, 'g' };
