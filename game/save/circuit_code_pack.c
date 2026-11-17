/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : circuit_code_pack
 *   ROM addr : 0x800F45F8   size: 900 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/near_miss_B80/func_800F45F8_native.c:circuit_code_pack (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/save/circuit_code_pack.c. */
#include "pp_rt.h"

void pp_circuit_code_pack(u32 values, f32 time);

/* circuit_code_pack @ 0x800F45F8: mechanically ported by port.py */
void pp_circuit_code_pack(u32 values, f32 time)
{
    {
        u32 session;
        s32 count;
        s32 i;
        s32 j;
        s32 bit;
        s32 best;
        s32 first;
        s32 second;
        s32 difference;
        session = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 72 /*Player76.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + 1780 * 1u;
        count = 6 - (pp_ld_s16(0x8014A108u) == 1 ? 0 : 2);
        if (pp_ld_u8(0x801543D4u) > 0)
            {
                pp_st_u8(values + 0 * 1u, (u8)(pp_ld_u8(values + 0 * 1u) ^ pp_ld_u8(values + 1 * 1u)));
                pp_st_u8(values + 1 * 1u, (u8)(pp_ld_u8(values + 1 * 1u) ^ pp_ld_u8(values + 0 * 1u)));
                pp_st_u8(values + 0 * 1u, (u8)(pp_ld_u8(values + 0 * 1u) ^ pp_ld_u8(values + 1 * 1u)));
            }
        for (i = 0; i < count; i++)
            {
                bit = pp_ld_s8(0x80154628u) * 3;
                for (j = 0; j < 3; j++)
                    {
                        pp_st_u8(session + 20 /*Session76.packed*/ + (u32)(i * 9 + (bit >> 3)) * 1u, (u8)((pp_ld_u8(session + 20 /*Session76.packed*/ + (u32)(i * 9 + (bit >> 3)) * 1u) & ~(1 << (bit & 7))) | ((pp_ld_u8(values + (u32)i * 1u) & 1) << (bit & 7))));
                        pp_st_u8(values + (u32)i * 1u, (u8)(pp_ld_u8(values + (u32)i * 1u) >> 1));
                        bit++;
                    }
            }
        pp_st_f32(session + 16 /*Session76.score*/, pp_ld_f32(session + 16 /*Session76.score*/) + time);
        pp_st_s8(session + 9 /*Session76.length*/, (s8)(pp_ld_s8(session + 9 /*Session76.length*/) + 1));
        pp_call_v(0x800F34D8u, "", "net_session_update", 0);
        pp_st_s8(0x80154628u, (s8)(pp_ld_s8(0x80154628u) - 1));
        if (pp_ld_s8(session + 9 /*Session76.length*/) >= pp_ld_s8(0x80154640u))
            pp_call_v(0x800F43B8u, "", "circuit_stats_add", 0);
        if (pp_ld_s8(session + 8 /*Session76.mode*/) == 3)
            {
                if (pp_ld_s16(0x8014A108u) == 1)
                    best = pp_ld_u8(0x80154450u + 0 * 76u + 1 /*Ranking76.place*/);
                else
                    best = pp_ld_u8(0x80154450u + 0 * 76u + 1 /*Ranking76.place*/) < pp_ld_u8(0x80154450u + 1 * 76u + 1 /*Ranking76.place*/) ? (s32)pp_ld_u8(0x80154450u + 0 * 76u + 1 /*Ranking76.place*/) : (s32)pp_ld_u8(0x80154450u + 1 * 76u + 1 /*Ranking76.place*/);
                for (i = 0; i < 6; i++)
                    {
                        if (pp_ld_u8(0x80154450u + (u32)i * 76u + 1 /*Ranking76.place*/) == 0)
                            first = i;
                        else
                            if (pp_ld_u8(0x80154450u + (u32)i * 76u + 1 /*Ranking76.place*/) == 1)
                                second = i;
                    }
                difference = pp_ld_u16(0x80154450u + (u32)first * 76u + 2 /*Ranking76.score*/) - pp_ld_u16(0x80154450u + (u32)second * 76u + 2 /*Ranking76.score*/);
                if ((best == 0 && pp_ld_u8(session + 7 /*Session76.level*/) < 5 && difference >= 20) || (best == 0 && pp_ld_u8(session + 7 /*Session76.level*/) < 4 && difference >= 6) || (best < 2 && pp_ld_u8(session + 7 /*Session76.level*/) < 3) || (best < 3 && pp_ld_u8(session + 7 /*Session76.level*/) < 2) || (best < 4 && pp_ld_u8(session + 7 /*Session76.level*/) <= 0))
                    pp_st_u8(session + 7 /*Session76.level*/, (u8)(pp_ld_u8(session + 7 /*Session76.level*/) + 1));
            }
        pp_call_v(0x800CD748u, "i", "pak_note_block_checksum_update", 1, pp_ai(pp_ld_u32(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 72 /*Player76.handle*/)));
    }
}

PPRet pp_thunk_circuit_code_pack(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_circuit_code_pack(a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_circuit_code_pack = { "circuit_code_pack", 0x800F45F8u, "if", 'v', 32, pp_thunk_circuit_code_pack, 'g' };
