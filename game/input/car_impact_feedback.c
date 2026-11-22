/*
 * car_impact_feedback — starts and stops a car's impact and scrape sounds from its body forces.
 *
 * m is the car's audio model. For a crashed car it only resets the player's impact state (impact_state_reset). Otherwise it
 * records the four corner forces and the centre force of the model into the player's impact table (0x80140808 + 120 * player,
 * via impact_point_record), takes the strongest flagged force and scales it (0x80124328, clamped to about 150..235), ages out
 * the stored points, and starts sound commands (snd_start_cmd) for the hit, with a random pitch in 48..61. While the car is
 * faster than 20 and a corner has body force, a looping scrape sound is started and later freed (snd_free) after a delay;
 * a change of collision kind (1 to 4) plays one of three further sounds.
 *
 * ROM: 0x800DEF68 (2976 bytes)
 * dc-direct: 0x800DED78=physics/impact_point_record.c, 0x800D5BB0=physics/impact_state_reset.c
 *
 * Native: the player's impact and scrape state is the model's own tables, indexed by player: impact_points (five points a player),
 * impact_scrape_state, impact_snd_handle, impact_state_80140B10 (the scrape timer), impact_hit_time and impact_kind_time; the car's body
 * forces are members of the car. impact_point_record, pp_impact_state_reset, pp_snd_start_cmd and pp_snd_free are direct calls of the
 * converted functions. The random pitch advances the shared seed once per sound, as the original does.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef car_impact_feedback   /* rom_calls.h names every ROM function as a call macro; this file defines it, and calls impact_point_record directly */
#undef impact_point_record

u32 pp_snd_start_cmd(u32 index, u32 other, u32 value, u8 mode, f32 x, f32 y, f32 z);
void pp_snd_free(s32 h);
void pp_impact_state_reset(s16 slot);
void impact_point_record(s32 player, s16 index, const f32 *vec, f32 threshold);

void car_impact_feedback(Car *m);

/* a sound command of the car's player */
static s32 snd_start(s32 id, s32 player, u32 a, u32 b, f32 volume, f32 pan, f32 pitch)
{
    return (s32)pp_snd_start_cmd((u32)id, (u32)player, a, (u8)b, volume, pan, pitch);
}

/* a random pitch in 48..61: the shared generator steps once (state * 1103515245 + 12345), bits 16..30 pick the pitch */
static s32 rand_pitch(void)
{
    s32 r;
    seed.unk_0_0 = (s32)((u32)seed.unk_0_0 * 1103515245u + 12345u);
    r = (seed.unk_0_0 >> 16) & 32767;
    return pp_f2i_s32(((f32)r * 13.0f) / 32768.0f + 48.0f);
}

/* body force corner k of the car (a vector of three floats; the first member is what the callee is given the address of) */
static const f32 *body_force(const Car *m, s32 k)
{
    switch (k) {
    case 0: return &m->BODYFORCE_0_x;
    case 1: return &m->BODYFORCE_1_x_D0;
    case 2: return &m->BODYFORCE_2_x;
    default: return &m->BODYFORCE_3_x_E8;
    }
}

static f32 absf(f32 v)
{
    return v < 0.0f ? -v : v;
}

