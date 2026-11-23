/*
 * car_wheel_fx_spawn — spawns two effect objects at a wheel.
 *
 * Takes the wheel number (type 0..3); each wheel has a flag bit
 * (256 << type) in 0x801392D8[car] that makes it fire once until cleared.
 * Takes two objects from the pool at 0x8013F1E0. Each gets the car's
 * heading as its matrix (scaled down at low speed: reversing
 * 0.25 + 0.75 * speed / 70, forward 0.15 + 0.85 * speed / 90, below
 * speed 90), the wheel position as its position, the car's velocity times
 * a random factor in [-0.5, 0.5) as its velocity, and is lifted by 1.25.
 * The first object gets a scene node of texture 0 and the second one with
 * variant 4 (the node's model comes from the table at 0x8014295A).
 *
 * ROM: 0x8008E408 (1544 bytes)
 *
 * Native: the pool is entity_pool over the EffectEntity records effect_entities[] (the records car_effect_entities_update walks); the
 * allocation is nat_pool_alloc on the pool header (an EntityPool has a NatPool's layout) and its result is the record. The car is game_car[idx] (heading
 * dir_14, the three words at +0x2C that the original takes for the velocity (matrix[0..2]), the speed halfword at +0xF8, the wheel positions as the twelve consecutive floats from dr_tirepos_0_dr_tirepos), the
 * fired-wheel flags are carflags[idx].flags, the model ids texframes[205 + frame]. The scene node (scene_node_create) takes the record's matrix as the transform it follows. vec3_normalize, LookInDir and mat3_copy are the converted functions, called directly on the local direction and matrix. The random
 * factor is the LCG of seed as rand_float_max computes it. A wheel type above 3 or a car outside the six is a
 * fault.
 *
 * dc-direct: 0x8008E0B8=math/vec3_normalize.c, 0x8008B4C4=math/LookInDir.c, 0x8008D6B0=math/mat3_copy.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c
 */
#include <math.h>
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);   /* render/scene_node_create.c (the hub contract: the transform the node follows) */
#include "native/nat_host.h"

f32 pp_vec3_normalize(f32 *v);
void LookInDir(const f32 *dir, f32 (*m)[3]);
void mat3_copy(const f32 *src, f32 *dst);

#define WHEEL_POS_AT(k, m) (offsetof(CarData, m) == offsetof(CarData, dr_tirepos_0_dr_tirepos) + 4 * (k))
_Static_assert(WHEEL_POS_AT(3, dr_tirepos_1_x) && WHEEL_POS_AT(4, dr_tirepos_1_y) && WHEEL_POS_AT(5, dr_tirepos_1_z) &&
               WHEEL_POS_AT(6, dr_tirepos_2_x_8C) && WHEEL_POS_AT(7, dr_tirepos_2_y_90) && WHEEL_POS_AT(8, dr_tirepos_2_z_94) &&
               WHEEL_POS_AT(9, dr_tirepos_3_x) && WHEEL_POS_AT(10, dr_tirepos_3_y) && WHEEL_POS_AT(11, dr_tirepos_3_z),
               "the wheel positions are not twelve consecutive floats");

void pp_car_wheel_fx_spawn(s16 idx, u32 type);

static f32 pp_rand_float_max(f32 max)
{
    seed.unk_0_0 = (s32)((u32)seed.unk_0_0 * 1103515245u + 12345u);
    return ((f32)((seed.unk_0_0 >> 16) & 32767) * max) / 32768.0f;
}

/* takes a record of the pool; NULL when it is empty */
_Static_assert(sizeof(EntityPool) == sizeof(NatPool) && offsetof(EntityPool, active) == offsetof(NatPool, active) && offsetof(EntityPool, free) == offsetof(NatPool, free) &&
               offsetof(EntityPool, doubly) == offsetof(NatPool, doubly), "EntityPool is not a NatPool");

static EffectEntity *fx_alloc(void)
{
    return (EffectEntity *)nat_pool_alloc((NatPool *)&entity_pool);
}

