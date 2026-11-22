/*
 * anim_state_update — per-frame update of one wheel visual of a car.
 *
 * v is the visual slot (a CarSlot of the car: the tire index in the state word, the scene object in the handle, the car in the index, the
 * accumulated spin angle and its last update time). With op 0 it hides the scene object, clears the callback and object id and returns.
 * Otherwise it shows or hides the object (visual_show_set, visual_part_show_set), takes the wheel height from the suspension plus the tire radius
 * and position from the car spec (clamped to 0..0.5, with random jitter when the surface code is 1), adds a camera-shake term for the controlling
 * player's front-left wheel, advances the spin angle by angular velocity times elapsed time (a fixed step above 64 rad/s), steers the front
 * wheels, and for tire 0 picks the blurred or sharp tire texture. It then builds the rotation, applies a per-car-type scale and sets the scene
 * node pose; translucency toggles node flag bit 31.
 *
 * ROM: 0x8008D93C (1840 bytes)
 * Native: the pose, matrix and euler angles are one local (nat_local_addr for the callees that still take N64 addresses). The per-tire members
 * of the car record (suspension, angular velocity, surface code, tire description) are named per tire in the model, hence the switches; the byte
 * 0x8015978C is the high byte of arr_80157248[596].v_0[2] (the model has no member of its own for it).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "car_native.h"
#include "rom_calls.h"
#undef scene_node_hide
void scene_node_hide(s32 node, s32 mode, u32 views);
s32 pp_visual_show_set(s32 flag, u32 obj);
void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word);

void pp_anim_state_update(CarSlot *v, s16 op);

static f32 tire_suspension(const Car *m, s32 tire)
{
    switch (nat_index(tire, 4, __LINE__)) {
    case 0: return m->suscomp_0;
    case 1: return m->suscomp_1_5D0;
    case 2: return m->suscomp_2;
    default: return m->suscomp_3;
    }
}

static f32 tire_angvel(const Car *m, s32 tire)
{
    switch (nat_index(tire, 4, __LINE__)) {
    case 0: return m->tire0_angvel;
    case 1: return m->tire1_angvel;
    case 2: return m->tire2_angvel;
    default: return m->tire3_angvel;
    }
}

static u16 tire_surface_code(const Car *m, s32 tire)
{
    return nat_index(tire, 4, __LINE__) < 3 ? m->sviscode[tire] : m->sviscode_3;
}

static f32 tire_radius(const CarSpec *spec, s32 tire)
{
    const TireDesc *d;

    switch (nat_index(tire, 4, __LINE__)) {
    case 0: d = spec->tire_info_0; break;
    case 1: d = spec->tire_info_1; break;
    case 2: d = spec->tire_info_2; break;
    default: d = spec->tire_info_3; break;
    }
    return d->v[0];
}

/* the byte at N64 0x8015978C */
static s8 unk_8015978C(void)
{
    return (s8)((u16)arr_80157248[596].v_0[2] >> 8);
}

