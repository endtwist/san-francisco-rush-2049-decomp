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
        v = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 72 /*.a*/)) + 44 /*.s*/));
        info = v + 1780 /*.info*/;
        pp_st_u32(0x80154658u, pp_ld_u32(info + 12 /*.seed*/));
        n = pp_ld_s32(0x80111784u + (u32)pp_ld_s8(info + 8 /*.mode*/) * 4u);
        if (pp_ld_s8(0x80156994u) == 0 && n >= 5)
            n = 5;
        if (pp_ld_s8(info + 8 /*.mode*/) == 3)
            pp_st_s8(0x80154640u, (s8)(n * 4));
        else
            pp_st_s8(0x80154640u, (s8)(n * 2));
        pp_st_s8(0x80154628u, (s8)(pp_ld_s8(info + 9 /*.lim*/) < pp_ld_s8(0x80154640u) - 1 ? (s32)pp_ld_s8(info + 9 /*.lim*/) : pp_ld_s8(0x80154640u) - 1));
        for (i = 0; i < n; i++)
            pp_st_u8(0x80154FD0u + (u32)i * 1u, 0);
        cnt = 6 - pp_ld_s16(0x8014A108u);
        for (i = 0; i < cnt; i++)
            {
again:
                pp_st_u8(0x80154450u + (u32)(i + pp_ld_s16(0x8014A108u)) * 76u + 0 /*.id*/, (u8)pp_irand(54));
                for (j = 0; j < i; j++)
                    if (pp_ld_u8(0x80154450u + (u32)(i + pp_ld_s16(0x8014A108u)) * 76u + 0 /*.id*/) == pp_ld_u8(0x80154450u + (u32)(j + pp_ld_s16(0x8014A108u)) * 76u + 0 /*.id*/))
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
                pp_st_s16(0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + pp_ld_s16(0x8014A108u)) * 76u + 52 /*.skill*/ + (u32)k * 2u, (s16)pp_ld_s32(0x801117C4u + (u32)i * 48u + (u32)k * 4u));
        for (k = 0; k < 12; k++)
            {
                do
                    {
                        x = pp_irand(11);
                    }
                while (k == x);
                for (i = 0; i < cnt; i++)
                    {
                        ({ u32 _t4 = 0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + pp_ld_s16(0x8014A108u)) * 76u + 52 /*.skill*/ + (u32)k * 2u; pp_st_s16(_t4, (s16)(pp_ld_s16(_t4) ^ pp_ld_s16(0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + pp_ld_s16(0x8014A108u)) * 76u + 52 /*.skill*/ + (u32)x * 2u))); });
                        ({ u32 _t5 = 0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + pp_ld_s16(0x8014A108u)) * 76u + 52 /*.skill*/ + (u32)x * 2u; pp_st_s16(_t5, (s16)(pp_ld_s16(_t5) ^ pp_ld_s16(0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + pp_ld_s16(0x8014A108u)) * 76u + 52 /*.skill*/ + (u32)k * 2u))); });
                        ({ u32 _t6 = 0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + pp_ld_s16(0x8014A108u)) * 76u + 52 /*.skill*/ + (u32)k * 2u; pp_st_s16(_t6, (s16)(pp_ld_s16(_t6) ^ pp_ld_s16(0x80154450u + (u32)(pp_ld_s32(_fp + 0 + (u32)i * 4u) + pp_ld_s16(0x8014A108u)) * 76u + 52 /*.skill*/ + (u32)x * 2u))); });
                    }
            }
        for (i = 0; i <= pp_ld_s8(0x80154628u); i++)
            {
                if (pp_ld_s8(info + 8 /*.mode*/) == 3)
                    {
                        pp_st_u8(0x801543D8u + (u32)i * 5u + 0 /*.a*/, (u8)pp_irand((u16)(n - 1)));
                        pp_st_u8(0x801543D8u + (u32)i * 5u + 1 /*.b*/, (u8)(u16)(pp_rand_r(0x80154658u) & 1));
                        pp_st_u8(0x801543D8u + (u32)i * 5u + 2 /*.c*/, (u8)pp_irand(1));
                        if (i != 0)
                            {
                                k = 0;
                                while ((pp_ld_u8(0x801543D8u + (u32)i * 5u + 0 /*.a*/) == pp_ld_u8(0x801543D8u + (u32)(i - 1) * 5u + 0 /*.a*/) && k < n) || pp_ld_u8(0x80154FD0u + pp_ld_u8(0x801543D8u + (u32)i * 5u + 0 /*.a*/) * 1u) == 4)
                                    {
                                        pp_st_u8(0x801543D8u + (u32)i * 5u + 0 /*.a*/, (u8)(pp_ld_u8(0x801543D8u + (u32)i * 5u + 0 /*.a*/) + 1));
                                        if (pp_ld_u8(0x801543D8u + (u32)i * 5u + 0 /*.a*/) >= n)
                                            pp_st_u8(0x801543D8u + (u32)i * 5u + 0 /*.a*/, 0);
                                        k++;
                                    }
                                for (; ; )
                                    {
                                        for (k = 0; k < i; k++)
                                            {
                                                if (pp_ld_u8(0x801543D8u + (u32)i * 5u + 0 /*.a*/) == pp_ld_u8(0x801543D8u + (u32)k * 5u + 0 /*.a*/) && pp_ld_u8(0x801543D8u + (u32)i * 5u + 1 /*.b*/) == pp_ld_u8(0x801543D8u + (u32)k * 5u + 1 /*.b*/) && pp_ld_u8(0x801543D8u + (u32)i * 5u + 2 /*.c*/) == pp_ld_u8(0x801543D8u + (u32)k * 5u + 2 /*.c*/))
                                                    {
                                                        r = (pp_ld_u8(0x801543D8u + (u32)i * 5u + 1 /*.b*/) | (pp_ld_u8(0x801543D8u + (u32)i * 5u + 2 /*.c*/) << 1)) + 1;
                                                        r = pp_rem_s32(r, 4);
                                                        pp_st_u8(0x801543D8u + (u32)i * 5u + 1 /*.b*/, (u8)(r & 1));
                                                        pp_st_u8(0x801543D8u + (u32)i * 5u + 2 /*.c*/, (u8)((r >> 1) & 1));
                                                        break;
                                                    }
                                            }
                                        if (k == i)
                                            break;
                                    }
                            }
                        ({ u32 _t8 = 0x80154FD0u + pp_ld_u8(0x801543D8u + (u32)i * 5u + 0 /*.a*/) * 1u; u8 _o = pp_ld_u8(_t8); u8 _n = (u8)(_o + 1); pp_st_u8(_t8, _n); _o; });
                    }
                else
                    {
                        pp_st_u8(0x801543D8u + (u32)i * 5u + 0 /*.a*/, (u8)pp_rem_s32(i, n));
                        pp_st_u8(0x801543D8u + (u32)i * 5u + 1 /*.b*/, (u8)(i >= n));
                    }
                r = pp_irand(pp_ld_u16(0x80111794u + (u32)pp_ld_s8(info + 8 /*.mode*/) * 4u + 2 /*.lo*/));
                pp_st_u8(0x801543D8u + (u32)i * 5u + 3 /*.d*/, (u8)(r < 4 ? 0 : (r < 7 ? 1 : (r < 9 ? 2 : 3))));
                pp_st_u8(0x801543D8u + (u32)i * 5u + 4 /*.e*/, (u8)pp_irand(pp_ld_u16(0x801117A4u + (u32)pp_ld_s8(info + 8 /*.mode*/) * 4u + 2 /*.lo*/)));
            }
        m = 6 - (pp_ld_s16(0x8014A108u) == 1 ? 0 : 2);
        for (i = 0; i < m; i++)
            {
                pp_st_u16(0x80154450u + (u32)i * 76u + 2 /*.h2*/, (u16)(pp_ld_u8(info + 6 /*.flag6*/) ? (s32)pp_ld_u16(0x80155148u + pp_ld_u8(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 1 /*.b1*/) * 12u + (u32)i * 2u) : 0));
                for (j = 0; j < pp_ld_s8(info + 9 /*.lim*/); j++)
                    {
                        if (pp_ld_u8(info + 6 /*.flag6*/) && j < pp_ld_u8(0x80155140u + pp_ld_u8(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 1 /*.b1*/) * 1u))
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
                                pp_st_u16(0x80154450u + (u32)i * 76u + 2 /*.h2*/, (u16)(pp_ld_u16(0x80154450u + (u32)i * 76u + 2 /*.h2*/) + pp_ld_u8(0x80154450u + (u32)i * 76u + 28 /*.b28*/ + (u32)j * 1u)));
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
                pp_st_u16(0x80154450u + (u32)i * 76u + 2 /*.h2*/, 0);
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
                if (pp_ld_u16(0x80154450u + (u32)pp_ld_s32(_fp + 0 + (u32)i * 4u) * 76u + 2 /*.h2*/) < pp_ld_u16(0x80154450u + (u32)pp_ld_s32(_fp + 0 + (u32)k * 4u) * 76u + 2 /*.h2*/))
                    {
                        pp_st_s32(_fp + 0 + (u32)i * 4u, pp_ld_s32(_fp + 0 + (u32)i * 4u) ^ pp_ld_s32(_fp + 0 + (u32)k * 4u));
                        pp_st_s32(_fp + 0 + (u32)k * 4u, pp_ld_s32(_fp + 0 + (u32)k * 4u) ^ pp_ld_s32(_fp + 0 + (u32)i * 4u));
                        pp_st_s32(_fp + 0 + (u32)i * 4u, pp_ld_s32(_fp + 0 + (u32)i * 4u) ^ pp_ld_s32(_fp + 0 + (u32)k * 4u));
                    }
        for (i = 0; i < 6; i++)
            pp_st_u8(0x80154450u + (u32)pp_ld_s32(_fp + 0 + (u32)i * 4u) * 76u + 1 /*.b1*/, (u8)i);
    }
}

PPRet pp_thunk_circuit_session_rebuild(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_circuit_session_rebuild();
    return r;
}
const PPPortInfo pp_info_circuit_session_rebuild = { "circuit_session_rebuild", 0x800F34D8u, "", 'v', 32, pp_thunk_circuit_session_rebuild, 'g' };
