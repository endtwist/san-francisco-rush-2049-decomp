/*
 * race_car_reset_check — per-frame car reset check.
 *
 * Run every frame from race_frame_update. A car that falls below y = -190, or that is stuck or going the wrong way for long enough (a timer), is
 * re-placed on the road by car_place_on_path or car_respawn_start. The loop count is num_cars (the field after the car table is zero in every race
 * state and would skip the loop). On a child route the heading target is read from the child record's point array, not +4.
 *
 * ROM: 0x800CF69C (1548 bytes)
 */
#include "native/nat_track_b6.h"
#include "native/nat_bits.h"
void car_respawn_start(s16 slot, s32 arg1);
s32 race_car_tracked(s32 slot);
void car_place_on_path(s16 mode, Car *state, s32 callbackFlag);
f32 pp_atan2f(f32 y, f32 x);

void race_car_reset_check(void);
void (race_road_next)(s32 branch, s32 idx, s32 *out_branch, s32 *out_idx);
void (mat3_mul_vec3)(const f32 *vec, f32 *out, const f32 *mat);

/* The held-button words the stuck timer tests: reverse AND cur of the player record of the car's slot. The original indexes the player records with the slot
 * of any car, and the slots 4 and 5 (the AI cars of a six-car race) lie past its 4 records: players[4] starts 8 bytes before cars[0] and players[5] inside it,
 * so the words read are cars[0].tires (the original's address of the car's CarSpec: car_spec_origin), M_z, W_x and TIREFORCE_1_x of the first car. */
#define CAR_SPECS_ORIGIN 0x801108D0u     /* origin: the original's address of car_specs, the table the CarSpec pointers name */
#define CAR_SPEC_N64_SIZE 180u           /* the original's distance of two CarSpec records */

/* the word the original's Car.tires holds: the address of its CarSpec record (0 for none) */
static u32 car_spec_origin(const CarSpec *spec)
{
    return spec != NULL ? CAR_SPECS_ORIGIN + (u32)(spec - car_specs) * CAR_SPEC_N64_SIZE : 0u;
}

static u32 slot_buttons(s32 slot)
{
    if (slot < 4) {
        const PlayerRec *input = &players[slot];

        return input->reverse & input->cur;
    }
    if (slot == 4)
        return car_spec_origin(cars[0].tires) & nat_f32_bits(cars[0].M_z);
    return nat_f32_bits(cars[0].W_x) & nat_f32_bits(cars[0].TIREFORCE_1_x);
}

void race_car_reset_check(void)
{
    Car *vehicle;
    CarData *model;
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
        owner = cars[nat_idx(car_index, 6)].slot;
        vehicle = &cars[nat_idx(owner, 6)];
        model = &game_car[nat_idx(owner, 6)];
        if (!vehicle->s7CA && slots[nat_idx(owner, 14)].kind != 6)
            continue;
        force = vehicle->force;
        if (model->pos[1] < -1.9e2f && !model->pl_excluded && !model->clear && vehicle->respawn == -1) {
            vehicle->reset_requested = 1;
            car_respawn_start((u32)vehicle->slot, 0);
            return;
        }
        if (game_mode == 4 || game_mode == 5 || game_mode == 6)
            continue;
        if ((gstate & 4194312) && game_mode != 1 && !cheat_mines_abort.auto_abort && !race_over_b && !race_over.flag && model->place_locked != 1
            && race_car_tracked(vehicle->slot) && vehicle->drone_scale > stuck_check_min_drone_scale && (vehicle->magvel < 25.0f || force)) {
            if (!force) {
                if (vehicle->stuck_time == 0.0f)
                    vehicle->stuck_time = vehicle->clock;
                else {
                    factor = 1;
                    if (slot_buttons(nat_idx(owner, 6)))
                        factor = 2;
                    if (factor == 4)
                        vehicle->stuck_time = vehicle->clock;
                    else if (6.0f * (f32)factor < vehicle->clock - vehicle->stuck_time)
                        force = 1;
                }
            }
            if (force) {
                car_place_on_path(2, vehicle, 1);
                model->clear = 2;
                model->pl_excluded = -1;
                vehicle->stuck_time = 0.0f;
                vehicle->reset_requested = 1;
            }
        } else
            vehicle->stuck_time = 0.0f;
    }
    for (player_index = 0; player_index < num_humans; player_index++) {
        owner = (u8)((u32)players[nat_idx(player_index, 4)].car >> 24);     /* the player byte: the first byte of the input record */
        model = &game_car[nat_idx(owner, 6)];
        vehicle = &cars[nat_idx(owner, 6)];
        if (model->distance > model->last_distance) {
            model->start = 0.0f;
            model->last_distance = model->distance;
            model->angle = 0.0f;
            continue;
        }
        if (!race_car_tracked(vehicle->slot)) {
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
        segment = model->branch;     /* the low half of a record word the model keeps as one s32 */
        point = model->node;
        for (j = 0; j < 5; j++) {
            (race_road_next)(segment, point, &segment, &point);
        }
        if (segment >= 0) {
            RoadView road = road_view();
            const RoadPoint *p = branch_point(road_branch(&road, segment), point);

            heading[0] = (f32)(s32)p->x - model->pos[0];
            heading[1] = (f32)(s32)p->y - model->pos[1];
            heading[2] = (f32)(s32)p->z - model->pos[2];
        } else {
            const RoadPoint *p = road_point(point);

            heading[0] = (f32)(s32)p->x - model->pos[0];
            heading[1] = (f32)(s32)p->y - model->pos[1];
            heading[2] = (f32)(s32)p->z - model->pos[2];
        }
        (mat3_mul_vec3)(heading, rotated, model->matrix);
        model->angle = pp_atan2f(rotated[0], rotated[2]);
    }
}
