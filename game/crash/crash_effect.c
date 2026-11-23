/*
 * crash_effect_spawn — spawns the particle entities of one car effect.
 *
 * Arguments: car slot (s16), effect type, an `alt` flag and an offsets vector. Types: 5 is
 * the wreck explosion (started when the wreck timer has set rec->respawn_event = -1), 0..4 the
 * per-frame wheel and exhaust effects (with alt set they go to 0x8008E408 instead),
 * 6 and 7 the trail effects (vec = three offsets along the body axes).
 * It first returns early for a quiet car (speed below 10, or humans >= 3 for the
 * non-explosion types). The particle count depends on type and speed: 5 for the
 * explosion, 1 to 4 by speed for wheel effects (more for the trails at speed >= 150).
 * Each particle takes an entity from the effect pool, gets a model (a random
 * one of eight for the explosion), a lifetime, a velocity from the car's direction scaled
 * by type, a position (behind the wheel, or from vec for trails) and a colour word in
 * the model record table. Randomness comes from the game's LCG (seed).
 *
 * ROM: 0x8008EA10 (5544 bytes)
 * Native: slot is an index, the car's records are cars[slot] (Car) and game_car[slot] (CarData), an entity is an EffectEntity of the pool
 * (entity_pool) and its scene node a ModelRec of models[]; vec points at three floats of the caller (type 6 and 7) and is NULL for the
 * other types. The first-particle flag, the previous trail point, the direction to it and the running position are locals of the loop (the
 * unconverted port kept them in its 0x2D8-byte frame). obj_pool_alloc (on the pool header cast to PoolHdr: EntityPool has its member order), the
 * scene node functions and car_wheel_fx_spawn are direct calls: a scene node takes the entity's matrix and a texture record by pointer; the
 * direction handed to vec3_normalize is the converted function's local.
 * The per-wheel arrays of the car records are runs of scalar members, checked below.
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "native/nat_pool.h"
#include "native/loaders/nl_objs.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
#include "crash/crash.h"
#undef scene_node_hide
void scene_node_hide(s32 node, s32 mode, u32 views);
#undef scene_node_show
void scene_node_show(s32 node, s32 mode, u32 views);
s32 scene_node_create(s32 id, void *object, s16 parent, s32 flags);
void pp_car_wheel_fx_spawn(s16 idx, u32 type);
void pp_scene_node_tex_set(s16 node_index, const NlTexture *texture, s32 word);
PoolNode *pp_obj_pool_alloc(PoolHdr *pool);   /* objects/obj_pool_alloc.c */

#undef crash_effect_spawn

f32 pp_vec3_normalize(f32 *v);

_Static_assert(offsetof(EntityPool, doubly) == offsetof(PoolHdr, doubly) && offsetof(EntityPool, count) == offsetof(PoolHdr, count) &&
               offsetof(EntityPool, size) == offsetof(PoolHdr, size) && offsetof(EntityPool, mem) == offsetof(PoolHdr, mem) &&
               offsetof(EntityPool, active) == offsetof(PoolHdr, active) && offsetof(EntityPool, free) == offsetof(PoolHdr, free) &&
               sizeof(EntityPool) == sizeof(PoolHdr), "EntityPool is a PoolHdr");
_Static_assert(offsetof(EffectEntity, next) == offsetof(PoolNode, prev), "EffectEntity starts with the pool link");

#define HALFWORD_RUN(first, last, n) (offsetof(Car, last) == offsetof(Car, first) + sizeof(u16) * ((n) - 1))
_Static_assert(offsetof(Car, sviscode_3) == offsetof(Car, sviscode) + 3 * sizeof(u16) && offsetof(Car, roadboost) == offsetof(Car, sviscode) + 4 * sizeof(u16) &&
               offsetof(Car, roadboost_1) == offsetof(Car, roadboost) + sizeof(s16) && offsetof(Car, roadboost_2) == offsetof(Car, roadboost) + 2 * sizeof(s16) &&
               offsetof(Car, roadboost_3) == offsetof(Car, roadboost) + 3 * sizeof(s16), "the effect state halfwords are not eight consecutive halfwords");
_Static_assert(offsetof(Car, wheelHeight_1) == offsetof(Car, wheelHeight_vj_wheelHeight) + sizeof(f32) && offsetof(Car, wheelHeight_2) == offsetof(Car, wheelHeight_1) + sizeof(f32) &&
               offsetof(Car, wheelHeight_3) == offsetof(Car, wheelHeight_2) + sizeof(f32), "the wheel heights are not four consecutive floats");
