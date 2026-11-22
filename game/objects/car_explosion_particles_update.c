/*
 * car_explosion_particles_update — effect-node callback of the car explosion.
 *
 * Installed by car_explosion_spawn. Nothing happens while walk_disable is non-zero. The explosion lifetime of the car's particle pool
 * counts down by the frame time (tick_dt); when it reaches 0, or the car's respawn state is non-negative, the four particle scene
 * nodes are freed. When the car's enabled byte is clear it also frees the glow node (with unk_80156994 set or track_index >= 6),
 * frees the particles and the effect node. While running it copies the car position into the pool and animates the particles with the
 * shared random generator (seed) and the matrix rotations mat3_rotate_x and mat3_rotate_y.
 *
 * Native: the pool is car_particle_pools[car] (the node's state is the car index), its four particles the CarParticle records of
 * car_particles_<car> and their scene-node handles the pool's handle_0..3 (handle_4 is the glow node); the colour words are the scene
 * nodes' v3C. The particle matrices are rotated by the registry calls (they take the matrix's address) and the nodes freed by
 * scene_node_free (the node index) and effect_node_free (the node's address).
 *
 * ROM: 0x80090FEC (2184 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b5.h"
void effect_node_free(EffectNode *node, s32 unlink);
void mat3_rotate_x(f32 angle, f32 (*uv)[3]);
void mat3_rotate_y(f32 angle, f32 (*uv)[3]);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);

#undef car_explosion_particles_update /* rom_calls.h: the registry call macro of this function */

void car_explosion_particles_update(EffectNode *obj, s16 mode);

/* free the scene node of each of the four particles */
static void particles_free(CarParticlePool *pool)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        s32 *handle = car_particle_handle(pool, i);

        if (*handle != -1)
            scene_node_free((s16)*handle, 0, 0);
        *handle = -1;
    }
}

void car_explosion_particles_update(EffectNode *obj, s16 mode)
{
    s32 car;
    s32 i;
    CarParticlePool *pool;
    CarParticle *particles;

    if (walk_disable != 0)
        return;
    car = (s32)nat_idx(obj->state, 6);
    pool = &car_particle_pools[car];
    particles = car_particles_of(car);
    pool->life = pool->life - tick_dt;
    if (pool->life <= 0.0f || cars[car].respawn >= 0)
        particles_free(pool);
    if (cars[car].enabled == 0) {
        if (unk_80156994 != 0 || track_index >= 6) {
            if (pool->handle_4 != -1)
                scene_node_free((s16)pool->handle_4, 0, 0);
            pool->handle_4 = -1;
        }
        particles_free(pool);
        effect_node_free(obj, 1);
        return;
    }
    if (mode == 0) {
        effect_node_free(obj, 1);
        return;
    }
    pool->pos[0] = game_car[car].pos[0];
    pool->pos[1] = game_car[car].pos[1];
    pool->pos[2] = game_car[car].pos[2];
    pool->timer = pool->timer - tick_dt;
    if (pool->timer <= 0.0f) {
        if (pool->phase == 0) {
            pool->alpha = (u8)(pool->alpha - 31);
        } else if (pool->phase == 1) {
            pool->alpha = (u8)(pool->alpha + 31);
        } else if (pool->phase >= 2) {
            seed.unk_0_0 = (s32)((u32)seed.unk_0_0 * 1103515245u + 12345u);
            pool->phase = (u8)(pp_f2i_s32(((f32)((seed.unk_0_0 >> 16) & 32767) * 3.0f) / 32768.0f) * -1);
            pool->alpha = 95;
        }
        pool->phase = (u8)(pool->phase + 1);
        if (num_humans < 4 && (unk_80156994 != 0 || track_index >= 6)) {
            ModelRec *glow = &models[nat_idx((s16)pool->handle_4, 600)];

            glow->v3C = 0xFFFFFF00u | pool->alpha;               /* white with the pool's alpha */
            glow = &models[nat_idx(pool->handle_4, 600)];
            if (glow->scaleA < 1.0f)
                glow->scaleA = glow->scaleA + 0.05f;
        }
        for (i = 0; i < 4; i++) {
            CarParticle *p = &particles[i];
            s32 handle = *car_particle_handle(pool, i);
            f32 dx = 0.0f;
            f32 dz = 0.0f;

            if (handle == -1)
                continue;
            p->mat[0] = p->mat[4] = p->mat[8] = p->scale;
            p->mat[1] = p->mat[2] = 0.0f;
            p->mat[3] = p->mat[5] = 0.0f;
            p->mat[6] = p->mat[7] = 0.0f;
            switch (i) {
            case 0:
                dx = dz = 0.0f;
                break;
            case 1:
                dz = dx = p->height * 0.5f;
                break;
            case 2:
                dz = dx = p->height * -0.5f;
                break;
            case 3:
                dx = p->height * -0.5f;
                dz = p->height * 0.5f;
                break;
            }
            p->pos[0] = game_car[car].pos[0] + dx;
            p->pos[2] = game_car[car].pos[2] + dz;
            p->pos[1] = (game_car[car].pos[1] + p->height) - 3.0f;
            p->height = p->height + 0.2f;
            mat3_rotate_x(p->pitch, (f32 (*)[3])p->mat);
            mat3_rotate_y(p->yaw, (f32 (*)[3])p->mat);
            p->scale = p->scale + p->dscale;
            p->dscale = p->dscale - 0.002f;
            p->yaw = p->yaw + p->dyaw;
            p->pitch = p->pitch + p->dpitch;
            if (pool->life < 0.2f) {
                u8 alpha = p->alpha;                              /* the colour is built before the alpha steps down */

                if (p->fade < p->alpha)
                    p->alpha = (u8)(p->alpha - p->fade);
                models[nat_idx((s16)handle, 600)].v3C = 0xF4CD1400u | alpha;
            }
        }
        pool->timer = 0.0333333f;
    }
}

PPRet pp_thunk_car_explosion_particles_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    car_explosion_particles_update((EffectNode *)nat_ptr(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_explosion_particles_update = { "car_explosion_particles_update", 0x80090FECu, "ii", 'v', 32, pp_thunk_car_explosion_particles_update, 'g' };
