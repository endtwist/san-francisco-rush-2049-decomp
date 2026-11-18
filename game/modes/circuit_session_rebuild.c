/*
 * circuit_session_rebuild — rebuilds the circuit session from the local player's saved session record.
 *
 * Reads the session record (profile data +1780) of the local player and seeds the
 * generator at 0x80154658 from it. From the record's mode it works out the number of
 * tracks and the schedule length (0x80154640, 0x80154628). It picks distinct random ids
 * (0..54) for the computer opponents, shuffles their skill tables (from 0x801117C4) among
 * them, and builds the schedule rows at 0x801543D8 (5 bytes per race: track, direction,
 * extra flags and two random choices; in mode 3 each track is used at most four times and
 * consecutive races differ). It then fills the six standings rows at 0x80154450 (76 bytes
 * each): the scores come from the record's stored values (the 0x80155148 table) when its
 * flag is set, otherwise from the packed result bits, and the rows are ranked by score.
 * The file holds private copies of the generator step (rand_r, ROM 0x800D50E4) and the
 * bounded random helper.
 *
 * ROM: 0x800F34D8 (3568 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "records.h"

static s32 pp_rand_r(u32 seed);
static u16 pp_irand(u16 max);
void pp_circuit_session_rebuild(void);

static /* rand_r @ 0x800D50E4 */
s32 pp_rand_r(u32 seed)
{
    {
        pp_st_u32(seed, pp_ld_u32(seed) * 1103515245 + 12345);
        return (s32)((pp_ld_u32(seed) >> 16) & 32767);
    }
}

static /* irand: random value in 0..max from the session generator */
u16 pp_irand(u16 max)
{
    {
        return (u16)pp_rem_u32((u32)pp_rand_r(0x80154658u), (u32)(max + 1));
    }
}

