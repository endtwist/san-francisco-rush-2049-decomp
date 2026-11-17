/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : target_knockdown_start
 *   ROM addr : 0x8010D9CC   size: 300 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010D9CC.c (byte-matched; lock src/blob/func_8010D9CC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/target_knockdown_start.c (see docs/058). */
#include "pp_rt.h"

void pp_target_knockdown_start(u32 arg0);

/* target_knockdown_start @ 0x8010D9CC: mechanically ported by port.py */
void pp_target_knockdown_start(u32 arg0)
{
    PP_FRAME(_fp, 16);
    {
        u32 temp_v0;
        u32 sp30;
        u32 temp_v0_2;
        u32 head;
        sp30 = (u32)(pp_ld_s16(arg0 + 16 * 1u) * 48) * 1u + 0x80117530u;
        pp_st_s16(arg0 + 90 * 1u, 7);
        temp_v0 = pp_call_i(0x80090284u, "", "effect_node_alloc", 0);
        if (temp_v0 != 0)
            {
                pp_st_s16(temp_v0 + 4 /*BNode.active*/, 0);
                pp_st_s32(temp_v0 + 20 /*BNode.stat*/, pp_ld_s32(sp30 + 12 * 1u));
                pp_st_u32(temp_v0 + 12 /*BNode.owner*/, arg0);
                pp_st_f32(temp_v0 + 16 /*BNode.timer*/, pp_ld_f32(0x801249BCu));
                temp_v0_2 = 0x80152818u + (u32)pp_ld_s8(arg0 + 92 * 1u) * 952u;
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(temp_v0_2 + 20 * 1u) * 0.125f);
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(temp_v0_2 + 24 * 1u) * 0.125f);
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(temp_v0_2 + 28 * 1u) * 0.125f);
                pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai(_fp + 0 + 0 * 4u), pp_ai(arg0 + 20 * 1u));
                pp_st_u8(arg0 + 4 * 1u, (u8)(pp_ld_u8(arg0 + 4 * 1u) & 65529));
                head = 0x801391F0u;
                pp_st_u32(temp_v0 + 0 /*BNode.next*/, pp_ld_u32(head));
                pp_st_u32(head, temp_v0);
                pp_call_v(0x800FEA00u, "iiii", "car_sfx_play_at", 4, pp_ai((u32)pp_ld_s32(0x8011754Cu + (u32)(pp_ld_s16(arg0 + 16 * 1u) * 48) * 1u)), pp_ai((u32)(s32)pp_ld_s8(arg0 + 92 * 1u)), pp_ai(arg0 + 56 * 1u), pp_ai(2));
            }
    }
}

PPRet pp_thunk_target_knockdown_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_target_knockdown_start(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_target_knockdown_start = { "target_knockdown_start", 0x8010D9CCu, "i", 'v', 32, pp_thunk_target_knockdown_start, 'g' };
