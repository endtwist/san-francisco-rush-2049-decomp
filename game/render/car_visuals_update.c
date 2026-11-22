/*
 * car_visuals_update — update callback of a car's trail effect object (op 0 hides it).
 *
 * v is the 24-byte visual slot (callback set by car_trail_slot_init). With
 * op 0 it hides the scene object and clears the callback and object id.
 * Otherwise, while the car's model state (s16 +0x3F8) is nonzero it shows the
 * object, plays sound 61 for the car (kept in model +0x3FC), and scales the
 * object up in six steps (index 0..6, one step per timer interval from
 * 0x801239F4); when the state returns to zero it steps back down to nothing,
 * frees the sound and clears the flags. While active it also poses the object
 * from the car's pose angle and, in a one-player game (s16 0x8014A108 == 1),
 * calls entity_spawn_init 0x8008EA10 for the car. Visibility and translucency
 * follow the car flags (0x10 hides, 0x08 makes translucent).
 *
 * ROM: 0x800924F4 (1676 bytes)
 * Native: v is a CarSlot (state = the scale step, handle = the scene object, index = the car, flags, time), the car's model record is
 * cars[slot] and its game record game_car[slot]. The scale vector and the matrix are one local frame (the original's 48 bytes: the vector at
 * +0, the matrix at +12); the callees that take them are the native functions, called directly in the end state, and under the harness their
 * registry calls are replayed (nat_stage.h). The growth and shrink steps of the original share one body that the shrink branch enters with
 * a goto; here the branch decides first (`growing`). The sound start of the two show paths is one helper.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "car_native.h"
#include "rom_calls.h"
s32 pp_visual_show_set(s32 flag, u32 obj);

void pp_car_visuals_update(CarSlot *v, s16 op);

void (scene_node_pose_set)(s16 node, const f32 *pos, const f32 *mat);
void (mat3_copy)(const f32 *src, f32 *dst);
void (mat3_rotate_x)(f32 angle, f32 (*uv)[3]);

#define FRAME_SIZE 48
#define FRAME_POS NAT_FRAME_ADDR(FRAME_SIZE, 0)
#define FRAME_MAT NAT_FRAME_ADDR(FRAME_SIZE, 12)

#define FLAG_REVERSE   1u        /* the slot is the second trail of the car */
#define FLAG_ANIM_ON   0x10u     /* the trail is shown */
#define FLAG_GROW      0x100u
#define FLAG_SHRINK    0x200u
#define FLAG_ACTIVE    0x1000u
#define STEPS 6

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the ROM's 3x3 identity at 0x8011418C */

/* The original's frame: the scale vector (+0) and the object's matrix (+12). */
typedef struct Frame {
    f32 pos[3];
    f32 mat[9];
} Frame;

/* Starts the car's sound 61 and sets its parameters under the sound command lock. */
static void sound_start(Car *model)
{
    s32 handle = snd_play(61, model->slot_7C6, 2, 2);

    model->sound = handle;
    rom_osRecvMesg(0x80142728u, 0, 1);
    snd_params_set(handle, -2.0f, -2.0f, -2.0f, 0.75f);
    rom_osSendMesg(0x80142728u, 0, 0);
    snd_volume_set(model->sound, 0.5f);
}

static void sound_release(Car *model)
{
    if (model->sound != -1) {
        snd_free(model->sound);
        model->sound = -1;
    }
}

/* One scale step of the trail object: the vector scaled by step / 6, posed, and the next step's time. */
static void scale_step(CarSlot *v, Frame *frame, s32 delta, f32 interval)
{
    frame->pos[0] = frame->pos[0] * ((f32)v->state / 6.0f);
    NAT_STAGE_F32V(FRAME_POS, frame->pos, 3);
    NAT_CALL(scene_node_pose_set(v->handle, FRAME_POS, 0), (scene_node_pose_set)(v->handle, frame->pos, NULL));
    v->state = (s16)(v->state + delta);
    v->time = race_clock + interval;
}

