/*
 * load_frame — race-frame ports that the first seconds after a race load reach.
 *
 * race_frame_human_visibility (registry name camera_position_update) clears the
 * 4 x 4 line-of-sight matrix los every frame. In battle mode (game
 * mode 6, with the player-arrows flag set), for each pair of human players it
 * casts a world ray between their eye points (5.0 above each record's position)
 * and sets the pair's matrix entries to 1 when the test returns nonzero. The ROM
 * starts the inner loop at 1 for every i, so i == j is tested and a pair can be
 * tested twice; the C keeps that.
 *
 * ROM: 0x800AEB54 (452 bytes)  race_frame_human_visibility
 * Native: the matrix is los[4 * row + column], the positions game_car[i].pos, the eye points, the ray's end point and the scratch matrix locals. world_raycast_at
 * gathers the road's collision tables and takes the locals.
 *
 * dc-direct: 0x800ADD58=game/track/world_raycast.c
 */
#include "runtime/pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"

u32 world_raycast_at(const f32 start[3], f32 end[3], f32 mat[9], f32 radius, s32 snap, s32 skipType);   /* track/world_raycast.c */

#define LOS_SIDE 4          /* the matrix is 4 x 4 */

/* 0x800AEB54 */
void race_frame_human_visibility(void)
{
    f32 eye_a[3];
    f32 eye_b[3];
    f32 scratch[9];
    s32 n;
    s32 last;
    s32 i;
    s32 j;

    memset(los, 0, sizeof los);
    if (player_arrows == 0)
        return;
    if (game_mode != 6)
        return;
    n = num_humans;
    last = n - 1;
    if (last <= 0)
        return;

    memset(eye_a, 0, sizeof eye_a);
    memset(eye_b, 0, sizeof eye_b);
    memset(scratch, 0, sizeof scratch);
    i = 0;
    do {
        eye_a[0] = NAT_AT(game_car, i).pos[0];
        eye_a[1] = NAT_AT(game_car, i).pos[1] + 5.0f;
        eye_a[2] = NAT_AT(game_car, i).pos[2];
        if (n >= 2) {
            j = 1;
            do {
                eye_b[0] = NAT_AT(game_car, j).pos[0];
                eye_b[1] = NAT_AT(game_car, j).pos[1] + 5.0f;
                eye_b[2] = NAT_AT(game_car, j).pos[2];
                if (world_raycast_at(eye_a, eye_b, scratch, 0.5f, 0, 0xFFFF) != 0) {
                    NAT_AT(los, LOS_SIDE * i + j) = 1;
                    NAT_AT(los, LOS_SIDE * j + i) = 1;
                }
                n = num_humans;
                j++;
            } while (j < n);
            last = n - 1;
        }
        i++;
    } while (i < last);
}