#define WHEEL_POS_AT(k, m) (offsetof(CarData, m) == offsetof(CarData, dr_tirepos_0_dr_tirepos) + 4 * (k))
_Static_assert(WHEEL_POS_AT(3, dr_tirepos_1_x) && WHEEL_POS_AT(6, dr_tirepos_2_x) && WHEEL_POS_AT(9, dr_tirepos_3_x) && WHEEL_POS_AT(11, dr_tirepos_3_z),
               "the wheel positions are not twelve consecutive floats");

/* the game's linear congruential generator (seed), 15 bits */
static u32 rng(void)
{
    seed.state = (s32)((u32)seed.state * 1103515245u + 12345u);
    return ((u32)seed.state >> 16) & 0x7FFFu;
}

static f32 rf(u32 r) { return (f32)(s32)r; }

/* the scene-node handle word of an entity: `handle_hi` is its high half and `index` the low half */
static s32 ent_handle(const EffectEntity *ent)
{
    return (s32)(((u32)(u16)ent->handle_hi << 16) | (u16)ent->index);
}

static void ent_handle_set(EffectEntity *ent, s32 handle)
{
    ent->handle_hi = (s16)((u32)handle >> 16);
    ent->index = (s16)handle;
}

/* car-flag bit toggle of cases 0-3, 6, 7: set -> clear; clear -> set + entity flag 1 */
static void flag_toggle(s32 slot, u32 bit, EffectEntity *ent)
{
    u32 *flags = &NAT_AT(carflags, slot).flags;

    if (*flags & bit) {
        *flags = *flags & ~bit;
        return;
    }
    *flags = *flags | bit;
    ent->flags = ent->flags | 1u;
}

/* the byte of the per-slot colour-choice table (13 bytes per slot from the second row of car_param_idx) */
static s32 color_choice(s32 slot, u32 car_type)
{
    u32 k = 13u + (u32)nat_idx(slot, 6) * 13u + car_type;

    if (k >= sizeof car_param_idx.v)
        pp_fault("colour choice outside car_param_idx", k);
    return car_param_idx.v[k];
}

