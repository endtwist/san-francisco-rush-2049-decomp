/*
 * race_car_reset_check — per-frame car reset check.
 *
 * Run every frame from race_frame_update. A car that falls below y = -190, or
 * that is stuck or going the wrong way for long enough (a timer), is re-placed on
 * the road by car_place_on_path or car_respawn_start. The loop count is num_cars
 * (0x80152744); reading 0x80152544 instead is zero in every race state and would
 * skip the loop. On a child route the heading target is read from the child
 * record's point array (+0xC), not +4.
 *
 * Native: the cars are Car and CarData records (cars[], game_car[]), the player inputs players[]; the road descriptors and the route points are the
 * typed views the thunk gathers (nat_track_b6.h: RoadView with the child routes' point lists, RoadPointV for route_pts). race_road_next and mat3_mul_vec3
 * are native callees whose results the replay takes from the original's frame cells (nat_stage.h: the 32-byte frame holds the heading vector at +0, its
 * rotation at +12 and the segment and point at +24 / +28); race_car_tracked, car_respawn_start, car_place_on_path and atan2f are registry calls.
 *
 * ROM: 0x800CF69C (1548 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"
f32 pp_atan2f(f32 y, f32 x);

#define ROUTE_PTS_N 816
#define FRAME 32u

void pp_race_car_reset_check(const RoadView *road, const RoadPointV *route_pts);
void (race_road_next)(s32 branch, s32 idx, s32 *out_branch, s32 *out_idx);
void (mat3_mul_vec3)(const f32 *vec, f32 *out, const f32 *mat);

void pp_race_car_reset_check(const RoadView *road, const RoadPointV *route_pts)
{
    Car *vehicle;
    CarData *model;
    const PlayerRec *input;
    s16 reset_index;
    s16 car_index;
    s16 player_index;
    s16 owner;
    s16 force;
    s16 j;
    s32 factor;
    s32 segment;
    s32 point;
    f32 heading[3];
    f32 rotated[3];

    if (race_clock < 5.0f) {
        for (reset_index = 0; reset_index < 6; reset_index++) {
            cars[nat_idx(reset_index, 6)].stuck_time = 0.0f;
            game_car[nat_idx(reset_index, 6)].start = 0.0f;
            game_car[nat_idx(reset_index, 6)].angle = 0.0f;
        }
        return;
    }
    for (car_index = 0; car_index < num_cars; car_index++) {
        owner = cars[nat_idx(car_index, 6)].slot_7C6;
        vehicle = &cars[nat_idx(owner, 6)];
        model = &game_car[nat_idx(owner, 6)];
        if (!vehicle->s7CA && slots[nat_idx(owner, 14)].kind_7 != 6)
            continue;
        force = vehicle->force;
        if (model->pos[1] < -1.9e2f && !model->pl_excluded && !model->clear && vehicle->respawn == -1) {
            vehicle->state_6CC = 1;
            car_respawn_start((u32)vehicle->slot_7C6, 0);
            return;
        }
        if (game_mode == 4 || game_mode == 5 || game_mode == 6)
            continue;
        if ((gstate & 4194312) && game_mode != 1 && !cheats_8013FECC.auto_abort && !race_over_b && !race_over.unk_0_0 && model->place_locked_EF != 1
            && rom_race_car_tracked(vehicle->slot_7C6) && vehicle->drone_scale_7EC > unk_80124124 && (vehicle->magvel_3F0 < 25.0f || force)) {
            if (!force) {
                if (vehicle->stuck_time == 0.0f)
                    vehicle->stuck_time = vehicle->clock;
                else {
                    input = &players[nat_idx(owner, 4)];
                    factor = 1;
                    if (input->reverse & input->cur)
                        factor = 2;
                    if (factor == 4)
                        vehicle->stuck_time = vehicle->clock;
                    else if (6.0f * (f32)factor < vehicle->clock - vehicle->stuck_time)
                        force = 1;
                }
            }
            if (force) {
                car_place_on_path(2, nat_map_n64(vehicle), 1);
                model->clear = 2;
                model->pl_excluded = -1;
                vehicle->stuck_time = 0.0f;
                vehicle->state_6CC = 1;
            }
        } else
            vehicle->stuck_time = 0.0f;
    }
    for (player_index = 0; player_index < num_humans; player_index++) {
        owner = (u8)((u32)players[nat_idx(player_index, 4)].car >> 24);     /* the player byte: the first byte of the input record */
        model = &game_car[nat_idx(owner, 6)];
        vehicle = &cars[nat_idx(owner, 6)];
        if (model->distance_100 > model->last_distance) {
            model->start = 0.0f;
            model->last_distance = model->distance_100;
            model->angle = 0.0f;
            continue;
        }
        if (!rom_race_car_tracked(vehicle->slot_7C6)) {
            model->start = 0.0f;
            model->angle = 0.0f;
            continue;
        }
        if (model->start == 0.0f) {
            model->start = vehicle->clock;
            continue;
        }
        if (!(2.0f < vehicle->clock - model->start))
            continue;
        segment = model->branch;     /* N64 +0xFA: the low half of the word at +0xF8 */
        point = model->node;
        if (NAT_HARNESS()) {      /* the original's frame holds the start of the walk (the callee's unchanged outputs are not in the recording) */
            *nat_cell(NAT_FRAME_ADDR(FRAME, 24)) = (u32)segment;
            *nat_cell(NAT_FRAME_ADDR(FRAME, 28)) = (u32)point;
        }
        for (j = 0; j < 5; j++) {
            NAT_CALL(rom_race_road_next(segment, point, NAT_FRAME_ADDR(FRAME, 24), NAT_FRAME_ADDR(FRAME, 28)),
                     (race_road_next)(segment, point, &segment, &point),
                     segment = (s32)*nat_cell(NAT_FRAME_ADDR(FRAME, 24)), point = (s32)*nat_cell(NAT_FRAME_ADDR(FRAME, 28)));
        }
        if (segment >= 0) {
            const RoadPointV *p = &road_branch(road, segment)->points[nat_idx(point, road_branch(road, segment)->num_points)];

            heading[0] = (f32)(s32)p->x - model->pos[0];
            heading[1] = (f32)(s32)p->y - model->pos[1];
            heading[2] = (f32)(s32)p->z - model->pos[2];
        } else {
            const RoadPointV *p = &route_pts[nat_idx(point, ROUTE_PTS_N)];

            heading[0] = (f32)(s32)p->x - model->pos[0];
            heading[1] = (f32)(s32)p->y - model->pos[1];
            heading[2] = (f32)(s32)p->z - model->pos[2];
        }
        NAT_STAGE_F32V(NAT_FRAME_ADDR(FRAME, 0), heading, 3);
        NAT_CALL(mat3_mul_vec3(NAT_FRAME_ADDR(FRAME, 0), NAT_FRAME_ADDR(FRAME, 12), nat_map_n64(model->matrix)),
                 (mat3_mul_vec3)(heading, rotated, model->matrix),
                 nat_local_f32v(NAT_FRAME_ADDR(FRAME, 12), rotated, 3));
        model->angle = pp_atan2f(rotated[0], rotated[2]);
    }
}

PPRet pp_thunk_race_car_reset_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    RoadView rv;
    RoadPointV *rpts = nt_get_points(nat_map_n64(route_pts), ROUTE_PTS_N);

    nt_road_gather(&rv, 1, road_graph.branch_count);
    pp_race_car_reset_check(&rv, rpts);
    nt_road_free(&rv);
    free(rpts);
    return r;
}
const PPPortInfo pp_info_race_car_reset_check = { "race_car_reset_check", 0x800CF69Cu, "", 'v', 32, pp_thunk_race_car_reset_check, 'g' };
