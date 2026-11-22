/*
 * race_init — race and car set-up at the start of a race.
 *
 * Rebuilds every car (cars[]) and race record (game_car[]) from the slot table slots[]: eight bytes per
 * slot (body, options, grid place, flags with 0x80 = present, owner kind). Owner
 * kind 0 is a drone (AI), 6 a local player and 7 an absent battle or stunt slot;
 * the others are driven from an input struct. Each present slot gets its start
 * point, bounds and radius from the body's box, and then the AI schedule is set.
 *
 * ROM: 0x800EC2F8 (1564 bytes)
 * Native: the part a car takes from the tables of the model is part_table (row 0 the default of the car, rows 1 to 4 what a local player chose, the
 * fifth table is car_tex_index); the bounds of a body are bounds[]; the input struct of a car is players[i]; the AI schedule words are ai_sched_row and
 * track_801527A4.sched_row. race_record_init and car_slots_clear are direct calls.
 *
 * dc-direct: 0x800EC270=race/race.c, 0x800B27E4=render/car_slots_clear.c
 */
#include <math.h>
#include "runtime/pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void pp_race_record_init(Car *car, CarData *rec);
void car_slots_clear(s32 car);

#define CARS 6                  /* car records */
#define PART_ROW_SIZE 13        /* one byte per car body in each part table */
#define PART_COUNT 5            /* tables: transmission, engine, tires, frame, texture */
#define SLOT_PRESENT 0x80       /* SlotStatus.flags_6_: the slot is in the race */
#define KIND_DRONE 0            /* SlotStatus.kind_7 */
#define KIND_LOCAL 6
#define OWNER_AI 1              /* Car.kind */
#define OWNER_INPUT 2
#define PAD_KIND_A 1            /* padkind value and the input flags it sets */
#define PAD_KIND_B 2
#define INPUT_FLAGS_A 0x70
#define INPUT_FLAGS_B 0x10
#define BATTLE_ARENA_ROWS 7     /* the AI schedule rows of the battle arena follow the others */
#define GSTATE_ATTRACT 8

/* a car body's byte of part table t on row `row` (row 0: the default of the body; rows 1 to 4: the part a local player chose) */
static s8 part_table(s32 t, s32 row, u32 body)
{
    const s8 *defaults;
    const s8 *chosen;

    switch (t) {
    case 0:
        defaults = car_trans.defaults;
        chosen = car_trans.current;
        break;
    case 1:
        defaults = car_engine.defaults;
        chosen = car_engine.current;
        break;
    case 2:
        defaults = car_tire.defaults;
        chosen = car_tire.current;
        break;
    case 3:
        defaults = car_frame.defaults;
        chosen = car_frame.current;
        break;
    default:
        return NAT_AT(car_tex_index, row * PART_ROW_SIZE + (s32)body);
    }
    if (row == 0)
        return defaults[nat_index((s32)body, PART_ROW_SIZE, __LINE__)];
    return chosen[nat_index((row - 1) * PART_ROW_SIZE + (s32)body, 4 * PART_ROW_SIZE, __LINE__)];
}

static void set_options(Car *car, CarData *rec, const SlotStatus *slot)
{
    car->tune = (s8)slot->car_type;
    car->variant = (s8)slot->tune_3_;
    car->style = (s8)slot->variant_4_;
    car->data_valid_7DD_ = 1;
    rec->data_valid_EC_ = 1;
}

