/*
 * set_catchup — rubber-band catch-up: scales each drone car by how far it
 * is behind the leader.
 *
 * With a single human player below difficulty 5, or with 0x80150F14 clear,
 * every slot of 0x80153E88 whose flag byte (+7) is 0 or 6 gets scale
 * (car+0x400) 1.0. Otherwise the leading active car is the one with the
 * largest distance (record +0x100) among cars that are active, have state
 * below 2 and are kind 2 (or difficulty 5). Each of those cars then gets
 * s = 1 + 0.1 * gap / 1500 (1.1 when the gap to the leader exceeds 1500),
 * turned into 1 + (1 - s) / 2 when 0x80150F14 is 1, and its scale moves
 * 3% toward s each call (scale * 0.97 + s * 0.03).
 *
 * ROM: 0x800DE860 (844 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_set_catchup(void);


void pp_set_catchup(void)
{
    {
        s16 i;
        s16 best;
        s32 j;
        f32 s;
        f32 d;
        f32 bd;
        f32 k1;
        f32 k2;
        if ((LD(g_num_humans) == 1 && LD(g_diff) < 5) || pp_ld_s8(0x80150F14u) == 0)
            {
                for (j = 0; j < 6; j++)
                    {
                        if (LD(slots, j, kind) == 0 || LD(slots, j, kind) == 6)
                            {
                                ST(cars, j, scale, 1.0f);
                            }
                    }
            }
        else
            {
                best = -1;
                for (i = 0; i < 6; i++)
                    {
                        if (LD(cars, i, in_game) != 0 && LD(game_car, i, pl_excluded) < 2 && (LD(cars, i, kind) == 2 || LD(g_diff) == 5))
                            {
                                if (best == -1)
                                    {
                                        best = i;
                                    }
                                else
                                    if (LD(game_car, best, distance) < LD(game_car, i, distance))
                                        {
                                            best = i;
                                        }
                            }
                    }
                k1 = 0.1f;
                k2 = 1.5e3f;
                bd = LD(game_car, best, distance);
                for (i = 0; i < 6; i++)
                    {
                        if (LD(cars, i, in_game) != 0 && LD(game_car, i, pl_excluded) < 2 && (LD(cars, i, kind) == 2 || LD(g_diff) == 5))
                            {
                                d = bd - LD(game_car, i, distance);
                                if (d > k2)
                                    {
                                        s = k1 + 1.0f;
                                    }
                                else
                                    {
                                        s = (d * k1) / k2 + (f32)1;
                                    }
                                if (pp_ld_s8(0x80150F14u) == 1)
                                    {
                                        s = ((f32)1 - s) * 0.5f + (f32)1;
                                    }
                                ST(cars, i, scale, LD(cars, i, scale) * 0.97f + 0.03f * s);
                            }
                    }
            }
    }
}

PPRet pp_thunk_set_catchup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_set_catchup();
    return r;
}
const PPPortInfo pp_info_set_catchup = { "set_catchup", 0x800DE860u, "", 'v', 32, pp_thunk_set_catchup, 'g' };
