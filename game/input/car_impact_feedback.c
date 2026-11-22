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
 *
 * Native: the player's impact and scrape state is one typed ImpactPlayer (impact_rows.h) that the caller hands in; the car's
 * body forces are members of the car. impact_point_record and impact_state_reset are still ROM-address calls that read and
 * write the tables in the native state, so the shims below flush the shape to the state before every callee and read it back
 * after (nat_alias_*; the converted callees take the shape and the shims go). The random pitch advances the shared seed once per
 * sound, as the original does.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"
#include "input/impact_rows.h"
#include "rom_calls.h"
u32 pp_snd_start_cmd(u32 index, u32 other, u32 value, u8 mode, f32 x, f32 y, f32 z);
void pp_snd_free(s32 h);

#undef car_impact_feedback   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void car_impact_feedback(Car *m, ImpactPlayer *s);

/* The state shape of the player being handled, and where its scrape halfword lives in the native state (set by the thunk). */
static ImpactPlayer *sync_shape;
static u32 sync_scrape_n64;

static void sync_out(void)
{
    u32 w, sh;
    nat_alias_flush();
    sh = (sync_scrape_n64 & 2u) ? 0u : 16u;
    w = nat_peek_u32(sync_scrape_n64 & ~3u);
    w = (w & ~(0xFFFFu << sh)) | ((u32)(u16)sync_shape->scrape_state << sh);
    nat_poke_u32(sync_scrape_n64 & ~3u, w);
}

static void sync_in(void)
{
    u32 w = nat_peek_u32(sync_scrape_n64 & ~3u);
    nat_alias_refresh();
    sync_shape->scrape_state = (s16)(w >> ((sync_scrape_n64 & 2u) ? 0u : 16u));
}

static void callee_impact_point_record(s32 player, s32 index, const f32 *force, f32 scale)
{
    u32 a = nat_map_n64(force);
    sync_out();
    impact_point_record(player, index, a, scale);
    sync_in();
}

static void callee_impact_state_reset(s32 player)
{
    sync_out();
    impact_state_reset(player);
    sync_in();
}

static void callee_snd_free(s32 handle)
{
    sync_out();
    pp_snd_free((u32)handle);
    sync_in();
}