static void init_slot(s32 i)
{
    Car *car = &NAT_AT(cars, i);
    CarData *rec = &NAT_AT(game_car, i);
    const SlotStatus *slot = &NAT_AT(slots, i);
    f32 keep = car->fastin_modeltime;
    s32 grid;
    s32 n;

    memset(car, 0, sizeof *car);
    car->fastin_modeltime = keep;
    memset(rec, 0, sizeof *rec);

    car->s7CA = (s16)(slot->kind_7 == KIND_DRONE);
    car->tires = car_spec_table[0].spec;
    rec->saved_render_state = 2;
    rec->slot_35C = -1;
    rec->render_state = rec->saved_render_state;
    grid = slot->kind_7 == KIND_LOCAL ? 6 - i : i - num_humans + 1;
    rec->distance_100 = (f32)-grid;
    car->done_b = 1;
    car->done_a = 1;
    rec->collide_count_311_ = -1;
    rec->collidable_309 = car->done_b;
    car->drone_target = 0;
    car->drone_scale_7EC = 1.0f;
    car->time_boost = 1.0f;
    rec->last_distance = -100.0f;
    car->scale = 1.0f;
    car->path_node = 0;
    car->respawn = -1;
    rec->clear = 0;
    car->sound = -1;
    car_slots_clear(i);

    car->in_game_7C8 = (s16)((slot->flags_6_ & SLOT_PRESENT) != 0);
    if (car->in_game_7C8 == 0)
        return;

    n = num_cars;
    NAT_AT(cars, n).slot_7C6 = (s16)i;
    num_cars = (s8)(n + 1);
    rec->pl_car = (s8)i;
    rec->place_EE = (s8)slot->selection_5;
    car->kind = (s8)(slot->kind_7 < KIND_LOCAL ? OWNER_AI : OWNER_INPUT);
    if (car->kind == OWNER_INPUT) {
        s32 pad = NAT_AT(padkind, i);

        rec->pl_input = &NAT_AT(players, i);
        if (pad == PAD_KIND_A) {
            rec->flags_E8 = INPUT_FLAGS_A;
            car->flags = INPUT_FLAGS_A;
        } else if (pad == PAD_KIND_B) {
            rec->flags_E8 = INPUT_FLAGS_B;
            car->flags = INPUT_FLAGS_B;
        }
    }
    if (rec->pl_input != NULL) {
        s32 row = car->slot_7C6 + 1;

        car->car_type = slot->model;
        car->transmission_type = (s8)rec->pl_input->active;
        car->autotrans = (s8)((car->transmission_type & 1) ^ 1);
        car->tune_type_B = part_table(0, row, car->car_type);
        car->category = part_table(1, row, car->car_type);
        car->traction_type = part_table(2, row, car->car_type);
        car->mass_type = part_table(3, row, car->car_type);
        car->body_type = part_table(4, row, car->car_type);
        set_options(car, rec, slot);
    } else if (car->s7CA != 0) {
        car->car_type = slot->model;
        car->transmission_type = 0;
        car->autotrans = 1;
        car->tune_type_B = part_table(0, 0, car->car_type);
        car->category = (s8)(car->slot_7C6 & 3);
        car->traction_type = part_table(2, 0, car->car_type);
        car->mass_type = part_table(3, 0, car->car_type);
        car->body_type = part_table(4, 0, car->car_type);
        set_options(car, rec, slot);
    }
    car->last_cp = 0;
    {
        s32 next = car->last_cp + 1;                    /* inlined 0x800B930C */

        if (next == cp_hdr.count)
            next = cp_hdr.loop_checkpoint;
        car->next_cp = (s16)next;
    }
    pp_race_record_init(car, rec);
    if (rec->pl_input == NULL && car->s7CA == 0) {
        const bounds_t *b = &NAT_AT(bounds, car->car_type);
        f32 v;
        f32 front;
        f32 rear;
        f32 m;
        f32 side;
        f32 h;

        v = b->side;
        car->BODYR_2_x = v;
        car->BODYR_0_x = v;
        v = -b->side;
        car->BODYR_3_x_118 = v;
        car->BODYR_1_x_100 = v;
        v = b->height;
        car->BODYR_1_y = v;
        car->BODYR_0_y_F8 = v;
        v = b->height;
        car->BODYR_3_y = v;
        car->BODYR_2_y_110 = v;
        v = b->front;
        car->BODYR_1_z_108 = v;
        car->BODYR_0_z = v;
        v = -b->rear;
        car->BODYR_3_z_120 = v;
        car->BODYR_2_z = v;
        front = b->front;
        rear = b->rear;
        m = front > rear ? front : rear;
        side = b->side;
        h = b->height;
        car->colrad = sqrtf(m * m + side * side + h * h);
    }
}

/* 0x800EC2F8 */
void race_init(void);

void race_init(void)
{
    s32 i;

    num_cars = 0;
    for (i = 0; i < track_801527A4.nslots; i++)
        init_slot(i);
    for (i = track_801527A4.nslots; i < CARS; i++) {
        NAT_AT(cars, i).s7CA = (s16)(NAT_AT(slots, i).kind_7 == KIND_DRONE);
        NAT_AT(cars, i).kind = 0;
        NAT_AT(cars, i).in_game_7C8 = 0;
    }
    if (gstate & GSTATE_ATTRACT) {
        cars[0].transmission_type = 0;
        cars[0].autotrans = 1;
    }
    final_lap = 0;
    ai_sched_row = ai_count;
    if (local_player_count >= 2)
        ai_sched_row = (s16)(ai_sched_row + BATTLE_ARENA_ROWS);
    track_801527A4.sched_row = ai_sched_row;
    ai_sched_col = -1;
    track_801527A4.ai_cursor = 0;
}

PPRet pp_thunk_race_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    race_init();
    return r;
}
const PPPortInfo pp_info_race_init = { "race_init", 0x800EC2F8u, "", 'v', 32, pp_thunk_race_init, 'h' };