void crash_effect_spawn(s32 slot_w, u32 type, s32 alt, const f32 *vec)
{
    const f32 half = 0.5f;
    const f32 k32768 = 32768.0f;
    s32 slot = (s16)slot_w;
    Car *car;
    CarData *rec;
    const u16 *states;
    u32 col[6];
    s16 sub;
    s32 v;
    f32 fv;
    s32 count = 1;
    f32 spread;
    s32 first;
    f32 prev[3] = { 0.0f };
    f32 dir[3] = { 0.0f };
    s32 i;
    s32 k;

    NAT_IDX(slot, 6);
    car = &cars[slot];
    rec = &game_car[slot];
    states = &car->sviscode[0];
    sub = (s16)states[nat_idx((s32)type, 8)];
    for (k = 0; k < 6; k++)
        col[k] = crash_effect_colors[k];
    if (crash_effect_early == 0 && type < 4 && alt == 0)
        return;
    v = (s16)((s16)((u32)rec->mph_branch >> 16) >> 2);
    fv = rf((u32)v);
    fv = fv < 0.0f ? -fv : fv;
    if (sub == 8 && type < 5)
        return;
    v = (s16)(s32)fv;
    if (v < 10 && type < 4)
        return;
    first = 1;
    spread = type < 6 ? 2.25f : 0.75f;
    if (alt != 0) {
        pp_car_wheel_fx_spawn(slot, type);
        return;
    }
    if (type == 5) {
        count = 5;
    } else if (type >= 4 && type < 6) {          /* type 4 */
        u32 *flags = &NAT_AT(carflags, slot).flags;
        u32 w = *flags;

        if (w & 0x40) {
            w &= ~0x40u;
            *flags = w | 0x80u;
            return;
        }
        if (w & 0x80) {
            w &= ~0x80u;
            *flags = w;
            if (num_humans < 3)
                return;
            *flags = w | 0x80000u;
            return;
        }
        if (w & 0x80000u) {
            *flags = w & ~0x80000u;
            return;
        }
    } else {
        if (!(num_humans < 3))
            return;
        if (!(v < 115))
            count = 4;
        else if (!(v < 100))
            count = 3;
        else if (!(v < 85))
            count = 2;
        if (type >= 6) {
            u32 w = NAT_AT(carflags, slot).flags;

            if (type == 6 && !(w & 0x4000))
                count = 1;
            else if (type != 7)
                count += 5;
            else if (w & 0x8000)
                count += 5;
            else
                count = 1;
            if (!(v < 150) && count != 1)
                count += 3;
        }
    }
    for (i = 0; i != count; i++) {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 z = 0.0f;
        EffectEntity *ent;
        s32 m;

        ent = (EffectEntity *)pp_obj_pool_alloc((PoolHdr *)&entity_pool);
        if (ent == NULL)
            return;
        ent->flags = type << 17;
        ent->car = (s16)slot;
        ent->timer = crash_particle_timer_init;
        if (type == 5) {
            ent->frame = -1;
            m = scene_node_create(NAT_AT(texframes, 204).res_id, &ent->matrix[0], (u32)-1, 5u << 16 | 0x2000u);
            ent_handle_set(ent, m);
            NAT_AT(models, m).scaleB = crash_explosion_scale_b;
        } else {
            s32 vn = track_index;

            if (expansion_pak == 0 && vn >= 0 && vn < 6) {
                ent->frame = 0;
                m = scene_node_create(NAT_AT(texframes, 195).res_id, &ent->matrix[0], (u32)-1, 5u << 16 | 0x2000u);
            } else {
                f32 r = rf(rng()) * 8.0f;

                ent->frame = (s16)(s32)(r / k32768);
                m = scene_node_create(NAT_AT(texframes, 196 + (s32)ent->frame).res_id, &ent->matrix[0], (u32)-1, 5u << 16 | 0x2000u);
            }
            ent_handle_set(ent, m);
        }
        /* lifetime */
        if (type >= 6) {
            f32 r = rf(rng()) * crash_trail_life_range;

            ent->life = r / k32768 + crash_trail_life_min;
        } else if (count == 1) {
            ent->life = rf(rng()) * 1.5f / k32768 + 0.5f;
        } else if (type == 5) {
            ent->life = rf(rng()) * 2.25f / k32768 + half;
        } else {
            ent->life = rf(rng()) * 0.25f / k32768 + 0.5f;
        }
        /* velocity */
        if (type < 5) {
            f32 a;
            f32 b;
            f32 c;

            ent->velocity[0] = rec->vel[0];
            ent->velocity[1] = rec->vel[1];
            a = ent->velocity[0] * 0.125f;
            ent->velocity[2] = rec->vel[2];
            b = ent->velocity[1] * 0.125f;
            c = ent->velocity[2] * 0.125f;
            ent->velocity[0] = a;
            ent->velocity[1] = b;
            ent->velocity[2] = c;
            if (type == 4) {
                a = ent->velocity[0] * half;
                b = ent->velocity[1] * half;
                c = ent->velocity[2] * half;
                ent->velocity[0] = a;
                ent->velocity[1] = b;
                ent->velocity[2] = c;
            }
        } else if (type >= 6) {
            f32 a;
            f32 b;
            f32 c;

            ent->velocity[0] = rec->vel[0];
            ent->velocity[1] = rec->vel[1];
            a = ent->velocity[0] * half;
            ent->velocity[2] = rec->vel[2];
            b = ent->velocity[1] * half;
            c = ent->velocity[2] * half;
            ent->velocity[0] = a;
            ent->velocity[1] = b;
            ent->velocity[2] = c;
        }
        /* per type */
        switch (type) {
        case 0: flag_toggle(slot, 1, ent); break;
        case 1: flag_toggle(slot, 2, ent); break;
        case 2: flag_toggle(slot, 4, ent); break;
        case 3: flag_toggle(slot, 8, ent); break;
        case 4: {
            u32 *flags = &NAT_AT(carflags, slot).flags;
            u32 w;
            u32 r1, r2, r3, r4, r5, r6, r7;
            f32 h;

            *flags = *flags | 0x40u;
            if (num_humans == 1)
                ent->life = ent->life + half;
            w = *flags;
            if (!(w & 0x20)) {
                *flags = w | 0x20u;
                NAT_AT(crash_fx_alpha, slot) = 0xAF;
                w = *flags;
            }
            if (w & 0x10) {
                *flags = w & ~0x10u;
            } else {
                *flags = w | 0x10u;
                ent->flags = ent->flags | 1u;
            }
            x = rec->pos[0];
            y = rec->pos[1];
            z = rec->pos[2];
            r1 = rng(); r2 = rng(); r3 = rng(); r4 = rng(); r5 = rng(); r6 = rng(); r7 = rng();
            x = (rf(r1) * 5.0f / k32768 - 2.5f) * rec->matrix[0] + x;
            y = (rf(r2) * 5.0f / k32768 - 2.5f) * rec->matrix[1] + y;
            z = (rf(r3) * 5.0f / k32768 - 2.5f) * rec->matrix[2] + z;
            x = (rf(r4) * 7.0f / k32768 - 3.5f) * rec->matrix[6] + x;
            y = (rf(r5) * 7.0f / k32768 - 3.5f) * rec->matrix[7] + y;
            z = (rf(r6) * 7.0f / k32768 - 3.5f) * rec->matrix[8] + z;
            h = NAT_AT(car_effect_offset, car->car_type);
            x = h * rec->matrix[3] + x;
            y = h * rec->matrix[4] + y;
            y = y + 0.75f;
            z = h * rec->matrix[5] + z;
            NAT_AT(models, ent_handle(ent)).scaleA = rf(r7) * half / k32768 + 0.75f;
            break;
        }
        case 5: {
            u32 h;
            f32 ex;
            f32 hh;

            NAT_AT(models, ent_handle(ent)).scaleA = crash_explosion_scale_a;
            h = NAT_AT(crash_explosion_textures, i);
            pp_scene_node_tex_set((s32)ent->index, &NAT_AT(texture_tabs, (s32)h >> 10).first[h & 0x3FFu], (u32)-1);
            x = rec->pos[0];
            y = rec->pos[1];
            z = rec->pos[2];
            ent->velocity[0] = rf(rng()) * 4.0f / k32768 - 2.0f;
            ent->velocity[2] = rf(rng()) * 8.0f / k32768 - 4.0f;
            ex = ent->velocity[0];
            x = ex * rec->matrix[0] + x;
            y = ent->velocity[0] * rec->matrix[1] + y;
            z = ent->velocity[0] * rec->matrix[2] + z;
            x = ent->velocity[2] * rec->matrix[6] + x;
            y = ent->velocity[2] * rec->matrix[7] + y;
            z = ent->velocity[2] * rec->matrix[8] + z;
            hh = NAT_AT(car_effect_offset, car->car_type);
            x = hh * rec->matrix[3] + x;
            y = hh * rec->matrix[4] + y;
            z = hh * rec->matrix[5] + z;
            break;
        }
        case 6: flag_toggle(slot, 0x1000, ent); break;
        case 7: flag_toggle(slot, 0x2000, ent); break;
        default: break;
        }
        if (type < 4) {
            /* behind the wheel: -2 - i * 2.25 along the body's forward row */
            f32 f0 = -2.0f - rf((u32)i) * spread;
            u32 r1 = rng();
            u32 r2 = rng();
            u32 r3 = rng();
            u32 r4 = rng();
            f32 dz;
            const f32 *wheel = &rec->dr_tirepos_0_dr_tirepos[0] + 3 * nat_idx((s32)type, 4);

            x = rec->matrix[6] * f0;
            y = rec->matrix[7] * f0;
            z = rec->matrix[8] * f0;
            x = wheel[0] + x;
            y = wheel[1] + y;
            z = wheel[2] + z;
            x = (rf(r1) * 2.0f / k32768 - 1.0f) * rec->matrix[0] + x;
            y = (rf(r2) * 2.0f / k32768 - 1.0f) * rec->matrix[1] + y;
            dz = (rf(r3) * 2.0f / k32768 - 1.0f) * rec->matrix[2];
            y = y + (&car->wheelHeight_vj_wheelHeight)[type];
            z = dz + z;
            NAT_AT(models, ent_handle(ent)).scaleA = rf(r4) * 0.75f / k32768 + 0.25f;
        }
        if (type >= 6) {
            f32 c0 = crash_trail_offset_axis2;
            f32 c1;
            f32 r;
            f32 px;

            x = rec->pos[0];
            y = rec->pos[1];
            z = rec->pos[2];
            x = vec[1] * rec->matrix[3] + x;
            y = vec[1] * rec->matrix[4] + y;
            z = vec[1] * rec->matrix[5] + z;
            x = vec[2] * rec->matrix[6] + x;
            y = vec[2] * rec->matrix[7] + y;
            z = vec[2] * rec->matrix[8] + z;
            x = rec->matrix[6] * c0 + x;
            y = rec->matrix[7] * c0 + y;
            z = rec->matrix[8] * c0 + z;
            c1 = type == 6 ? crash_trail6_offset_axis0 : crash_trail7_offset_axis0;
            x = vec[0] * rec->matrix[0] + x;
            y = vec[0] * rec->matrix[1] + y;
            z = vec[0] * rec->matrix[2] + z;
            x = rec->matrix[0] * c1 + x;
            y = rec->matrix[1] * c1 + y;
            z = rec->matrix[2] * c1 + z;
            x = rec->matrix[3] * half + x;
            y = rec->matrix[4] * half + y;
            z = rec->matrix[5] * half + z;
            px = prev[0];
            if (first != 0) {
                u32 *flags = &NAT_AT(carflags, slot).flags;
                u32 w = *flags;
                crash_trail_points_t *tr = &NAT_AT(crash_trail_points, slot);

                if (type == 6 || type == 7) {
                    u32 bit = type == 6 ? 0x4000u : 0x8000u;
                    f32 *pt = type == 6 ? &tr->trail_a : &tr->trail_b[0];

                    if (!(w & bit)) {
                        *flags = w | bit;
                    } else {
                        prev[0] = pt[0];
                        prev[1] = pt[1];
                        prev[2] = pt[2];
                    }
                    pt[0] = x;
                    pt[1] = y;
                    pt[2] = z;
                }
            } else {
                f32 len;

                dir[0] = px - x;
                dir[1] = prev[1] - y;
                dir[2] = prev[2] - z;
                len = pp_vec3_normalize(dir);
                if (!(len == 0.0f)) {
                    f32 f2 = rf((u32)i) * (len / rf((u32)count));

                    x = dir[0] * f2 + x;
                    y = dir[1] * f2 + y;
                    z = dir[2] * f2 + z;
                }
            }
            r = rf(rng()) * crash_trail_scale_range;
            NAT_AT(models, ent_handle(ent)).scaleA = r / k32768 + crash_trail_scale_min;
        }
        first = 0;
        scene_node_show((u32)ent_handle(ent), 0, 0xF);
        {
            s32 mk = rec->view_slot;

            if (mk >= 0) {
                s32 st = rec->render_state;

                if (st == 0 || st == 1)
                    scene_node_hide((u32)ent_handle(ent), 0, 1u << (mk & 31));
            }
        }
        if (type >= 6) {
            s32 c = color_choice(slot, car->car_type);
            u32 cw = c == 0 ? col[1] : c == 1 ? col[2] : col[3];

            if (c == 0 || c == 1 || c == 2)
                NAT_AT(models, ent->index).v3C = cw;
        } else if (type == 4) {
            u8 *fa = &NAT_AT(crash_fx_alpha, slot);
            u8 b = *fa;
            ModelRec *node = &NAT_AT(models, ent_handle(ent));
            u8 nb;

            node->red = b;
            node->green = b;
            node->blue = b;
            node->alpha = 0xFF;
            nb = (u8)(b - 3);
            *fa = nb < 0x35 ? 0x35 : nb;
        } else if (type == 5) {
            NAT_AT(models, ent->index).v3C = col[0];
        } else {
            NAT_AT(models, ent->index).v3C = sub == 1 ? col[5] : col[4];
        }
        ent->position[0] = x;
        ent->position[1] = y;
        ent->position[2] = z;
    }
}

PPRet pp_thunk_crash_effect_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 vec[3];
    int has_vec = a[1].v.i >= 6 && a[3].v.i != 0;   /* only the trail types (6 and 7) read the offsets */

    if (has_vec)
        nat_ld_f32v(a[3].v.i, vec, 3);
    crash_effect_spawn((s32)a[0].v.i, a[1].v.i, (s32)a[2].v.i, has_vec ? vec : NULL);
    return r;
}
const PPPortInfo pp_info_crash_effect_spawn = { "crash_effect_spawn", 0x8008EA10u, "iiii", 'v', 32, pp_thunk_crash_effect_spawn, 'h' };
