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
#include "native/types.h"
#include "native/nat.h"

void set_catchup(void);

/* a car takes part in the catch-up: in the game, not out of the race, and a drone (or difficulty 5) */
static int catchup_car(s16 i)
{
    return cars[i].in_game_7C8 != 0 && game_car[i].pl_excluded < 2 && (cars[i].kind == 2 || diff == 5);
}

void set_catchup(void)
{
    s16 i;
    s16 best;
    s32 j;
    f32 s;
    f32 d;
    f32 bd;
    f32 k1;
    f32 k2;
    s8 mode = (s8)unlock_tires[0].item0_0_; /* the catch-up mode byte at 0x80150F14 */

    if ((num_humans == 1 && diff < 5) || mode == 0) {
        for (j = 0; j < 6; j++) {
            if (slots[j].kind_7 == 0 || slots[j].kind_7 == 6)
                cars[j].scale = 1.0f;
        }
    } else {
        best = -1;
        for (i = 0; i < 6; i++) {
            if (catchup_car(i)) {
                if (best == -1)
                    best = i;
                else if (game_car[best].distance_100 < game_car[i].distance_100)
                    best = i;
            }
        }
        k1 = 0.1f;
        k2 = 1.5e3f;
        /* with no candidate the loop below does not run; the original read the word before the table */
        bd = best >= 0 ? game_car[best].distance_100 : 0.0f;
        for (i = 0; i < 6; i++) {
            if (catchup_car(i)) {
                d = bd - game_car[i].distance_100;
                if (d > k2)
                    s = k1 + 1.0f;
                else
                    s = (d * k1) / k2 + (f32)1;
                if (mode == 1)
                    s = ((f32)1 - s) * 0.5f + (f32)1;
                cars[i].scale = cars[i].scale * 0.97f + 0.03f * s;
            }
        }
    }
}

PPRet pp_thunk_set_catchup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    set_catchup();
    return r;
}
const PPPortInfo pp_info_set_catchup = { "set_catchup", 0x800DE860u, "", 'v', 32, pp_thunk_set_catchup, 'g' };
