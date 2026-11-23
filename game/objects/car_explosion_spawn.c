/*
 * car_explosion_spawn — creates the explosion particles of a car.
 *
 * Allocates an effect node (callback car_explosion_particles_update, state = car
 * slot) and fills the car's four particles: a scene node per particle at the car's
 * position lowered by 3, orange-yellow colour (244, 205, 20, alpha 128), with random
 * stretch, spin and a timer of 25 to 34 drawn from the linear congruential generator
 * (seed). With fewer than four players and either the debug flag or track_index >= 6 it also
 * creates a white extra (glow) particle and starts crash effect 5. The node is linked at
 * the head of the effect list (freelist).
 *
 * ROM: 0x80090308 (1128 bytes)
 * Native: the car's pool is car_particle_pools[car], its four particles the CarParticle records of car_particles_<car> and their scene
 * nodes the pool's handle_0..3 (handle_4 is the glow node, its matrix glow_mat); the colour words are the scene nodes' v3C. mat3_copy,
 * the effect node, the scene nodes and crash_effect_spawn are direct calls. The effect node's callback word is the entry word that PhysicsObjectList_Update maps back to car_explosion_particles_update.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_track_b5.h"
#include "crash/crash.h"
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);
#undef scene_node_free
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);
EffectNode * effect_node_alloc(void);

void pp_car_explosion_spawn(s16 car);
void mat3_copy(const f32 *src, f32 *dst);

#define EFFECT_CB_CAR_EXPLOSION_PARTICLES 0x80090FECu   /* ROM: entry word of car_explosion_particles_update, as PhysicsObjectList_Update's table names it */

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the ROM's 3x3 identity */

/* the game's linear congruential generator, 15 bits */
static u32 rng(void)
{
    seed.state = (s32)((u32)seed.state * 1103515245u + 12345u);
    return ((u32)seed.state >> 16) & 32767u;
}

/* car_explosion_spawn @ 0x80090308 */
void pp_car_explosion_spawn(s16 car_w)
{
    s32 car = (s32)nat_idx(car_w, 6);
    EffectNode *node = effect_node_alloc();

    if (node != NULL) {
        CarParticlePool *pool = &car_particle_pools[car];
        CarParticle *particles = car_particles_of(car);
        const CarData *vehicle = &game_car[car];
        s32 j;

        node->callback = EFFECT_CB_CAR_EXPLOSION_PARTICLES;
        node->value = race_clock;
        node->state = car_w;
        for (j = 0; j < 4; j++) {
            CarParticle *p = &particles[j];
            s32 *handle = car_particle_handle(pool, j);
            u32 r;

            if (*handle != -1)
                scene_node_free((s16)*handle, 0, 0);
            mat3_copy(identity, p->mat);
            p->pos[0] = vehicle->pos[0];
            p->pos[1] = vehicle->pos[1] - 3.0f;
            p->pos[2] = vehicle->pos[2];
            *handle = scene_node_create(NAT_AT(texframes, 158 + j).res_id, &p->mat[0], (s16)-1, 270336);
            p->scale = explosion_particle_scale;
            p->mat[8] = p->scale;
            p->mat[4] = p->mat[8];
            p->mat[0] = p->mat[4];
            r = rng();
            p->dscale = ((f32)r * explosion_growth_range) / 32768.0f + explosion_growth_min;
            p->yaw = 0.0f;
            r = rng();
            p->dyaw = explosion_spin_base - ((f32)r * explosion_extra_scale) / 32768.0f;
            p->pitch = 0.0f;
            r = rng();
            p->dpitch = explosion_spin_base - ((f32)r * explosion_extra_scale) / 32768.0f;
            p->alpha = 128;
            r = rng();
            p->fade = (u8)(pp_f2i_s32(((f32)r * 1.0e1f) / 32768.0f) + 25);
            p->height = 0.0f;
            NAT_AT(models, (s16)*handle).v3C = 0xF4CD1400u | 128u;
        }
        if (num_humans < 4 && (expansion_pak != 0 || track_index >= 6)) {
            mat3_copy(identity, pool->glow_mat);
            pool->pos[0] = vehicle->pos[0];
            pool->pos[1] = vehicle->pos[1];
            pool->pos[2] = vehicle->pos[2];
            if (pool->handle_4 != -1)
                scene_node_free((s16)pool->handle_4, 0, 0);
            pool->handle_4 = scene_node_create(NAT_AT(texframes, 162).res_id, &pool->glow_mat[0], (s16)-1, 335872);
            pool->alpha = 95;
            pool->phase = 0;
            NAT_AT(models, pool->handle_4).scaleA = explosion_extra_scale;
            NAT_AT(models, pool->handle_4).scaleB = explosion_glow_scale_b;
            NAT_AT(models, pool->handle_4).v3C = 0xFFFFFF00u | 95u;
        }
        pool->life = explosion_particles_life;
        pool->timer = explosion_glow_timer;
        node->next = freelist;
        freelist = node;
    }
    if (num_humans < 4 && (expansion_pak != 0 || track_index >= 6))
        crash_effect_spawn(car, 5, 0, NULL);
}

PPRet pp_thunk_car_explosion_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_car_explosion_spawn((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_explosion_spawn = { "car_explosion_spawn", 0x80090308u, "i", 'v', 32, pp_thunk_car_explosion_spawn, 'g' };
