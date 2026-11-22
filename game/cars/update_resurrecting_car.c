/*
 * update_resurrecting_car — per-frame respawn flight of a car.
 *
 * Runs while the car's respawn state (moving_state) is 0 or more. On the first frame (state 0) it takes the distance between the init
 * position and the respawn position, uses a lift of distance / 8 (at most 100) and builds a waypoint for the car's node in the table
 * resurrect_nodes: the interpolated position raised by the lift. Every frame the state is incremented and the time since resurrect_time
 * is compared with the flight duration (respawn_settle_time). In the first half the position eases from init_pos to the waypoint and
 * the orientation quaternion is interpolated from quat_start to quat_end and rebuilt into the car matrix; in the second half the
 * position runs from the waypoint to the respawn position. The position goes to the car's reckoned position (RWR). When the duration
 * has passed the state becomes -2 (picked up by check_if_finished_resurrecting) and the car is unhidden if its slot kind is 6 or it is
 * locally controlled. For slot kind 6 the angular velocity is damped towards zero during the first half.
 *
 * Native: the car is a Car; the locals the original kept in its frame (the difference, the interpolated position, the quaternion and the
 * matrix between the two matrix calls) are local arrays, and interpolate, vec3_length, make_uvs_from_quat, mat3_copy and
 * car_orientation_renormalize are direct calls on them and on the car's members.
 *
 * ROM: 0x800D000C (884 bytes)
 */
#include <stddef.h>
#include <math.h>
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

#undef update_resurrecting_car /* rom_calls.h: the registry call macro of this function */
#undef interpolate
#undef mat3_copy
#undef make_uvs_from_quat
#undef car_orientation_renormalize

void update_resurrecting_car(Car *m);
void interpolate(const f32 *a, const f32 *b, s16 n, f32 lo, f32 hi, f32 t, f32 *out);
void mat3_copy(const f32 *src, f32 *dst);
void make_uvs_from_quat(const f32 *q, f32 (*uvs)[3]);
f32 pp_vec3_length(const f32 *v);
void car_orientation_renormalize(Car *car);

_Static_assert(offsetof(Car, unk_664) == offsetof(Car, raw_660) + sizeof(f32) && offsetof(Car, raw_668) == offsetof(Car, raw_660) + 2 * sizeof(f32),
               "the respawn position is not three consecutive floats");
_Static_assert(offsetof(Car, UV_22_30C) == offsetof(Car, UV_00_2EC) + 8 * sizeof(f32) && offsetof(Car, UV_12) == offsetof(Car, UV_00_2EC) + 5 * sizeof(f32),
               "the car's matrix is not nine consecutive floats");

void update_resurrecting_car(Car *m)
{
    f32 f32_state;
    f32 temp;
    f32 scale;
    f32 pos[3];      /* the interpolated position */
    f32 uvs[3][3];   /* the matrix built from the interpolated quaternion */
    f32 quat[4];     /* the interpolated quaternion */
    f32 *rwv[3];
    s16 i;
    s16 node = m->slot_7C6;
    f32 *waypoint = resurrect_nodes[nat_idx(node, 34)].pos;
    f32 *respawn_pos = &m->raw_660;

    rwv[0] = &m->RWV_x_220;
    rwv[1] = &m->RWV_y;
    rwv[2] = &m->RWV_z_228;
    if (m->respawn == 0) {
        f32 diff[3];

        diff[0] = m->init_pos[0] - m->raw_660;
        diff[1] = m->init_pos[1] - m->unk_664;
        diff[2] = m->init_pos[2] - m->raw_668;
        temp = pp_vec3_length(diff) / (f32)8;
        if (temp > (f32)100)
            temp = (f32)100;
        interpolate(m->init_pos, respawn_pos, 3, 0.0f, respawn_settle_time, respawn_settle_time / (f32)2, waypoint);
        resurrect_nodes[node].pos[1] = resurrect_nodes[node].pos[1] + temp;
        m->flags = (u32)((s32)m->flags & ~8);
    }
    m->respawn = (s16)(m->respawn + 1);
    f32_state = m->clock - m->resurrect_time;
    if (f32_state > respawn_settle_time) {
        if ((s32)m->flags & 16)
            m->flags = (u32)((s32)m->flags & ~16);
        m->respawn = -2;
        if (slots[nat_idx(node, 14)].kind_7 == 6 || m->s7CA)
            m->hide_car_7DF_ = 0;
    } else {
        if ((s32)m->flags & 16)
            m->flags = (u32)((s32)m->flags & ~16);
        if (f32_state < respawn_settle_time / (f32)2) {
            scale = (((f32)2 * f32_state) * f32_state) / respawn_settle_time;
            interpolate(m->init_pos, waypoint, 3, (f32)0.0, respawn_settle_time / (f32)2, scale, pos);
            interpolate(m->quat_start, m->quat_end, 4, (f32)0.0, respawn_settle_time / (f32)2, scale, quat);
            make_uvs_from_quat(quat, uvs);
            scale = (f32)1 - ((f32)2 * scale) / respawn_settle_time;
            if (slots[nat_idx(node, 14)].kind_7 == 6) {
                for (i = 0; i < 3; i++) {
                    *rwv[i] = *rwv[i] * scale;
                    if (fabsf(*rwv[i]) < 0.01f)
                        *rwv[i] = (f32)0;
                }
            }
            mat3_copy(&uvs[0][0], &m->UV_00_2EC);
            if (cheats_801427A1.super_speed)
                car_orientation_renormalize(m);
        } else {
            interpolate(waypoint, respawn_pos, 3, respawn_settle_time / (f32)2, respawn_settle_time, f32_state, pos);
        }
        m->RWR[0] = pos[0];
        m->RWR[1] = pos[1];
        m->RWR[2] = pos[2];
    }
}

PPRet pp_thunk_update_resurrecting_car(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    update_resurrecting_car((Car *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_update_resurrecting_car = { "update_resurrecting_car", 0x800D000Cu, "i", 'v', 32, pp_thunk_update_resurrecting_car, 'g' };