/* anim_state_update @ 0x8008D93C */
void pp_anim_state_update(CarSlot *v, s16 op)
{
    struct {
        f32 pos[3];
        f32 mat[9];
        f32 euler[3];
    } frame;
    u32 fa;
    f32 spring, spring2, t, vel, lastpos, scale;
    const Car *m;
    const CarData *car;
    const CarSpec *config;
    s16 tire, slot, mph, row, index;
    s8 controller;
    s32 lucent, show, appearance;
    u32 v_addr;

    if (op == 0) {
        scene_node_hide(v->handle, 1, 15);
        v->cb = 0;
        v->handle = -1;
        return;
    }
    slot = v->index;
    tire = v->state;
    m = &NAT_AT(cars, slot);
    car = &NAT_AT(game_car, slot);
    spring = tire_suspension(m, tire);
    lucent = unk_80140418 != 0;
    if (!lucent)
        lucent = (car->flags_E8 & 8) != 0;
    mph = (s16)(car->mph_F8_ >> 2);
    controller = car->slot_35C;
    appearance = (s32)car->flags_E8;
    if (m->kind == 2)
        row = (s16)(m->slot_7C6 + 1);
    else
        row = 0;
    config = NAT_AT(car_spec_table, m->car_type).spec;
    show = (appearance & 16) == 0;
    if (show)
        show = car->hidden == 0;
    v_addr = nat_map_n64(v);
    if (!pp_visual_show_set(show, v_addr))
        return;
    visual_part_show_set(v_addr, car->render_state >= 2, (s32)controller);
    if (tire_surface_code(m, tire) == 1) {
        t = (f32)(mph >> 2) * unk_80123940;
        if (t > unk_8012393C)
            t = unk_8012393C;
        spring = spring + ((f32)rom_rand() * t) / 32768.0f;
    }
    if (spring < (f32)0)
        spring = (f32)0;
    else if (spring > 0.5f)
        spring = 0.5f;
    memset(&frame, 0, sizeof frame);
    frame.pos[0] = NAT_AT(config->tire_pos_x, tire);
    frame.pos[1] = (tire_radius(config, tire) + NAT_AT(config->tire_pos_y, tire)) + spring;
    frame.pos[2] = NAT_AT(config->tire_positions, tire);
    if (controller >= 0 && car->render_state == 1 && tire == 0) {
        View *view = &NAT_AT(views, controller);

        t = (f32)(mph >> 2) * unk_80123944;
        if (tire_surface_code(m, tire) == 1)
            spring2 = (((f32)rom_rand() * 2.0f) / 32768.0f - 1.0f) * t;
        else if (tire_surface_code(m, tire) == 8)
            spring2 = (f32)0;
        else
            spring2 = ((((f32)rom_rand() * 2.0f) / 32768.0f - 1.0f) * t) * 0.25f;
        view->spring_save = view->spring_save * 0.75f + spring2;
    }
    vel = tire_angvel(m, tire);
    lastpos = v->angle;
    if (vel > 64.0f)
        lastpos = lastpos + unk_80123948;
    else
        lastpos = lastpos + vel * (race_clock - v->time);
    v->angle = lastpos;
    v->time = race_clock;
    frame.euler[0] = -lastpos;
    frame.euler[1] = tire < 2 ? -m->steerangle : (f32)0;
    frame.euler[2] = (f32)0;
    if (tire == 0) {
        index = m->body_type;
        if (vel > 64.0f) {
            if (!unk_80156994 && unk_8015978C() >= 0 && unk_8015978C() < 6)
                index = 0;
            else
                index = NAT_AT(arr_80123264, index);
        } else {
            index = (s16)(index + 3);
            if (!unk_80156994 && unk_8015978C() >= 0 && unk_8015978C() < 6)
                index = 16;
        }
        pp_scene_node_tex_set(v->handle, nat_map_n64(NAT_AT(texdef_ref, index).def), -1);
    }
    fa = nat_local_addr(&frame, sizeof frame);
    euler_to_matrix(fa + (u32)offsetof(__typeof__(frame), mat), fa + (u32)offsetof(__typeof__(frame), euler));
    if (tire >= 2)
        scale = NAT_AT(wheel_scale_rear, row * 13 + m->car_type);
    else
        scale = NAT_AT(wheel_scale_front, row * 13 + m->car_type);
    if (scale != 1.0f)
        mat3_scale(fa + (u32)offsetof(__typeof__(frame), mat), fa + (u32)offsetof(__typeof__(frame), mat), scale);
    scene_node_pose_set(v->handle, fa, fa + (u32)offsetof(__typeof__(frame), mat));
    nat_local_release(&frame);
    if (lucent)
        NAT_AT(models, v->handle).flags ^= 2147483648u;
    else
        NAT_AT(models, v->handle).flags &= 2147483647u;
}

PPRet pp_thunk_anim_state_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_anim_state_update(car_slot_at(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_anim_state_update = { "anim_state_update", 0x8008D93Cu, "ii", 'v', 32, pp_thunk_anim_state_update, 'g' };