/* car_visuals_update @ 0x800924F4 */
void pp_car_visuals_update(CarSlot *v, s16 op)
{
    Frame frame;
    s16 slot;
    s32 reverse;
    s32 lucent;
    s32 hulk;
    f32 sign;
    Car *model;
    const CarData *car;

    if (op == 0) {
        if (v->handle >= 0)
            scene_node_hide(v->handle, 0, 15);
        v->cb = 0;
        v->handle = -1;
        return;
    }
    slot = v->index;
    reverse = (v->flags & FLAG_REVERSE) != 0;
    sign = reverse ? 1.0f : -1.0f;
    model = &NAT_AT(cars, slot);
    frame.pos[0] = sign * NAT_AT(arr_8011B4B4, model->car_type).unk_0;
    frame.pos[1] = NAT_AT(arr_8011B4B4, model->car_type).unk_4;
    frame.pos[2] = 0.0f;
    if (model->state_3F8 == 0 || race_over.unk_0_0 != 0) {
        if (v->flags & FLAG_ANIM_ON) {
            v->flags = v->flags & (u32)~FLAG_GROW;
            v->flags = v->flags | 4608;
            if (model->sound == -1)
                sound_start(model);
        } else if (!(v->flags & FLAG_ACTIVE)) {
            car_vis_flag_clear(slot, (s16)reverse);
            scene_node_hide(v->handle, 0, 15);
            return;
        }
    }
    if (model->state_3F8 != 0 && !(v->flags & FLAG_ANIM_ON)) {
        scene_node_show(v->handle, 0, 15);
        v->flags = v->flags | 4368;
        v->state = 0;
        v->time = race_clock + unk_801239F0;
        if (model->sound == -1)
            sound_start(model);
    }
    if (v->flags & FLAG_ACTIVE) {
        s32 growing = (v->flags & FLAG_GROW) != 0;

        if (!growing && (v->flags & FLAG_SHRINK) && model->state_3F8 != 0 && race_over.unk_0_0 == 0) {
            v->flags = v->flags & (u32)~FLAG_SHRINK;
            v->flags = v->flags | FLAG_GROW;
            growing = 1;
        }
        if (growing) {
            if (v->time < race_clock) {
                scale_step(v, &frame, 1, unk_801239F4);
                if (v->state == STEPS) {
                    v->flags = v->flags & (u32)~4352;
                    sound_release(model);
                }
            }
        } else if (v->flags & FLAG_SHRINK) {
            if (v->time < race_clock) {
                scale_step(v, &frame, -1, unk_801239F8);
                if (v->state == -1) {
                    v->flags = v->flags & (u32)~4624;
                    sound_release(model);
                }
            }
        }
    }
    if (v->flags & FLAG_ANIM_ON) {
        NAT_CALL(mat3_copy(nat_map_n64(&c_identity[0]), FRAME_MAT), (mat3_copy)(identity, frame.mat),
                 nat_local_f32v(FRAME_MAT, frame.mat, 9));
        NAT_STAGE_F32V(FRAME_MAT, frame.mat, 9);
        NAT_CALL(mat3_rotate_x(NAT_AT(game_car, slot).pl_input->sy * unk_801239FC, FRAME_MAT),
                 (mat3_rotate_x)(NAT_AT(game_car, slot).pl_input->sy * unk_801239FC, (f32 (*)[3])frame.mat),
                 nat_local_f32v(FRAME_MAT, frame.mat, 9));
        NAT_STAGE_F32V(FRAME_MAT, frame.mat, 9);
        NAT_CALL(scene_node_pose_set(v->handle, 0, FRAME_MAT), (scene_node_pose_set)(v->handle, NULL, frame.mat));
        if (num_humans == 1) {
            NAT_STAGE_F32V(FRAME_POS, frame.pos, 3);
            rom_crash_effect_spawn(slot, reverse ? 7 : 6, 0, FRAME_POS);
        }
    }
    car = &NAT_AT(game_car, slot);
    hulk = (car->flags_E8 & 16) != 0;
    lucent = unk_80140418 != 0 || (car->flags_E8 & 8) != 0;
    if (pp_visual_show_set(!hulk && !car->hidden, nat_map_n64(v))) {
        visual_part_show_set(nat_map_n64(v), car->render_state >= 2, (s32)car->slot_35C);
        if (lucent)
            NAT_AT(models, v->handle).flags ^= 2147483648u;
        else
            NAT_AT(models, v->handle).flags &= 2147483647u;
    }
}

PPRet pp_thunk_car_visuals_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_visuals_update(car_slot_at(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_visuals_update = { "car_visuals_update", 0x800924F4u, "ii", 'v', 32, pp_thunk_car_visuals_update, 'g' };
