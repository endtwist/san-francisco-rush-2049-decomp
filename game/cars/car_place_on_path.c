/*
 * car_place_on_path — places a car on the track at its start or
 * respawn point.
 *
 * mode 0 puts the car at a start position and sets its speed to 0.
 * With bit 3 of debug_flags set, it uses the section index at 0x80154348:
 * takes the car's current and next section and the route point of its
 * player. In game_mode 4 or 6 it takes the position and orientation from
 * the start-slot record (section table 0x80151CE8, 80-byte entries, slots
 * in the order 0, 2, 1, 3) and builds a normalised heading matrix.
 * Otherwise it uses the track point of the car's current section. mode 2
 * restores the saved position and saved speed. Other modes do nothing.
 * The callbackFlag argument is not used.
 *
 * ROM: 0x800C4F68 (1416 bytes)
 *
 * Native: the car is a Car record; the route block and the route set of the player's path are typed views the thunk gathers (RoadPointV
 * lists, native/nat_track_b6.h); car_orient_on_path and path_nearest_point_set are direct calls on those lists and the car.
 * The Car members at the offsets the code uses carry the model's names: position +0x66C (resurrect_pos_x_66C, 3 floats), matrix +0x678
 * (resurrect_uvs_00, 9 floats), speed +0x6C0 (resurrect_velocity), saved speed +0x714 (clock), saved position +0x794 (reckonRWR),
 * player +0x7C6 (slot_7C6), current section +0x7E2 (last_cp), next section +0x7E4 (next_cp).
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef mat3_copy
#undef car_place_on_path      /* rom_calls.h: the registry call of this function */
#undef car_orient_on_path
#undef path_nearest_point_set
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"
void mat3_copy(const f32 *src, f32 *dst);
f32 pp_vec3_normalize(f32 *v);
void car_path_point_from_section(s16 index);
void car_orient_on_path(s32 mode, s32 idx, s32 path, f32 (*m)[3], const RoadPointV *route_pts, const RoadPointV *route_set, const RoadView *road);   /* camera/car_orient_on_path.c */
void path_nearest_point_set(Car *state, s16 selector, s16 point, const RoadPointV *ref, const RoadPointV *search);   /* track/path_nearest_point_set.c */

#define ROUTE_PTS_N 816
#define ROUTE_SET_N 1024

void car_place_on_path(s16 mode, Car *state, s32 callbackFlag, const RoadPointV *route_pts, const RoadPointV *route_set);

/* car_place_on_path @ 0x800C4F68 */
void car_place_on_path(s16 mode, Car *state, s32 callbackFlag, const RoadPointV *route_pts, const RoadPointV *route_set)
{
    f32 *position = &state->resurrect_pos_x_66C;
    f32 *matrix = &state->resurrect_uvs_00;
    RoadView no_road = { 0, NULL };   /* car_orient_on_path reads the road descriptors only for a path of the arena (path >= 0) */
    static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the data table at 0x8011418C */
    s32 i;
    s32 index;

    (void)callbackFlag;
    if (mode == 0) {
        if (gstate & 8) {
            const CarData *player;
            const RoadPointV *p;

            car_orient_on_path(1, (s32)debug_spawn_section, -1, (f32 (*)[3])matrix, route_pts, NULL, &no_road);
            for (i = cp_hdr.count - 1; i >= 0; i--) {
                if (debug_spawn_section >= checkpoints[nat_idx(i, 10)].node) {
                    state->last_cp = (s16)i;
                    if (state->last_cp + 1 == cp_hdr.count)
                        index = cp_hdr.loop_checkpoint;
                    else
                        index = state->last_cp + 1;
                    state->next_cp = (s16)index;
                    break;
                }
            }
            path_nearest_point_set(state, (s16)-1, debug_spawn_section, route_pts, route_set);
            player = &game_car[nat_idx(state->slot_7C6, 6)];
            p = &route_set[nat_idx((s16)((u32)player->nav_point >> 16), ROUTE_SET_N)];
            position[0] = (f32)p->x;
            position[1] = (f32)p->y;
            position[2] = (f32)p->z;
        } else if (game_mode == 6 || game_mode == 4) {
            s32 slot = state->slot_7C6 == 0 ? 0 : (state->slot_7C6 == 1 ? 2 : (state->slot_7C6 == 2 ? 1 : 3));
            const Checkpoint *c = &checkpoints[nat_idx(slot, 10)];

            position[0] = c->pos_0[0];     /* the table words the code names by the header's address: +12 is the first record's first float */
            position[1] = c->pos_0[1];
            position[2] = c->pos_0[2];
            mat3_copy(identity, matrix);
            matrix[6] = c->normal_C[0];
            matrix[7] = c->normal_C[1];
            matrix[8] = c->normal_C[2];
            matrix[6] = matrix[6] * -1.0f;
            matrix[7] = 0.0f;
            matrix[8] = matrix[8] * -1.0f;
            pp_vec3_normalize(&matrix[6]);
            matrix[0] = matrix[4] * matrix[8] - matrix[7] * matrix[5];
            matrix[1] = matrix[5] * matrix[6] - matrix[8] * matrix[3];
            matrix[2] = matrix[3] * matrix[7] - matrix[6] * matrix[4];
            pp_vec3_normalize(matrix);
            car_path_point_from_section(state->slot_7C6);
        } else {
            const RoadPointV *p = &route_pts[nat_idx(checkpoints[nat_idx(state->last_cp, 10)].node, ROUTE_PTS_N)];

            position[0] = (f32)p->x;
            position[1] = (f32)p->y;
            position[2] = (f32)p->z;
            car_orient_on_path(1, (s32)checkpoints[nat_idx(state->last_cp, 10)].node, -1, (f32 (*)[3])matrix, route_pts, NULL, &no_road);
            car_path_point_from_section(state->slot_7C6);
        }
        state->resurrect_velocity = 0.0f;
    } else if (mode == 2) {
        position[0] = state->reckonRWR[0];
        position[1] = state->reckonRWR[1];
        position[2] = state->reckonRWR[2];
        state->resurrect_velocity = state->clock;
    }
}

/* car_place_on_path with the route tables the model holds: the route block and, in mode 0 of an attract race, the route set of the car's path
 * are gathered into typed point lists (the loader owns both arrays as scattered words) and released after the call. */
void car_place_on_path_model(s16 mode, Car *state, s32 callbackFlag);

void car_place_on_path_model(s16 mode, Car *state, s32 callbackFlag)
{
    RoadPointV *rpts = nt_get_points(nat_map_n64(route_pts), ROUTE_PTS_N);
    RoadPointV *set = NULL;

    if (mode == 0 && (gstate & 8))
        set = nt_get_points_stride(nt_points_addr(routes[nat_idx((s16)((u32)game_car[nat_idx(state->slot_7C6, 6)].route >> 16), 4)].points), ROUTE_SET_N, 8);
    car_place_on_path(mode, state, callbackFlag, rpts, set);
    free(set);
    free(rpts);
}

PPRet pp_thunk_car_place_on_path(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_place_on_path_model((s16)a[0].v.i, (Car *)nat_ptr(a[1].v.i), (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_place_on_path = { "car_place_on_path", 0x800C4F68u, "iii", 'v', 32, pp_thunk_car_place_on_path, 'g' };
