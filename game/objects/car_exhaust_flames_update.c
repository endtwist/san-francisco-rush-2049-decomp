/*
 * car_exhaust_flames_update — per-frame update of three models attached to a car.
 *
 * idx is the car slot, hidden hides the three scene nodes (the car part slots,
 * 64 bytes per car; ids +4, +8, +12) and returns. Otherwise it
 * shows them, gives them a colour whose alpha is 128 for cars after the first
 * in mode 2, or the car's byte at +929 in mode 6 with flag bit 1, and copies
 * the orientation of the car's first model node to each of them with a
 * position 5.6 units behind it along the node's third row. It then sets the
 * car's scale vector (+884): 0.1, 0.1, 0.2 for a car with +900 == 3 in mode 6;
 * a random flicker around 0.25, 0.25, 0.55 when the car's s16 at +248 is
 * negative; otherwise a value that depends on the car state (+976 of the
 * 2056-byte record) and the same random flicker. The scale is applied with
 * mat3_scale. et_rand is the game's linear congruential generator
 * (seed, 1103515245 * x + 12345, bits 16 to 30).
 *
 * ROM: 0x800930A4 (2684 bytes)  car_exhaust_flames_update
 * ROM: none (C helper)  et_rand
 *
 * Native: the three flame models are the car part slot's ids 1 to 3 (CarPartSlot), their scene objects the Xform that the model's obj word points at (a
 * matrix and a translation), the source the object of id 0; the car is a CarData (scale_374, mph_F8_, the flags), its state a Car (throttle, rpm, respawn). The colour
 * word is a local and is stored into the three models (v3C). mat3_copy and mat3_scale are direct calls on the objects' matrices.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
void mat3_copy(const f32 *src, f32 *dst);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void scene_node_hide(s32 node, s32 mode, u32 views);
void scene_node_show(s32 node, s32 mode, u32 views);

static s32 pp_et_rand(void);
void pp_car_exhaust_flames_update(s16 idx, s32 hidden);

static /* et_rand @ 0x00000000 */
s32 pp_et_rand(void)
{
    seed.state = (s32)((u32)seed.state * 1103515245u + 12345u);
    return (seed.state >> 16) & 32767;
}

static Xform *scene_obj_of(s32 handle)
{
    return NAT_AT(models, (s16)handle).obj;
}

static f32 xform_pos_get(const Xform *x, s32 axis)
{
    return axis == 0 ? x->pos_x : axis == 1 ? x->pos_y : x->pos_z;
}

/* the scale of the flame matrix rows: one component of the car's scale vector, flickering by the random generator */
static void settle_scale(f32 *scale, f32 centre, f32 range, f32 low_gate, f32 floor_)
{
    if (*scale < low_gate) {
        *scale = centre - ((f32)pp_et_rand() * range) / 32768.0f;
    } else {
        *scale = *scale - (((f32)pp_et_rand() * 0.025f) / 32768.0f + 0.01f);
        if (*scale < floor_)
            *scale = floor_;
    }
}

