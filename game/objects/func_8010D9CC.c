/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010D9CC
 *   ROM addr : 0x8010D9CC   size: 300 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010D9CC.c (byte-matched; lock src/blob/func_8010D9CC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010D9CC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8010D9CC(u32 arg0);

/* func_8010D9CC @ 0x8010D9CC: mechanically ported by port.py */
void pp_func_8010D9CC(u32 arg0)
{
    PP_FRAME(_fp, 16);
    {
        u32 temp_v0;
        u32 sp30;
        u32 temp_v0_2;
        u32 head;
        (sp30 = (u32)(((u32)(((u32)(((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u))))))) * 48))) * 1u + (u32)(((u32)(0x80117530u))))))));
        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((90)) * 1u)))), ((s16)(7)));
        (temp_v0 = (u32)(pp_call_i(0x80090284u, "", "func_80090284", 0)));
        if ((temp_v0 != ((u32)((((u32)(0)))))))
            {
                pp_st_s16((temp_v0 + 4 /*BNode.active*/), ((s16)(0)));
                pp_st_s32((temp_v0 + 20 /*BNode.stat*/), ((s32)(pp_ld_s32(((u32)((((u32)(((u32)(sp30))) + (u32)((12)) * 1u))))))));
                pp_st_u32((temp_v0 + 12 /*BNode.owner*/), arg0);
                pp_st_f32((temp_v0 + 16 /*BNode.timer*/), ((f32)(pp_ld_f32(0x801249BCu))));
                (temp_v0_2 = (u32)((0x80152818u + (u32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((92)) * 1u)))))) * 952u)));
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((20)) * 1u))))) * 0x1.0000000000000p-3f));
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((24)) * 1u))))) * 0x1.0000000000000p-3f));
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((28)) * 1u))))) * 0x1.0000000000000p-3f));
                pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai((u32)(((_fp + 0) + (u32)(0) * 4u))), pp_ai((u32)(((u32)(((u32)(arg0))) + (u32)(20) * 1u))));
                pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))), ((u8)(((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u))))))) & 65529)))));
                (head = (u32)(0x801391F0u));
                pp_st_u32((temp_v0 + 0 /*BNode.next*/), pp_ld_u32(head));
                pp_st_u32(head, temp_v0);
                pp_call_v(0x800FEA00u, "iiii", "stat_lap_split", 4, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(0x8011754Cu))) + (u32)(((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u))))))) * 48))) * 1u))))))), pp_ai((u32)(((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((92)) * 1u))))))))), pp_ai((u32)(((u32)(((u32)(arg0))) + (u32)(56) * 1u))), pp_ai((u32)(2)));
            }
    }
}

PPRet pp_thunk_func_8010D9CC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010D9CC((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010D9CC = { "func_8010D9CC", 0x8010D9CCu, "i", 'v', 32, pp_thunk_func_8010D9CC, 'g' };