/* car_impact_feedback @ 0x800DEF68 */
void car_impact_feedback(Car *m)
{
    s32 player = m->slot_7C6;
    ImpactPoint *pt = &NAT_AT(impact_points, player * 5);
    s16 *scrape_state = &NAT_AT(impact_scrape_state, player);
    s32 *snd_handle = &NAT_AT(impact_snd_handle, player);
    f32 *scrape_time = &NAT_AT(impact_state_80140B10, player).scrape_time;
    f32 *hit_time = &NAT_AT(impact_hit_time, player);
    f32 *kind_time = &NAT_AT(impact_kind_time, player);
    f32 scale = unk_80124324;
    f32 pan_scale;
    f32 strongest = 0.0f;
    f32 volume;
    f32 clamped;
    f32 forced;
    s16 dir = 0;                /* bit mask of the corners that took the hit, then the scrape direction */
    s32 k;
    if (m->enabled != 0) {
        pp_impact_state_reset((s16)player);
        return;
    }
    for (k = 0; k < 4; k++) {
        impact_point_record(player, k, body_force(m, k), scale);
    }
    impact_point_record(player, 4, &m->lastforce_x, scale);
    if (*hit_time != 0.0f && (timer_sec - *hit_time > 1.0f || timer_sec < *hit_time)) {
        *hit_time = 0.0f;
    }
    for (k = 0; k < 4; k++) {
        if (pt[NAT_IDX(k, 4)].flag != 0 && strongest < pt[k].force) {
            strongest = pt[k].force;
        }
    }
    clamped = 150.0f;
    forced = strongest * k_impact.hit_force_scale;
    if (forced < 150.0f) {
    } else if (forced > 235.0f) {
        clamped = 235.0f;
    } else {
        clamped = forced;
    }
    pan_scale = unk_8012432C;
    volume = (clamped * 0.00390625f) * pan_scale;
    for (k = 0; k < 4; k++) {
        if (pt[NAT_IDX(k, 4)].flag != 0) {
            if (strongest * 0.5f < pt[k].force) {
                dir = (s16)(dir | (1 << k));
            }
            pt[k].force = 0.0f;
            pt[k].flag = 0;
        }
    }
    if (dir != 0) {
        s32 pitch = rand_pitch();
        snd_start(pitch, m->slot_7C6, 1u, 1u, volume, (f32)arr_8011F020[NAT_IDX(dir, 16)], (f32)arr_8011F040[NAT_IDX(dir, 16)]);
        if (*hit_time == 0.0f) {
            *hit_time = timer_sec;
        } else {
            *hit_time = 0.0f;
        }
    } else {
        if (pt[4].flag != 0) {
            f32 biggest = 0.0f;
            f32 half;
            for (k = 0; k < 3; k++) {
                if (biggest < absf(pt[4].vector[k])) {
                    biggest = absf(pt[4].vector[k]);
                }
            }
            clamped = 180.0f;
            forced = biggest * k_impact.scrape_force_scale;
            if (forced < 180.0f) {
            } else if (forced > 235.0f) {
                clamped = 235.0f;
            } else {
                clamped = forced;
            }
            volume = clamped * 0.00390625f;
            half = biggest * 0.5f;
            if (half < absf(pt[4].vector[0])) {
                dir = 2;
                if (pt[4].vector[0] < 0.0f) {
                    dir = 1;
                }
            }
            if (half < absf(pt[4].vector[1])) {
                if (pt[4].vector[1] < 0.0f) {
                    dir = (s16)(dir | 4);
                } else {
                    dir = (s16)(dir | 8);
                }
            }
            if (half < absf(pt[4].vector[2])) {
                dir = (s16)(dir | 1);
            }
            pt[4].force = 0.0f;
            pt[4].flag = 0;
        }
        if (dir != 0) {
            s32 pitch = rand_pitch();
            snd_start(pitch, m->slot_7C6, 1u, 1u, volume, (f32)arr_8011F020[NAT_IDX(dir, 16)], (f32)arr_8011F040[NAT_IDX(dir, 16)]);
        }
    }
    if (dir == 0 && m->magvel_3F0 > 20.0f) {
        s16 touching = 0;       /* bit 0: a front corner has body force, bit 1: a rear corner */
        s16 begin = 0;
        if (m->BODYFORCE_0_x != 0.0f || m->BODYFORCE_2_x != 0.0f) {
            touching = 1;
        }
        if (m->BODYFORCE_1_x_D0 != 0.0f || m->BODYFORCE_3_x_E8 != 0.0f) {
            touching = (s16)(touching | 2);
        }
        switch ((s32)*scrape_state) {
        case 0:
            *scrape_time = timer_sec;
            *scrape_state = touching;
            begin = touching;
            break;
        case 1:
        case 2:
        case 3:
            if (touching == 0) {
                pp_snd_free(*snd_handle);
                *snd_handle = -1;
                *scrape_state = 0;
                *scrape_time = 0.0f;
            } else if (k_impact.scrape_free_delay < timer_sec - *scrape_time || timer_sec < *scrape_time) {
                *scrape_state = (s16)(*scrape_state + 3);
                begin = *scrape_state;
            }
            break;
        case 4:
        case 5:
        case 6:
            if (touching == 0) {
                pp_snd_free(*snd_handle);
                *snd_handle = -1;
                *scrape_state = 0;
                *scrape_time = 0.0f;
            }
            break;
        }
        switch ((s32)begin) {
        case 1:
            snd_start(rand_pitch(), m->slot_7C6, 1u, 1u, pan_scale, 1.0f, 0.0f);
            break;
        case 2:
            snd_start(rand_pitch(), m->slot_7C6, 1u, 1u, pan_scale, -1.0f, 0.0f);
            break;
        case 3:
            snd_start(rand_pitch(), m->slot_7C6, 1u, 1u, pan_scale, 0.0f, 0.0f);
            break;
        case 4:
            *snd_handle = snd_start(19, m->slot_7C6, 1u, 2u, pan_scale, 1.0f, 0.0f);
            break;
        case 5:
            *snd_handle = snd_start(19, m->slot_7C6, 1u, 2u, pan_scale, -1.0f, 0.0f);
            break;
        case 6:
            *snd_handle = snd_start(19, m->slot_7C6, 1u, 2u, pan_scale, 0.0f, 0.0f);
            break;
        }
    } else {
        pp_snd_free(*snd_handle);
        *snd_handle = -1;
        *scrape_state = 0;
        *scrape_time = 0.0f;
    }
    if (*kind_time != 0.0f && (k_impact.collision_sound_delay < timer_sec - *kind_time || timer_sec < *kind_time)) {
        *kind_time = 0.0f;
    }
    {
        s8 kind = m->thumpflag_642_;
        if (kind < m->last_collision_kind) {
            m->last_collision_kind = kind;
        }
        if (kind != m->last_collision_kind) {
            m->last_collision_kind = kind;
            if (*kind_time == 0.0f) {
                *kind_time = timer_sec;
                if (!(gstate & 2097152u)) {
                    s16 mask = m->collision_mask;
                    switch ((s32)m->last_collision_kind) {
                    case 1:
                        snd_start(9, m->slot_7C6, 1u, 2u, 1.0f, (f32)arr_8011F020[NAT_IDX(mask, 16)], (f32)arr_8011F040[NAT_IDX(mask, 16)]);
                        return;
                    case 2:
                        snd_start(5, m->slot_7C6, 1u, 2u, 1.0f, (f32)arr_8011F020[NAT_IDX(mask, 16)], (f32)arr_8011F040[NAT_IDX(mask, 16)]);
                        return;
                    case 3:
                        snd_start(3, m->slot_7C6, 1u, 2u, 1.0f, (f32)arr_8011F020[NAT_IDX(mask, 16)], (f32)arr_8011F040[NAT_IDX(mask, 16)]);
                        break;
                    }
                }
            }
        }
    }
}

PPRet pp_thunk_car_impact_feedback(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_impact_feedback((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_impact_feedback = { "car_impact_feedback", 0x800DEF68u, "i", 'v', 32, pp_thunk_car_impact_feedback, 'g' };
