/*
 * setFBCollisionForce — car-to-car contact force for one corner hit.
 *
 * m1 and m2 are the two car bodies and pos is the contact point in m2's frame.
 * The relative position and velocity are rotated into m2's frame; if the
 * contact lies inside m2's body box both ways it calls ForceApart instead.
 * Otherwise it builds a force from the relative velocity (x/z clamped to
 * +-4000, a 20000 * |overlap| spring term at the box edge, y = 100 * velocity),
 * splits it by the mass ratio and applies it as opposite centre forces on the
 * two cars. A hard hit sets each body's damage flag (+0x640). In battle mode
 * (game_mode 6) a car carrying the attack state (0x384 == 5) hitting an
 * opposing-team car with its charge timer at zero or below sets the timer to
 * 1/3, takes one off its counter and calls the battle hit function 0x8038D3A4.
 *
 * Native: the bodies are Car records (m, m1, m2), the players CarData records of their slots, pos and dir vectors the thunk reads into locals; the body
 * box is the twelve BODYR floats from +0xF4 (four corners), the matrices and vectors of a body consecutive floats of its record. The vector
 * callees (mat3_mul_vec3, vec3_mul_mat3, vec3_length, ForceApart) are the native functions, called directly; the battle damage is a registry call.
 *
 * ROM: 0x800CE358 (2356 bytes)
 *
 * dc-direct: 0x800A61B0=math/mat3_mul_vec3.c, 0x8009E820=math/vec3_mul_mat3.c, 0x8008B3C8=math/vec3_length.c, 0x800CE1EC=physics/ForceApart.c
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
#undef mat3_mul_vec3        /* the converted functions, called directly */
#undef vec3_mul_mat3
#undef vec3_length
#undef ForceApart

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
f32 pp_vec3_length(const f32 *v);
void ForceApart(Car *car, Car *a, Car *b, const f32 *dir);

void pp_setFBCollisionForce(Car *m, Car *m1, Car *m2, const f32 *dir, const f32 *pos);

/* the four corners of a body's box: [corner][x y z], the floats BODYR_0_x .. BODYR_3_z_120 of the record */
static const f32 *body_box(const Car *c) { return &c->BODYR_0_x; }
/* the matrix (reckon_UV_00 .. 22), the relative world position (reckonRWR), velocity (RWV_x_220) and acceleration (reckon_RWA_x) of a body */
static const f32 *body_matrix(const Car *c) { return &c->reckon_UV_00; }
static f32 *body_centre_force(Car *c) { return &c->CENTERFORCE_x; }

static CarData *player_of(const Car *c)
{
    return &NAT_AT(game_car, c->slot_7C6);
}

