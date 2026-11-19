/*
 * car_object_collide — collision response between a car and a moving
 * collision body.
 *
 * Puts the car's position relative to the body in the body's frame and
 * checks it against the body's x and z limits (inside both: the car is
 * overlapping the box). With the flag at car+0x640 set and the car inside,
 * it calls car_push_apply and stops. Otherwise it builds a force: along
 * x and z a spring-like term from the relative velocity (x2500, clamped
 * to +/-4000) and, when beside the box, a penetration term; along y 100
 * times the relative velocity. The force is carried back into the car
 * frame, scaled by the body's mass over the mean of both masses, and
 * subtracted from the car's force at +0x124. The flag at +0x640 is then
 * set, unless already set, game mode 0x8014A110 is 6 or the car's record
 * state is 2, when 0x8017A634 is 1, is 2 for a mode-2 car, or the force
 * exceeds 0.8 of the car value at +0x63C.
 *
 * ROM: 0x800FD9F8 (1424 bytes)
 *
 * dc-direct: 0x800FD8DC=physics/car_push_apply.c, 0x800A61B0=math/mat3_mul_vec3.c, 0x8009E820=math/vec3_mul_mat3.c, 0x8008B3C8=math/vec3_length.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef car_object_collide   /* rom_calls.h: the registry call of this function */
#undef car_push_apply       /* the converted functions, called directly */
#undef mat3_mul_vec3
#undef vec3_mul_mat3

void car_push_apply(Car *car, const f32 *dir);
void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
f32 pp_vec3_length(const f32 *v);
void car_object_collide(s32 unused, Car *car, const MovcollBody *body, const f32 *dir, const f32 *pos);

/* car_object_collide @ 0x800FD9F8: `car` against the moving collision body `body` (its shape record holds the box limits and the mass);
 * `pos` is the contact position in the body's frame, `dir` the push direction. `unused` is the first argument, which the code never reads. */
void car_object_collide(s32 unused, Car *car, const MovcollBody *body, const f32 *dir, const f32 *pos)
{
    const MovcollRec *shape = body->record;
    f32 rel[3];         /* a difference of the car and the body: position, then velocity */
    f32 local_pos[3];   /* the car's position in the body's frame */
    f32 local_vel[3];   /* its velocity in the body's frame */
    f32 force[3];
    f32 tmp[3];
    f32 mass;
    f32 scale;
    s32 behind;
    s32 beside;
    s32 i;

    (void)unused;
    for (i = 0; i < 3; i++)
        rel[i] = car->reckonRWR[i] - body->pos[i];
    mat3_mul_vec3(rel, local_pos, body->m);
    behind = local_pos[2] < shape->bodyr[2] && local_pos[2] > shape->bodyr[3];
    beside = local_pos[0] < shape->bodyr[1] && local_pos[0] > shape->bodyr[0];
    if (behind && beside && car->enabled) {
        car_push_apply(car, dir);
        return;
    }
    rel[0] = car->reckon_RWA_x - body->vel[0];
    rel[1] = car->reckon_RWA_y - body->vel[1];
    rel[2] = car->reckon_RWA_z - body->vel[2];
    mat3_mul_vec3(rel, local_vel, body->m);
    if (behind && !beside) {
        force[2] = 0.0f;
    } else {
        force[2] = local_vel[2] * 2.5e3f;
        if (pos[2] > 0.0f) {
            if (force[2] > -4.0e3f)
                force[2] = -4.0e3f;
            if (beside) {
                tmp[2] = pos[2] - shape->bodyr[2];
                tmp[2] = tmp[2] * (1.0e4f * fabsf(tmp[2]));
                if (tmp[2] < force[2])
                    force[2] = tmp[2];
            }
        } else if (pos[2] < 0.0f) {
            if (force[2] < 4.0e3f)
                force[2] = 4.0e3f;
            if (beside) {
                tmp[2] = pos[2] - shape->bodyr[3];
                tmp[2] = tmp[2] * (1.0e4f * fabsf(tmp[2]));
                if (tmp[2] > force[2])
                    force[2] = tmp[2];
            }
        }
    }
    if (beside && !behind) {
        force[0] = 0.0f;
    } else {
        force[0] = local_vel[0] * 2.5e3f;
        if (pos[0] > 0.0f) {
            if (force[0] > -4.0e3f)
                force[0] = -4.0e3f;
            if (behind) {
                tmp[0] = pos[0] - shape->bodyr[1];
                tmp[0] = tmp[0] * (2.0e4f * fabsf(tmp[0]));
                if (tmp[0] < force[0])
                    force[0] = tmp[0];
            }
        } else if (pos[0] < 0.0f) {
            if (force[0] < 4.0e3f)
                force[0] = 4.0e3f;
            if (behind) {
                tmp[0] = pos[0] - shape->bodyr[0];
                tmp[0] = tmp[0] * (2.0e4f * fabsf(tmp[0]));
                if (tmp[0] > force[0])
                    force[0] = tmp[0];
            }
        }
    }
    force[1] = local_vel[1] * 1.0e2f;
    mass = (car->spring + shape->mass) * 0.5f;          /* spring: the word at +0x5C4 is the car's mass */
    vec3_mul_mat3(force, tmp, body->m);
    mat3_mul_vec3(tmp, local_pos, &car->reckon_UV_00);
    scale = shape->mass / mass;
    local_pos[0] = local_pos[0] * scale;
    local_pos[1] = local_pos[1] * scale;
    local_pos[2] = local_pos[2] * scale;
    car->CENTERFORCE_x = car->CENTERFORCE_x - local_pos[0];
    car->CENTERFORCE_y = car->CENTERFORCE_y - local_pos[1];
    car->CENTERFORCE_z = car->CENTERFORCE_z - local_pos[2];
    if (unk_8017A634 == 1 || (unk_8017A634 == 2 && car->kind == 2) || pp_vec3_length(local_pos) > car->crashthreshold * 0.8f) {
        if (game_mode != 6 && car->enabled == 0 && NAT_AT(game_car, car->slot_7C6).pl_excluded != 2)
            car->enabled = 1;
    }
}

PPRet pp_thunk_car_object_collide(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 dir[3], pos[3];
    u32 i;

    for (i = 0; i < 3; i++) {
        dir[i] = nt_rdf(a[3].v.i + 4 * i);
        pos[i] = nt_rdf(a[4].v.i + 4 * i);
    }
    car_object_collide((s32)a[0].v.i, (Car *)nat_ptr(a[1].v.i), (const MovcollBody *)nat_obj_at(NAT_SID_MovcollBody, a[2].v.i), dir, pos);
    return r;
}
const PPPortInfo pp_info_car_object_collide = { "car_object_collide", 0x800FD9F8u, "iiiii", 'v', 32, pp_thunk_car_object_collide, 'g' };