/* the position, velocity and lift both objects get; the frame word the object is created with is `frame` */
static void fx_motion(EffectEntity *o, const CarData *car, u32 type, s16 frame)
{
    const f32 *wheel = car->dr_tirepos_0_dr_tirepos + nat_idx((s32)type, 4) * 3;
    f32 r;

    o->position[0] = wheel[0];
    o->position[1] = wheel[1];
    o->position[2] = wheel[2];
    o->velocity[0] = car->matrix[0];
    o->velocity[1] = car->matrix[1];
    o->velocity[2] = car->matrix[2];
    r = pp_rand_float_max(1.0f) - 0.5f;
    o->frame = frame;
    o->velocity[0] = o->velocity[0] * r;
    o->velocity[1] = o->velocity[1] * r;
    o->velocity[2] = o->velocity[2] * r;
    o->position[0] = o->position[0] + o->velocity[0];
    o->position[1] = o->position[1] + o->velocity[1];
    o->position[2] = o->position[2] + o->velocity[2];
    o->position[1] = o->position[1] + 1.25f;
}

static void fx_node(EffectEntity *o, s32 model)
{
    s32 h = scene_node_create(model, (Xform *)o->matrix, (s16)-1, 262144);

    o->handle_hi = (s16)((u32)h >> 16);
    o->index = (s16)h;
}

void pp_car_wheel_fx_spawn(s16 idx, u32 type)
{
    const CarData *car = &NAT_AT(game_car, idx);
    u32 *flags = &NAT_AT(carflags, idx).flags;
    s16 speed = (s16)((s16)((u32)car->mph_F8 >> 16) >> 2);
    s16 aspeed = pp_f2i_s16(fabsf((f32)speed));
    f32 scale = 0.0f;
    f32 dir[3];
    f32 mat[3][3];
    EffectEntity *o;
    u32 fl;
    s32 k;

    switch (type) {
    case 0:
        if (*flags & 256)
            return;
        *flags = *flags | 256;
        break;
    case 1:
        if (*flags & 512)
            return;
        *flags = *flags | 512;
        break;
    case 2:
        if (*flags & 1024)
            return;
        *flags = *flags | 1024;
        break;
    case 3:
        if (*flags & 2048)
            return;
        *flags = *flags | 2048;
        break;
    }
    o = fx_alloc();
    if (o == NULL)
        return;
    o->timer = 0.0333333f;
    o->car = idx;
    fl = (type << 17) | 16;
    o->flags = fl;
    dir[0] = car->dir_14[0];
    dir[1] = car->dir_14[1];
    dir[2] = car->dir_14[2];
    pp_vec3_normalize(dir);
    LookInDir(dir, mat);
    mat3_copy(&mat[0][0], o->matrix);
    if (aspeed < 90) {
        if (speed < 0)
            scale = ((f32)aspeed / 7.0e1f) * 0.75f + 0.25f;
        else
            scale = ((f32)aspeed / 9.0e1f) * 0.85f + 0.15f;
        for (k = 0; k < 9; k++)
            o->matrix[k] = o->matrix[k] * scale;
    }
    fx_motion(o, car, type, 0);
    fx_node(o, (s32)NAT_AT(texframes, 205 + 0).tex_id_0);
    o = fx_alloc();
    if (o == NULL)
        return;
    o->timer = 0.0333333f;
    o->flags = fl;
    o->car = idx;
    mat3_copy(&mat[0][0], o->matrix);
    if (aspeed < 90) {
        for (k = 0; k < 9; k++)
            o->matrix[k] = o->matrix[k] * scale;
    }
    fx_motion(o, car, type, 4);
    fx_node(o, (s32)NAT_AT(texframes, 205 + 4).tex_id_0);
}

PPRet pp_thunk_car_wheel_fx_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_wheel_fx_spawn((s16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_wheel_fx_spawn = { "car_wheel_fx_spawn", 0x8008E408u, "ii", 'v', 32, pp_thunk_car_wheel_fx_spawn, 'g' };