/* circuit_session_rebuild @ 0x800F34D8 */
void pp_circuit_session_rebuild(void)
{
    PP_FRAME(_fp, 32);
    {
        s32 n;
        s32 i;
        s32 k;
        s32 j;
        s32 r;
        s32 cnt;
        s32 m;
        s32 x;
        u32 v;
        u32 info;
        v = pp_ld_u32(pp_ld_u32(pp_ld_u32(LD(players, pp_ld_u8(0x801543D4u), handle)) + 44 /*.s*/));
        info = v + 1780 /*.info*/;
        ST(g_circuit.seed, LDR(ghost_49188, info, seed));
        n = LD(circuit_mode, LDR(ghost_49188, info, mode), track_count);
        if (pp_ld_s8(0x80156994u) == 0 && n >= 5)
            n = 5;
        if (LDR(ghost_49188, info, mode) == 3)
            pp_st_s8(0x80154640u, (s8)(n * 4));
        else
            pp_st_s8(0x80154640u, (s8)(n * 2));
        ST(g_circuit.race_index, (s8)(LDR(ghost_49188, info, lim) < pp_ld_s8(0x80154640u) - 1 ? (s32)LDR(ghost_49188, info, lim) : pp_ld_s8(0x80154640u) - 1));
        for (i = 0; i < n; i++)
            pp_st_u8(0x80154FD0u + (u32)i * 1u, 0);
        cnt = 6 - LD(g_num_humans);
        for (i = 0; i < cnt; i++)
            {
again:
                pp_st_u8(0x80154450u + (u32)(i + LD(g_num_humans)) * 76u + 0 /*.id*/, (u8)pp_irand(54));
                for (j = 0; j < i; j++)
                    if (pp_ld_u8(0x80154450u + (u32)(i + LD(g_num_humans)) * 76u + 0 /*.id*/) == pp_ld_u8(0x80154450u + (u32)(j + LD(g_num_humans)) * 76u + 0 /*.id*/))
                        goto again;
            }
        for (i = 0; i < cnt; i++)
            pp_st_s32(_fp + 0 + (u32)i * 4u, i);
        for (i = 0; i < cnt; i++)
            {
                do
                    {
                        k = pp_irand((u16)(cnt - 1));
                    }
                while (i == k);
                pp_st_s32(_fp + 0 + (u32)i * 4u, pp_ld_s32(_fp + 0 + (u32)i * 4u) ^ pp_ld_s32(_fp + 0 + (u32)k * 4u));
                pp_st_s32(_fp + 0 + (u32)k * 4u, pp_ld_s32(_fp + 0 + (u32)k * 4u) ^ pp_ld_s32(_fp + 0 + (u32)i * 4u));
                pp_st_s32(_fp + 0 + (u32)i * 4u, pp_ld_s32(_fp + 0 + (u32)i * 4u) ^ pp_ld_s32(_fp + 0 + (u32)k * 4u));
            }
        for (i = 0; i < cnt; i++)
            for (k = 0; k != 12; k++)
                pp_st_s16(0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + LD(g_num_humans)) * 76u + 52 /*.skill*/ + (u32)k * 2u, (s16)pp_ld_s32(0x801117C4u + (u32)i * 48u + (u32)k * 4u));
        for (k = 0; k < 12; k++)
            {
                do
                    {
                        x = pp_irand(11);
                    }
                while (k == x);
                for (i = 0; i < cnt; i++)
                    {
                        ({ u32 _t4 = 0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + LD(g_num_humans)) * 76u + 52 /*.skill*/ + (u32)k * 2u; pp_st_s16(_t4, (s16)(pp_ld_s16(_t4) ^ pp_ld_s16(0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + LD(g_num_humans)) * 76u + 52 /*.skill*/ + (u32)x * 2u))); });
                        ({ u32 _t5 = 0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + LD(g_num_humans)) * 76u + 52 /*.skill*/ + (u32)x * 2u; pp_st_s16(_t5, (s16)(pp_ld_s16(_t5) ^ pp_ld_s16(0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + LD(g_num_humans)) * 76u + 52 /*.skill*/ + (u32)k * 2u))); });
                        ({ u32 _t6 = 0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + LD(g_num_humans)) * 76u + 52 /*.skill*/ + (u32)k * 2u; pp_st_s16(_t6, (s16)(pp_ld_s16(_t6) ^ pp_ld_s16(0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + LD(g_num_humans)) * 76u + 52 /*.skill*/ + (u32)x * 2u))); });
                    }
            }
        for (i = 0; i <= LD(g_circuit.race_index); i++)
            {
                if (LDR(ghost_49188, info, mode) == 3)
                    {
                        ST(circuit_schedule, i, track, (u8)pp_irand((u16)(n - 1)));
                        ST(circuit_schedule, i, direction, (u8)(u16)(pp_rand_r(0x80154658u) & 1));
                        ST(circuit_schedule, i, mirror, (u8)pp_irand(1));
                        if (i != 0)
                            {
                                k = 0;
                                while ((LD(circuit_schedule, i, track) == LD(circuit_schedule, i - 1, track) && k < n) || pp_ld_u8(0x80154FD0u + LD(circuit_schedule, i, track) * 1u) == 4)
                                    {
                                        ST(circuit_schedule, i, track, (u8)(LD(circuit_schedule, i, track) + 1));
                                        if (LD(circuit_schedule, i, track) >= n)
                                            ST(circuit_schedule, i, track, 0);
                                        k++;
                                    }
                                for (; ; )
                                    {
                                        for (k = 0; k < i; k++)
                                            {
                                                if (LD(circuit_schedule, i, track) == LD(circuit_schedule, k, track) && LD(circuit_schedule, i, direction) == LD(circuit_schedule, k, direction) && LD(circuit_schedule, i, mirror) == LD(circuit_schedule, k, mirror))
                                                    {
                                                        r = (LD(circuit_schedule, i, direction) | (LD(circuit_schedule, i, mirror) << 1)) + 1;
                                                        r = pp_rem_s32(r, 4);
                                                        ST(circuit_schedule, i, direction, (u8)(r & 1));
                                                        ST(circuit_schedule, i, mirror, (u8)((r >> 1) & 1));
                                                        break;
                                                    }
                                            }
                                        if (k == i)
                                            break;
                                    }
                            }
                        ({ u32 _t8 = 0x80154FD0u + LD(circuit_schedule, i, track) * 1u; u8 _o = pp_ld_u8(_t8); u8 _n = (u8)(_o + 1); pp_st_u8(_t8, _n); _o; });
                    }
                else
                    {
                        ST(circuit_schedule, i, track, (u8)pp_rem_s32(i, n));
                        ST(circuit_schedule, i, direction, (u8)(i >= n));
                    }
                r = pp_irand(LD(arr_80111794, LDR(ghost_49188, info, mode), lo));
                pp_st_u8(0x801543D8u + (u32)i * 5u + 3 /*.d*/, (u8)(r < 4 ? 0 : (r < 7 ? 1 : (r < 9 ? 2 : 3))));
                pp_st_u8(0x801543D8u + (u32)i * 5u + 4 /*.e*/, (u8)pp_irand(LD(arr_801117A4, LDR(ghost_49188, info, mode), lo)));
            }
        m = 6 - (LD(g_num_humans) == 1 ? 0 : 2);
        for (i = 0; i < m; i++)
            {
                ST(gShadowTextureId, i, h2, (u16)(LDR(ghost_49188, info, flag6) ? (s32)pp_ld_u16(0x80155148u + LD(players, pp_ld_u8(0x801543D4u), port) * 12u + (u32)i * 2u) : 0));
                for (j = 0; j < LDR(ghost_49188, info, lim); j++)
                    {
                        if (LDR(ghost_49188, info, flag6) && j < pp_ld_u8(0x80155140u + LD(players, pp_ld_u8(0x801543D4u), port) * 1u))
                            {
                                pp_st_u8(0x80154450u + (u32)i * 76u + 4 /*.b4*/ + (u32)j * 1u, 6);
                                pp_st_u8(0x80154450u + (u32)i * 76u + 28 /*.b28*/ + (u32)j * 1u, 0);
                            }
                        else
                            {
                                pp_st_u8(0x80154450u + (u32)i * 76u + 4 /*.b4*/ + (u32)j * 1u, 0);
                                for (r = 0, x = j * 3; r < 3; r++, x++)
                                    pp_st_u8(0x80154450u + (u32)i * 76u + 4 /*.b4*/ + (u32)j * 1u, (u8)(pp_ld_u8(0x80154450u + (u32)i * 76u + 4 /*.b4*/ + (u32)j * 1u) | (((pp_ld_u8(info + 20 /*.bits*/ + (u32)(i * 9 + (x >> 3)) * 1u) >> (x & 7 & 31)) & 1) << (r & 31))));
                                pp_st_u8(0x80154450u + (u32)i * 76u + 28 /*.b28*/ + (u32)j * 1u, (u8)pp_ld_s32(0x8011176Cu + pp_ld_u8(0x80154450u + (u32)i * 76u + 4 /*.b4*/ + (u32)j * 1u) * 4u));
                                ST(gShadowTextureId, i, h2, (u16)(LD(gShadowTextureId, i, h2) + pp_ld_u8(0x80154450u + (u32)i * 76u + 28 /*.b28*/ + (u32)j * 1u)));
                            }
                    }
                for (; j < pp_ld_s8(0x80154640u); j++)
                    {
                        pp_st_u8(0x80154450u + (u32)i * 76u + 4 /*.b4*/ + (u32)j * 1u, 6);
                        pp_st_u8(0x80154450u + (u32)i * 76u + 28 /*.b28*/ + (u32)j * 1u, 0);
                    }
            }
        for (; i < 6; i++)
            {
                ST(gShadowTextureId, i, h2, 0);
                for (j = 0; j < pp_ld_s8(0x80154640u); j++)
                    {
                        pp_st_u8(0x80154450u + (u32)i * 76u + 4 /*.b4*/ + (u32)j * 1u, 6);
                        pp_st_u8(0x80154450u + (u32)i * 76u + 28 /*.b28*/ + (u32)j * 1u, 0);
                    }
            }
        for (i = 0; i < 6; i++)
            pp_st_s32(_fp + 0 + (u32)i * 4u, i);
        for (i = 0; i < 5; i++)
            for (k = i + 1; k < 6; k++)
                if (LD(gShadowTextureId, pp_ld_s32(_fp + 0 + (u32)i * 4u), h2) < LD(gShadowTextureId, pp_ld_s32(_fp + 0 + (u32)k * 4u), h2))
                    {
                        pp_st_s32(_fp + 0 + (u32)i * 4u, pp_ld_s32(_fp + 0 + (u32)i * 4u) ^ pp_ld_s32(_fp + 0 + (u32)k * 4u));
                        pp_st_s32(_fp + 0 + (u32)k * 4u, pp_ld_s32(_fp + 0 + (u32)k * 4u) ^ pp_ld_s32(_fp + 0 + (u32)i * 4u));
                        pp_st_s32(_fp + 0 + (u32)i * 4u, pp_ld_s32(_fp + 0 + (u32)i * 4u) ^ pp_ld_s32(_fp + 0 + (u32)k * 4u));
                    }
        for (i = 0; i < 6; i++)
            ST(gShadowTextureId, pp_ld_s32(_fp + 0 + (u32)i * 4u), place, (u8)i);
    }
}

PPRet pp_thunk_circuit_session_rebuild(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_circuit_session_rebuild();
    return r;
}
const PPPortInfo pp_info_circuit_session_rebuild = { "circuit_session_rebuild", 0x800F34D8u, "", 'v', 32, pp_thunk_circuit_session_rebuild, 'g' };
