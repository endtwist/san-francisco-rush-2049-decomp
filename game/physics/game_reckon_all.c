/*
 * game_reckon_all — dead-reckons every car in the game to the given time.
 *
 * For each of the six car slots in the game (in_game set, not excluded) it forms deltime = (time - lasttime) * time_fudge, sets the
 * reckoned position to position + velocity * deltime, copies the orientation to the reckoned one and rotates that by the angular velocity
 * * deltime (rotateuv).
 *
 * Native: the cars are cars[0..5] (the exclusion byte is game_car[i].pl_excluded), the vector is a local; mat3_copy and rotateuv are the
 * native callees (direct calls; under the harness their registry calls are replayed and their effects applied; the original's frame is
 * 16 bytes: the vector at +0).
 *
 * ROM: 0x800D4EF4 (216 bytes)
 */
#include <stddef.h>
#include "pp_rt.h"
#include "rom_calls.h"
#undef game_reckon_all   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_stage.h"
#include "native/types.h"
#include "native/nat.h"

_Static_assert(offsetof(Car, UV_22_30C) - offsetof(Car, UV_00_2EC) == 8 * sizeof(f32), "Car.UV is one 3x3 matrix");
_Static_assert(offsetof(Car, reckon_UV_22) - offsetof(Car, reckon_UV_00) == 8 * sizeof(f32), "Car.reckon_UV is one 3x3 matrix");
_Static_assert(offsetof(Car, RWV_z_228) - offsetof(Car, RWV_x_220) == 2 * sizeof(f32), "Car.RWV is three consecutive floats");

void game_reckon_all(f32 time);
void (mat3_copy)(const f32 *src, f32 *dst);
void pp_rotateuv(const f32 *angles, f32 *mat);

/* game_reckon_all @ 0x800D4EF4 */
void game_reckon_all(f32 time)
{
    s32 i;
    f32 deltime;
    f32 vec[3];

    for (i = 0; i < 6; i++) {
        Car *m = &cars[i];

        if (m->in_game_7C8 && game_car[i].pl_excluded < 2) {
            const f32 *rwv = &m->RWV_x_220;

            deltime = (time - m->clock) * m->time_fudge_7F4_;
            vec[0] = rwv[0] * deltime;
            vec[1] = rwv[1] * deltime;
            vec[2] = rwv[2] * deltime;
            m->reckonRWR[0] = m->RWR[0] + vec[0];
            m->reckonRWR[1] = m->RWR[1] + vec[1];
            m->reckonRWR[2] = m->RWR[2] + vec[2];
            NAT_CALL(mat3_copy(nat_map_n64(&m->UV_00_2EC), nat_map_n64(&m->reckon_UV_00)),
                     (mat3_copy)(&m->UV_00_2EC, &m->reckon_UV_00));
            vec[0] = m->W_x * deltime;
            vec[1] = m->W_y_50 * deltime;
            vec[2] = m->W_z * deltime;
            NAT_STAGE_F32V(NAT_FRAME_ADDR(16, 0), vec, 3);
            NAT_CALL(rotateuv(NAT_FRAME_ADDR(16, 0), nat_map_n64(&m->reckon_UV_00)),
                     pp_rotateuv(vec, &m->reckon_UV_00));
        }
    }
}

PPRet pp_thunk_game_reckon_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    game_reckon_all(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_game_reckon_all = { "game_reckon_all", 0x800D4EF4u, "f", 'v', 32, pp_thunk_game_reckon_all, 'g' };