static s32 callee_snd_start_cmd(s32 id, s32 player, u32 a, u32 b, f32 volume, f32 pan, f32 pitch)
{
    s32 r;
    sync_out();
    r = pp_snd_start_cmd((u32)id, player, a, b, volume, pan, pitch);
    sync_in();
    return r;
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
void car_impact_feedback(Car *m, ImpactPlayer *s)
{
    s32 player = m->slot_7C6;
    ImpactPoint *pt = s->row.point;
    f32 scale = unk_80124324;
    f32 pan_scale;
    f32 strongest = 0.0f;
    f32 volume;
    f32 clamped;
    f32 forced;
    s16 dir = 0;                /* bit mask of the corners that took the hit, then the scrape direction */
    s32 k;
    if (m->enabled != 0) {
        callee_impact_state_reset(player);
        return;
    }
    for (k = 0; k < 4; k++) {
        callee_impact_point_record(player, k, body_force(m, k), scale);
    }
    callee_impact_point_record(player, 4, &m->lastforce_x, scale);
    if (s->hit_time != 0.0f && (timer_sec - s->hit_time > 1.0f || timer_sec < s->hit_time)) {
        s->hit_time = 0.0f;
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
        callee_snd_start_cmd(pitch, m->slot_7C6, 1u, 1u, volume, (f32)arr_8011F020[NAT_IDX(dir, 16)], (f32)arr_8011F040[NAT_IDX(dir, 16)]);
        if (s->hit_time == 0.0f) {
            s->hit_time = timer_sec;
        } else {
            s->hit_time = 0.0f;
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
            callee_snd_start_cmd(pitch, m->slot_7C6, 1u, 1u, volume, (f32)arr_8011F020[NAT_IDX(dir, 16)], (f32)arr_8011F040[NAT_IDX(dir, 16)]);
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
        switch ((s32)s->scrape_state) {
        case 0:
            s->scrape_time = timer_sec;
            s->scrape_state = touching;
            begin = touching;
            break;
        case 1:
        case 2:
        case 3:
            if (touching == 0) {
                callee_snd_free(s->snd_handle);
                s->snd_handle = -1;
                s->scrape_state = 0;
                s->scrape_time = 0.0f;
            } else if (k_impact.scrape_free_delay < timer_sec - s->scrape_time || timer_sec < s->scrape_time) {
                s->scrape_state = (s16)(s->scrape_state + 3);
                begin = s->scrape_state;
            }
            break;
        case 4:
        case 5:
        case 6:
            if (touching == 0) {
                callee_snd_free(s->snd_handle);
                s->snd_handle = -1;
                s->scrape_state = 0;
                s->scrape_time = 0.0f;
            }
            break;
        }
        switch ((s32)begin) {
        case 1:
            callee_snd_start_cmd(rand_pitch(), m->slot_7C6, 1u, 1u, pan_scale, 1.0f, 0.0f);
            break;
        case 2:
            callee_snd_start_cmd(rand_pitch(), m->slot_7C6, 1u, 1u, pan_scale, -1.0f, 0.0f);
            break;
        case 3:
            callee_snd_start_cmd(rand_pitch(), m->slot_7C6, 1u, 1u, pan_scale, 0.0f, 0.0f);
            break;
        case 4:
            s->snd_handle = callee_snd_start_cmd(19, m->slot_7C6, 1u, 2u, pan_scale, 1.0f, 0.0f);
            break;
        case 5:
            s->snd_handle = callee_snd_start_cmd(19, m->slot_7C6, 1u, 2u, pan_scale, -1.0f, 0.0f);
            break;
        case 6:
            s->snd_handle = callee_snd_start_cmd(19, m->slot_7C6, 1u, 2u, pan_scale, 0.0f, 0.0f);
            break;
        }
    } else {
        callee_snd_free(s->snd_handle);
        s->snd_handle = -1;
        s->scrape_state = 0;
        s->scrape_time = 0.0f;
    }
    if (s->kind_time != 0.0f && (k_impact.collision_sound_delay < timer_sec - s->kind_time || timer_sec < s->kind_time)) {
        s->kind_time = 0.0f;
    }
    {
        s8 kind = m->thumpflag_642_;
        if (kind < m->last_collision_kind) {
            m->last_collision_kind = kind;
        }
        if (kind != m->last_collision_kind) {
            m->last_collision_kind = kind;
            if (s->kind_time == 0.0f) {
                s->kind_time = timer_sec;
                if (!(gstate & 2097152u)) {
                    s16 mask = m->collision_mask;
                    switch ((s32)m->last_collision_kind) {
                    case 1:
                        callee_snd_start_cmd(9, m->slot_7C6, 1u, 2u, 1.0f, (f32)arr_8011F020[NAT_IDX(mask, 16)], (f32)arr_8011F040[NAT_IDX(mask, 16)]);
                        return;
                    case 2:
                        callee_snd_start_cmd(5, m->slot_7C6, 1u, 2u, 1.0f, (f32)arr_8011F020[NAT_IDX(mask, 16)], (f32)arr_8011F040[NAT_IDX(mask, 16)]);
                        return;
                    case 3:
                        callee_snd_start_cmd(3, m->slot_7C6, 1u, 2u, 1.0f, (f32)arr_8011F020[NAT_IDX(mask, 16)], (f32)arr_8011F040[NAT_IDX(mask, 16)]);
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
    Car *m = (Car *)nat_ptr(a[0].v.i);
    s32 player = m->slot_7C6;
    ImpactPlayer shape;
    u32 n64_row, n64_handle, n64_scrape, n64_hit, n64_kind;
    if (player < 0 || player > 3) {
        pp_fault("car_impact_feedback: player outside the four tables", (u32)player);
    }
    n64_row = 0x80140808u + (u32)player * 120u;
    n64_scrape = 0x80140B10u + (u32)player * 4u;
    n64_handle = 0x80140AE0u + (u32)player * 4u;
    n64_hit = 0x80140BE0u + (u32)player * 4u;
    n64_kind = 0x80142518u + (u32)player * 4u;
    sync_scrape_n64 = 0x80140A08u + (u32)player * 2u;
    sync_shape = &shape;
    memset(&shape, 0, sizeof shape);
    nat_words_get(n64_row, &shape.row, 30);
    nat_words_get(n64_handle, &shape.snd_handle, 1);
    nat_words_get(n64_scrape, &shape.scrape_time, 1);
    nat_words_get(n64_hit, &shape.hit_time, 1);
    nat_words_get(n64_kind, &shape.kind_time, 1);
    shape.scrape_state = (s16)(nat_peek_u32(sync_scrape_n64 & ~3u) >> ((sync_scrape_n64 & 2u) ? 0u : 16u));
    nat_alias_add(&shape.row, 30, n64_row);
    nat_alias_add(&shape.snd_handle, 1, n64_handle);
    nat_alias_add(&shape.scrape_time, 1, n64_scrape);
    nat_alias_add(&shape.hit_time, 1, n64_hit);
    nat_alias_add(&shape.kind_time, 1, n64_kind);
    car_impact_feedback(m, &shape);
    sync_out();
    nat_alias_end();
    return r;
}
const PPPortInfo pp_info_car_impact_feedback = { "car_impact_feedback", 0x800DEF68u, "i", 'v', 32, pp_thunk_car_impact_feedback, 'g' };