/* car_exhaust_flames_update @ 0x800930A4 */
void pp_car_exhaust_flames_update(s16 idx, s32 hidden)
{
    CarPartSlot *mdl = &NAT_AT(car_part_slots, idx);
    CarData *car;
    Car *st;
    Xform *src;
    Xform *flame[3];
    u32 colour;
    s32 big;
    s32 j;
    f32 pos[3];
    f32 f;

    colour = car_part_color_words[11];
    if (hidden) {
        scene_node_hide(mdl->model_nodes[1], 1, 15);
        scene_node_hide(mdl->model_nodes[2], 1, 15);
        scene_node_hide(mdl->model_nodes[3], 1, 15);
        return;
    }
    scene_node_show(mdl->model_nodes[1], 0, 15);
    scene_node_show(mdl->model_nodes[2], 0, 15);
    scene_node_show(mdl->model_nodes[3], 0, 15);
    if (game_mode == 2 && idx > 0) {
        colour = (colour & ~0xFFu) | 128u;
    } else if (game_mode == 6 && (NAT_AT(game_car, idx).pl_flags & 1)) {
        colour = (colour & ~0xFFu) | (u32)NAT_AT(game_car, idx).pl_armour_alpha;
    }
    NAT_AT(models, (s16)mdl->model_nodes[1]).v3C = colour;
    NAT_AT(models, (s16)mdl->model_nodes[2]).v3C = colour;
    NAT_AT(models, (s16)mdl->model_nodes[3]).v3C = colour;
    car = &NAT_AT(game_car, idx);
    src = scene_obj_of(mdl->model_nodes[0]);
    for (j = 0; j < 3; j++)
        pos[j] = (src->m[3 + j] + src->m[3 + j]) + xform_pos_get(src, j);
    for (j = 0; j < 3; j++)
        pos[j] = src->m[6 + j] * -5.6f + pos[j];
    for (j = 0; j < 3; j++) {
        flame[j] = scene_obj_of(mdl->model_nodes[j + 1]);
        mat3_copy(src->m, flame[j]->m);
        flame[j]->pos_x = pos[0];
        flame[j]->pos_y = pos[1];
        flame[j]->pos_z = pos[2];
    }
    big = 0;
    if (game_mode == 6 && car->pl_weapon == 3) {
        big = 1;
        car->flame_scale[0] = 0.1f;
        car->flame_scale[1] = 0.1f;
        car->flame_scale[2] = 0.2f;
    } else if ((car->mph_F8_ >> 2) < 0) {
        car->flame_scale[0] = 0.25f - ((f32)pp_et_rand() * 0.15f) / 32768.0f;
        car->flame_scale[1] = 0.25f - ((f32)pp_et_rand() * 0.15f) / 32768.0f;
        car->flame_scale[2] = 0.55f - ((f32)pp_et_rand() * 0.1f) / 32768.0f;
    } else {
        st = &NAT_AT(cars, idx);
        if (st->throttle < 0.1f) {
            settle_scale(&car->flame_scale[0], 0.25f, 0.15f, 0.28f, 0.2f);
            settle_scale(&car->flame_scale[1], 0.25f, 0.15f, 0.28f, 0.2f);
            settle_scale(&car->flame_scale[2], 0.55f, 0.1f, 0.58f, 0.5f);
        } else {
            f = ((f32)st->rpm * 1.35f) / 1.0e4f + 0.2f;
            if (f > 1.0f)
                f = 1.0f;
            car->flame_scale[0] = f - ((f32)pp_et_rand() * 0.15f) / 32768.0f;
            car->flame_scale[1] = f - ((f32)pp_et_rand() * 0.15f) / 32768.0f;
            f = (f32)st->rpm / 1.0e4f + 0.5f;
            if (f > 1.0f)
                f = 1.0f;
            car->flame_scale[2] = f - ((f32)pp_et_rand() * 0.1f) / 32768.0f;
        }
    }
    flame[0]->m[6] = flame[0]->m[6] * car->flame_scale[0];
    flame[0]->m[7] = flame[0]->m[7] * car->flame_scale[0];
    flame[0]->m[8] = flame[0]->m[8] * car->flame_scale[0];
    flame[1]->m[6] = flame[1]->m[6] * car->flame_scale[1];
    flame[1]->m[7] = flame[1]->m[7] * car->flame_scale[1];
    flame[1]->m[8] = flame[1]->m[8] * car->flame_scale[1];
    if (big) {
        mat3_scale((const f32 (*)[3])flame[2]->m, (f32 (*)[3])flame[2]->m, car->flame_scale[2]);
    } else {
        for (j = 0; j < 6; j++)
            flame[2]->m[j] = flame[2]->m[j] * car->flame_scale[2];
    }
    if (game_mode == 6 && NAT_AT(cars, idx).respawn >= 0) {
        NAT_AT(models, (s16)mdl->model_nodes[1]).flags |= 2147483648u;
        NAT_AT(models, (s16)mdl->model_nodes[2]).flags |= 2147483648u;
        NAT_AT(models, (s16)mdl->model_nodes[3]).flags |= 2147483648u;
    } else if (cheat_invisible_car != 0 || (car->flags & 8)) {
        NAT_AT(models, (s16)mdl->model_nodes[1]).flags ^= 2147483648u;
        NAT_AT(models, (s16)mdl->model_nodes[2]).flags ^= 2147483648u;
        NAT_AT(models, (s16)mdl->model_nodes[3]).flags ^= 2147483648u;
    } else {
        NAT_AT(models, (s16)mdl->model_nodes[1]).flags &= 2147483647u;
        NAT_AT(models, (s16)mdl->model_nodes[2]).flags &= 2147483647u;
        NAT_AT(models, (s16)mdl->model_nodes[3]).flags &= 2147483647u;
    }
}

PPRet pp_thunk_car_exhaust_flames_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_exhaust_flames_update((s16)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_exhaust_flames_update = { "car_exhaust_flames_update", 0x800930A4u, "ii", 'v', 32, pp_thunk_car_exhaust_flames_update, 'g' };
