/*
 * update_game_data — copies each in-game car's model state into its game record.
 *
 * Stops the sim thread for the duration, runs game_reckon_all and then, for each of the 6 cars that is in the game and whose record
 * state (pl_excluded) is below 2, copies time, position, velocity, acceleration and orientation from the car model (cars[i]) into the
 * record (game_car[i]). The model's euler sum vector is moved to the record and zeroed. Body roll and pitch are low-passed (0.6/0.4 and
 * 0.7/0.3) from the summed wheel forces through the body's curve (body_curves, picked by the body class of the car type) and applied
 * to a second orientation matrix, and the four tire positions are rotated by the orientation and offset by the position. For slot
 * kinds 0 and 6 it also derives the in-tunnel flag from the most common wheel sound flag, sets or clears the model's appearance bits
 * (crash, wheel contact at speed above 20, thump, collidable) and calls wheel_surface_flags_update. Finally the appearance, collidable
 * and data_valid fields are copied and the collide time and state are managed. The thread is restarted at the end.
 *
 * Native: the model is a Car and the record a CarData; the curve a BodyCurve and the tire positions the members of the car spec
 * (tire_pos_x, tire_pos_y, tire_positions). The matrix helpers, vec3_mul_mat3 (it takes the spec's tire position by address),
 * wheel_surface_flags_update and the thread calls are registry calls with the addresses of the native members.
 *
 * ROM: 0x800E847C (2100 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b5.h"
#include "rom_calls.h"
#include "native/nat_platform.h"

OSThread *boot_game_thread(void);   /* boot/boot_spine.c: the game thread */
#undef wheel_surface_flags_update   /* the converted function, called directly */
void wheel_surface_flags_update(s16 index);
#undef game_reckon_all   /* the converted function, called directly */
void game_reckon_all(f32 time);
#undef mat3_copy
#undef mat3_rotate_z
void game_reckon_all(f32 time);
void mat3_copy(const f32 *src, f32 *dst);
void mat3_rotate_x(f32 angle, f32 (*uv)[3]);
void mat3_rotate_z(f32 angle, f32 (*uv)[3]);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
void wheel_surface_flags_update(s16 index);


void update_game_data(void);