/* setFBCollisionForce @ 0x800CE358 */
void pp_setFBCollisionForce(Car *m, Car *m1, Car *m2, const f32 *dir, const f32 *pos)
{
    f32 force[3];       /* the frame's +0 */
    f32 rel[3];         /* +12 */
    f32 local_a[3];     /* +36 */
    f32 local_b[3];     /* +48 */
    f32 local_c[3];     /* +60 */
    f32 mass;
    f32 scale;
    s32 beside;
    s32 behind;
    s32 flag;
    s32 k;
    s32 time;
    const f32 *box = body_box(m2);
    CarData *c1;
    CarData *c2;

    if (m1->slot_7C6 >= 0 && m2->slot_7C6 >= 0 && game_mode != 6) {
        c1 = player_of(m1);
        c2 = player_of(m2);
        if (c1->hidden) {
            m2->enabled = 1;
            c1->hidden = 0;
            m2->RWV_x_220 = m2->RWV_x_220 * 0.5f;
            m2->RWV_y = m2->RWV_y * 0.5f;
            m2->RWV_z_228 = m2->RWV_z_228 * 0.5f;
        }
        if (c2->hidden) {
            m1->enabled = 1;
            c2->hidden = 0;
            m1->RWV_x_220 = m1->RWV_x_220 * 0.5f;
            m1->RWV_y = m1->RWV_y * 0.5f;
            m1->RWV_z_228 = m1->RWV_z_228 * 0.5f;
        }
    }
    rel[0] = m1->reckonRWR[0] - m2->reckonRWR[0];
    rel[1] = m1->reckonRWR[1] - m2->reckonRWR[1];
    rel[2] = m1->reckonRWR[2] - m2->reckonRWR[2];
    mat3_mul_vec3(rel, local_b, body_matrix(m2));
    beside = local_b[2] < box[0 * 3 + 2] && local_b[2] > box[3 * 3 + 2];
    behind = local_b[0] < box[0 * 3 + 0] && local_b[0] > box[3 * 3 + 0];
    if (game_mode == 6 && NAT_AT(team_table, player_of(m1)->pl_car) != NAT_AT(team_table, player_of(m2)->pl_car)) {
        c1 = player_of(m1);
        c2 = player_of(m2);
        if (c1->pl_weapon == 5 && m2->respawn == -1 && c1->pl_refire_time <= (f32)0 && c2->clear == 0) {
            rel[0] = m2->reckonRWR[0] - m1->reckonRWR[0];
            rel[1] = m2->reckonRWR[1] - m1->reckonRWR[1];
            rel[2] = m2->reckonRWR[2] - m1->reckonRWR[2];
            mat3_mul_vec3(rel, local_c, body_matrix(m1));
            if (local_c[2] > 2.25f) {
                c1->pl_refire_time = 0.3333333f;
                c1->pl_ammo = (s8)(c1->pl_ammo - 1);
                time = 160;
                time = (s32)((f32)time + m1->magvel_3F0 * 7.0f);
                pp_call_v(0x8038D3A4u, "iii", "func_8038D3A4", 3, pp_ai(nat_map_n64(c1)), pp_ai(nat_map_n64(c2)), pp_ai((u32)time));
            }
        } else if (c2->pl_weapon == 5 && m1->respawn == -1 && c2->pl_refire_time <= (f32)0 && c1->clear == 0) {
            if (local_b[2] > 2.25f) {
                c2->pl_refire_time = 0.3333333f;
                c2->pl_ammo = (s8)(c2->pl_ammo - 1);
                time = 160;
                time = (s32)((f32)time + m2->magvel_3F0 * 7.0f);
                pp_call_v(0x8038D3A4u, "iii", "func_8038D3A4", 3, pp_ai(nat_map_n64(c2)), pp_ai(nat_map_n64(c1)), pp_ai((u32)time));
            }
        }
    }
    if (beside && behind) {
        ForceApart(m, m1, m2, dir);
        return;
    }
    rel[0] = m1->reckon_RWA_x - m2->reckon_RWA_x;
    rel[1] = m1->reckon_RWA_y - m2->reckon_RWA_y;
    rel[2] = m1->reckon_RWA_z - m2->reckon_RWA_z;
    mat3_mul_vec3(rel, local_a, body_matrix(m2));
    if (beside) {
        force[2] = (f32)0;
    } else {
        force[2] = local_a[2] * 2.0e3f;
        if (pos[2] > 0.0f) {
            if (force[2] > -4.0e3f)
                force[2] = -4.0e3f;
        } else if (pos[2] < 0.0f) {
            if (force[2] < 4.0e3f)
                force[2] = 4.0e3f;
        }
    }
    if (behind) {
        force[0] = (f32)0;
    } else {
        force[0] = local_a[0] * 2.0e3f;
        if (pos[0] > 0.0f) {
            if (force[0] > -4.0e3f)
                force[0] = -4.0e3f;
            if (beside) {
                rel[0] = pos[0] - box[2 * 3 + 0];
                k = 20000;
                rel[0] = rel[0] * ((f32)k * fabsf(rel[0]));
                if (rel[0] < force[0])
                    force[0] = rel[0];
            }
        } else if (pos[0] < 0.0f) {
            if (force[0] < 4.0e3f)
                force[0] = 4.0e3f;
            if (beside) {
                rel[0] = pos[0] - box[1 * 3 + 0];
                k = 20000;
                rel[0] = rel[0] * ((f32)k * fabsf(rel[0]));
                if (rel[0] > force[0])
                    force[0] = rel[0];
            }
        }
    }
    force[1] = local_a[1] * 1.0e2f;
    mass = (m1->spring + m2->spring) * 0.5f;
    vec3_mul_mat3(force, rel, body_matrix(m2));
    mat3_mul_vec3(rel, local_b, body_matrix(m1));
    scale = m2->spring / mass;
    local_b[0] = local_b[0] * scale;
    local_b[1] = local_b[1] * scale;
    local_b[2] = local_b[2] * scale;
    body_centre_force(m1)[0] = body_centre_force(m1)[0] - local_b[0];
    body_centre_force(m1)[1] = body_centre_force(m1)[1] - local_b[1];
    body_centre_force(m1)[2] = body_centre_force(m1)[2] - local_b[2];
    flag = m1->kind == 2 || m2->kind == 2;
    if (unk_8017A634 == 1 || (unk_8017A634 == 2 && flag) || pp_vec3_length(local_b) > m1->crashthreshold * 0.5f) {
        if (game_mode != 6 && m1->enabled == 0 && player_of(m1)->pl_excluded != 2)
            m1->enabled = 1;
    }
    scale = m1->spring / mass;
    force[0] = force[0] * scale;
    force[1] = force[1] * scale;
    force[2] = force[2] * scale;
    body_centre_force(m2)[0] = body_centre_force(m2)[0] + force[0];
    body_centre_force(m2)[1] = body_centre_force(m2)[1] + force[1];
    body_centre_force(m2)[2] = body_centre_force(m2)[2] + force[2];
    if (unk_8017A634 == 1 || (unk_8017A634 == 2 && flag) || pp_vec3_length(force) > m2->crashthreshold * 0.5f) {
        if (game_mode != 6 && m2->enabled == 0 && player_of(m2)->pl_excluded != 2)
            m2->enabled = 1;
    }
}

PPRet pp_thunk_setFBCollisionForce(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 dir[3] = { nt_rdf(a[3].v.i), nt_rdf(a[3].v.i + 4), nt_rdf(a[3].v.i + 8) };
    f32 pos[3] = { nt_rdf(a[4].v.i), nt_rdf(a[4].v.i + 4), nt_rdf(a[4].v.i + 8) };

    pp_setFBCollisionForce((Car *)nat_ptr(a[0].v.i), (Car *)nat_ptr(a[1].v.i), (Car *)nat_ptr(a[2].v.i), dir, pos);
    return r;
}
const PPPortInfo pp_info_setFBCollisionForce = { "setFBCollisionForce", 0x800CE358u, "iiiii", 'v', 32, pp_thunk_setFBCollisionForce, 'g' };
