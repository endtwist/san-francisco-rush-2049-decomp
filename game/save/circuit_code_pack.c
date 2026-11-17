/*
 * circuit_code_pack — records a circuit race result and levels the session up.
 *
 * `values` points at one result byte per racer (6, or 4 when there is
 * more than one human player). If the current player is not player 0 the
 * first two bytes are swapped. The low 3 bits of each value are written
 * into that racer's 9-byte packed field of the session, at 3-bit slot
 * number s8 0x80154628. The race time is added to the session score and
 * its length is incremented; circuit_session_rebuild is called and the slot
 * counter 0x80154628 is decremented. Once the length reaches the s8 at
 * 0x80154640, circuit_stats_add is called. In session mode 3 the session
 * level is raised by one when the player's placing (the better of the two
 * humans' when there are two) and the score gap between first and second
 * place meet the level's threshold: a win by 20 or more below level 5, a
 * win by 6 or more below level 4, a top-2 place below level 3, a top-3
 * place below level 2, a top-4 place at level 0. It ends by updating the
 * pak note checksum of the player's handle.
 *
 * ROM: 0x800F45F8 (900 bytes)
 */
#include "pp_rt.h"

void pp_circuit_code_pack(u32 values, f32 time);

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
        pp_call_v(0x800F34D8u, "", "circuit_session_rebuild", 0);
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