void update_game_data(void)
{
    s16 i;
    s16 j;
    s16 k;
    s16 l;
    s16 high_index;
    f32 value;
    u16 snd_flags = 0;
    f32 bound;

    osStopThread(boot_game_thread());
    game_reckon_all(race_clock);
    for (i = 0; i < 6; i++) {
        Car *m = &cars[nat_idx(i, 6)];                 /* the six cars (the table has more elements: they are not cars) */
        CarData *gc = &game_car[nat_idx(i, 6)];
        const BodyCurve *curve;
        const f32 *force;
        f32 sum[3];
        f32 *tilt;

        if (!m->in_game_7C8 || gc->pl_excluded >= 2)
            continue;
        gc->unk_0 = (u32)m->fastin_lasttime;
        gc->time_4 = m->clock;
        gc->pos[0] = m->reckonRWR[0];
        gc->pos[1] = m->reckonRWR[1];
        gc->pos[2] = m->reckonRWR[2];
        gc->vx = m->euler_sum[0];
        gc->vy = m->euler_sum[1];
        gc->vz = m->euler_sum[2];
        m->euler_sum[0] = (f32)0;
        m->euler_sum[1] = (f32)0;
        m->euler_sum[2] = (f32)0;
        mat3_copy(&m->reckon_UV_00, gc->matrix);
        mat3_copy(&m->reckon_UV_00, &gc->dr_uvs_tilt_00);
        force = &m->TIREFORCE_0_x;                  /* the four tire force vectors: twelve consecutive floats */
        sum[0] = force[0] + force[3];
        sum[1] = force[1] + force[4];
        sum[2] = force[2] + force[5];
        sum[0] = sum[0] + force[6];
        sum[1] = sum[1] + force[7];
        sum[2] = sum[2] + force[8];
        sum[0] = sum[0] + force[9];
        sum[1] = sum[1] + force[10];
        sum[2] = sum[2] + force[11];
        curve = body_force_curve[nat_idx(car_type_body_class[nat_idx(m->car_type, 16)].class, 3)].curve;
        value = sum[2] - curve->v[0];
        if (value > 0.0f) {
            bound = curve->v[2];
            value = value * (bound / curve->v[1]);
            if (bound < value)
                value = bound;
        } else {
            value = sum[2] - curve->v[3];
            if (value < 0.0f) {
                bound = curve->v[5];
                value = value * (-bound / curve->v[4]);
                if (value < bound)
                    value = bound;
            } else {
                value = 0.0f;
            }
        }
        gc->roll_E0_ = gc->roll_E0_ * 0.6f + 0.4f * value;
        tilt = &gc->dr_uvs_tilt_00;
        mat3_rotate_x(gc->roll_E0_, (f32 (*)[3])tilt);
        bound = curve->v[6];
        value = sum[0] - bound;
        if (value > 0.0f) {
            bound = curve->v[8];
            value = value * (-bound / curve->v[7]);
            if (bound < value)
                value = bound;
        } else {
            value = sum[0] + bound;
            if (value < 0.0f) {
                bound = -curve->v[8];
                value = value * (bound / curve->v[7]);
                if (value < bound)
                    value = bound;
            } else {
                value = 0.0f;
            }
        }
        gc->pitch_E4_ = gc->pitch_E4_ * 0.7f + 0.3f * value;
        mat3_rotate_z(gc->pitch_E4_, (f32 (*)[3])tilt);
        for (j = 0; j < 4; j++) {
            const CarSpec *spec = m->tires;
            f32 *tp[3];
            f32 *const dst[4][3] = {
                { &gc->TIRER_0_TIRER[0], &gc->TIRER_0_TIRER[1], &gc->TIRER_0_TIRER[2] },
                { &gc->TIRER_1_x, &gc->TIRER_1_y, &gc->TIRER_1_z },
                { &gc->TIRER_2_x, &gc->TIRER_2_y, &gc->TIRER_2_z },
                { &gc->TIRER_3_TIRER[0], &gc->TIRER_3_TIRER[1], &gc->TIRER_3_TIRER[2] },
            };

            *dst[nat_idx(j, 4)][0] = spec->tire_pos_x[j];
            *dst[j][1] = spec->tire_pos_y[j];
            *dst[j][2] = spec->tire_positions[j];
            car_tirepos(gc, j, tp);
            {
                f32 tire_pos[3], world[3];     /* the tire's position in the car (a vector in the car spec: three members) and in the world */

                tire_pos[0] = spec->tire_pos_x[j];
                tire_pos[1] = spec->tire_pos_y[j];
                tire_pos[2] = spec->tire_positions[j];
                vec3_mul_mat3(tire_pos, world, gc->matrix);
                *tp[0] = world[0] + gc->pos[0];
                *tp[1] = world[1] + gc->pos[1];
                *tp[2] = world[2] + gc->pos[2];
            }
        }
        gc->dir_14[0] = m->reckon_RWA_x;
        gc->dir_14[1] = m->reckon_RWA_y;
        gc->dir_14[2] = m->reckon_RWA_z;
        gc->dr_vel_x = m->reckon_RWV_x;
        gc->dr_vel_y = m->reckon_RWV_y;
        gc->dr_vel_z = m->reckon_RWV_z;
        if (slots[nat_idx(i, 14)].kind_7 == 0 || slots[i].kind_7 == 6) {
            u16 sf[4];
            u16 sv[4];
            s16 cnt[4];

            sf[0] = m->sound_flags_vj_sound_flags;
            sf[1] = (u16)m->sound_flags_1;
            sf[2] = (u16)m->sound_flags_2;
            sf[3] = (u16)m->sound_flags_3;
            sv[0] = m->sviscode[0];
            sv[1] = m->sviscode[1];
            sv[2] = m->sviscode[2];
            sv[3] = m->sviscode_3;
            high_index = 0;
            for (k = 0; k < 4; k++) {
                cnt[k] = 0;
                if (sv[k] != 8 || sf[k] != 0) {
                    for (l = (s16)(k + 1); l < 4; l++) {
                        if (sf[k] == sf[l])
                            cnt[k] = (s16)(cnt[k] + 1);
                    }
                }
                if (cnt[k] >= cnt[high_index]) {
                    high_index = k;
                    snd_flags = sf[k];
                }
            }
            gc->sound_flags_vj_sound_flags = sf[0];
            gc->sound_flags_1 = (s16)sf[1];
            gc->sound_flags_2 = (s16)sf[2];
            gc->sound_flags_3 = (s16)sf[3];
            gc->in_tunnel = (s8)(u8)((snd_flags & 256) >> 8);
            if (m->brake_3D4 != 0.0f)                       /* the crash flag */
                m->flags = m->flags | 4096;
            else
                m->flags = m->flags & (u32)~4096;
            if (m->magvel_3F0 > 2.0e1f && m->BODYFORCE_0_x != 0.0f)
                m->flags = m->flags | 128;
            else
                m->flags = m->flags & (u32)~128;
            if (m->magvel_3F0 > 2.0e1f && m->BODYFORCE_2_x != 0.0f)
                m->flags = m->flags | 16384;
            else
                m->flags = m->flags & (u32)~16384;
            if (m->magvel_3F0 > 2.0e1f && m->BODYFORCE_1_x_D0 != 0.0f)
                m->flags = m->flags | 256;
            else
                m->flags = m->flags & (u32)~256;
            if (m->magvel_3F0 > 2.0e1f && m->BODYFORCE_3_x_E8 != 0.0f)
                m->flags = m->flags | 8192;
            else
                m->flags = m->flags & (u32)~8192;
            if (m->thumpflag_642_ > 2)
                m->flags = m->flags | 2048;
            else if (m->thumpflag_642_ == 0)
                m->flags = m->flags & (u32)~2048;
            if (gc->collidable_309 && !m->done_b)
                m->flags = m->flags & (u32)~8;
            else if (!gc->collidable_309 && m->done_b)
                m->flags = m->flags | 8;
            wheel_surface_flags_update(i);
            gc->V_A4[0] = m->V_x_40;
            gc->V_A4[1] = m->V_y;
            gc->V_A4[2] = m->V_z_48;
            gc->mph_F8_ = m->mph_758_;
        }
        gc->flags_E8 = m->flags;
        m->flags = m->flags & (u32)~1048576;
        gc->pl_active = m->done_a;
        gc->collidable_309 = m->done_b;
        if (gc->collidable_309 == 0 && gc->collide_time_30C_ == 0.0f) {
            gc->collide_count_311_ = -1;
            gc->collide_state_310_ = -1;
            gc->collide_time_30C_ = m->clock;
        }
        if (gc->collidable_309 == 1)
            gc->collide_time_30C_ = 0.0f;
        gc->data_valid_EC_ = m->data_valid_7DD_;
    }
    osStartThread(boot_game_thread());
}

PPRet pp_thunk_update_game_data(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    update_game_data();
    return r;
}
const PPPortInfo pp_info_update_game_data = { "update_game_data", 0x800E847Cu, "", 'v', 32, pp_thunk_update_game_data, 'g' };
