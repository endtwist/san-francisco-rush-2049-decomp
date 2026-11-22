/*
 * car_effect_entities_update — updates the puffs of the HUD list each frame.
 *
 * Walks the puff list from 0x8013F1F0. For puffs with flag 0x10 it takes the car's speed (s16 +0xF8 >> 2, absolute) and, according to the owning player's view
 * byte (+0x35D), hides or shows the puff's scene node for the player views and scales it by speed; other puffs are handled by type. Uses the frame time 0x8002EB94.
 *
 * ROM: 0x800CADA4 (2420 bytes)
 * Native: a puff is an EffectEntity of the pool at 0x8013F1E0 (entity_pool, 100 records from 0x8013C378: spec); the cars are cars[] / game_car[]; the
 * resource records of the scene nodes are models[]. The wheel codes the dust puffs follow are the four halfwords cars[].sviscode[]; the wheel
 * positions are the twelve consecutive floats from game_car[].dr_tirepos_0_dr_tirepos (the same idiom as skid_quad_init). vec3_normalize and LookInDir
 * are still registry calls on addresses: the direction and the matrix go through the frame slots of the unconverted port (88-byte frame, direction at
 * offset 12, matrix at 52; audio/nat_frame.h), which disappear when they take the locals.
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "rom_calls.h"

#undef scene_node_free /* the converted functions are called directly */
#undef scene_node_hide
#undef scene_node_show
#undef vec3_normalize
#undef LookInDir
#undef mat3_copy

void scene_node_free(s16 index, s32 free_children, s32 free_siblings);   /* render/scene_node_free.c */
void scene_node_hide(s32 node, s32 mode, u32 views);                     /* render/scene_node_hide.c */
void scene_node_show(s32 node, s32 mode, u32 views);                     /* render/scene_node_show.c */
f32 pp_vec3_normalize(f32 *v);                                           /* math/vec3_normalize.c */
void LookInDir(const f32 *dir, f32 (*m)[3]);                             /* math/LookInDir.c */
void mat3_copy(const f32 *src, f32 *dst);                                /* math/mat3_copy.c */

/* the pool header as pp_pool_node_remove (memory/pool_node_remove.c) takes it */
typedef struct PoolNode PoolNode;
struct PoolNode { PoolNode *prev; PoolNode *next; };
typedef struct Pool { u8 doubly; PoolNode *active; PoolNode *free; } Pool;
void pp_pool_node_remove(Pool *pool, PoolNode *node);

#define WHEEL_POS_AT(k, m) (offsetof(CarData, m) == offsetof(CarData, dr_tirepos_0_dr_tirepos) + 4 * (k))
_Static_assert(WHEEL_POS_AT(3, dr_tirepos_1_x) && WHEEL_POS_AT(4, dr_tirepos_1_y) && WHEEL_POS_AT(5, dr_tirepos_1_z) &&
               WHEEL_POS_AT(6, dr_tirepos_2_x_8C) && WHEEL_POS_AT(7, dr_tirepos_2_y_90) && WHEEL_POS_AT(8, dr_tirepos_2_z_94) &&
               WHEEL_POS_AT(9, dr_tirepos_3_x) && WHEEL_POS_AT(10, dr_tirepos_3_y) && WHEEL_POS_AT(11, dr_tirepos_3_z),
               "the wheel positions are not twelve consecutive floats");
_Static_assert(offsetof(Car, sviscode_3) == offsetof(Car, sviscode) + 6, "the wheel codes are not four consecutive u16");

static s32 pp_rand(void);
static f32 pp_rand_float_max(f32 max);
static void pp_resource_set_frame(s16 index, u16 frame);
static s32 puff_handle(const EffectEntity *puff);
static void puff_remove(EffectEntity *puff);
void pp_car_effect_entities_update(void);

static s32 pp_rand(void)
{
    seed.unk_0_0 = (s32)((u32)seed.unk_0_0 * 1103515245u + 12345u);
    return (seed.unk_0_0 >> 16) & 32767;
}

static f32 pp_rand_float_max(f32 max)
{
    f32 rannum;

    rannum = ((f32)(pp_rand() & 32767) * max) / 32768.0f;
    return rannum;
}

static void pp_resource_set_frame(s16 index, u16 frame)
{
    NAT_AT(models, index).id = frame;
}

/* the scene-node handle word of a puff: `handle_hi` is its high half and `index` the low half */
static s32 puff_handle(const EffectEntity *puff)
{
    return (s32)(((u32)(u16)puff->handle_hi << 16) | (u16)puff->index);
}

/* frees the puff's scene node and returns it to the pool */
static void puff_remove(EffectEntity *puff)
{
    Pool pool = { entity_pool.doubly, (PoolNode *)entity_pool.active, (PoolNode *)entity_pool.free };

    scene_node_free(puff->index, 0, 0);
    pp_pool_node_remove(&pool, (PoolNode *)puff);
    entity_pool.active = (EffectEntity *)pool.active;
    entity_pool.free = (EffectEntity *)pool.free;
}

void pp_car_effect_entities_update(void)
{
    EffectEntity *puff;
    EffectEntity *next;
    s16 car;
    s16 type;
    s16 speed;
    s16 aspeed;
    f32 scale;
    s32 i;
    s32 j;
    const CarData *player;

    for (puff = entity_pool.active; puff != NULL; puff = next) {
        next = puff->next;
        car = puff->car;
        type = (s16)((puff->flags >> 17) & 15);
        if (puff->flags & 16) {
            f32 dir[3];
            f32 mat[3][3];
            u32 *flags;

            player = &NAT_AT(game_car, car);
            /* the speed is the halfword at +0xF8: the upper half of the word the model holds as mph_F8 */
            speed = (s16)((s16)((u32)player->mph_F8 >> 16) >> 2);
            aspeed = pp_f2i_s16(fabsf((f32)speed));
            if (player->render_state < 2)
                scene_node_hide(puff_handle(puff), 1, 1 << (player->slot_35C & 31));
            else
                scene_node_show(puff_handle(puff), 0, 1 << (player->slot_35C & 31));
            flags = &NAT_AT(carflags, car).flags;
            if ((&NAT_AT(cars, car).sviscode[0])[nat_idx(type, 4)] != 2 || aspeed < 10) {
                switch ((s32)type) {
                case 0:
                    *flags = *flags & (u32)~256;
                    break;
                case 1:
                    *flags = *flags & (u32)~512;
                    break;
                case 2:
                    *flags = *flags & (u32)~1024;
                    break;
                case 3:
                    *flags = *flags & (u32)~2048;
                    break;
                }
                puff_remove(puff);
                continue;
            }
            dir[0] = player->dir_14[0];
            dir[1] = player->dir_14[1];
            dir[2] = player->dir_14[2];
            pp_vec3_normalize(dir);
            LookInDir(dir, mat);
            mat3_copy(&mat[0][0], puff->matrix);
            if (aspeed < 90) {
                if (speed < 0)
                    scale = ((f32)(s32)aspeed / 7.0e1f) * 0.75f + 0.25f;
                else
                    scale = ((f32)(s32)aspeed / 9.0e1f) * 0.85f + 0.15f;
                for (i = 0; i < 3; i++) {
                    for (j = 0; j < 3; j++)
                        puff->matrix[i * 3 + j] = puff->matrix[i * 3 + j] * scale;
                }
            }
            {
                const f32 *wheel = player->dr_tirepos_0_dr_tirepos;
                const f32 *w = wheel + nat_idx(type, 4) * 3;

                puff->position[0] = w[0];
                puff->position[1] = w[1];
                puff->position[2] = w[2];
            }
            puff->position[0] = puff->position[0] + puff->velocity[0];
            puff->position[1] = puff->position[1] + puff->velocity[1];
            puff->position[2] = puff->position[2] + puff->velocity[2];
            puff->position[1] = puff->position[1] + 1.25f;
            puff->timer = puff->timer - tick_dt;
            if (puff->timer <= 0.0f) {
                pp_resource_set_frame(puff->index, NAT_AT(texframes, 196 + 9 + nat_idx(puff->frame, 9)).tex_id_0);
                puff->frame = (s16)(puff->frame + 1);
                if (puff->frame >= 8)
                    puff->frame = 0;
                puff->timer = 0.0333333f;
            }
        } else if (type == 5) {
            f32 at[3];
            ModelRec *node;

            if (!NAT_AT(cars, car).enabled) {
                puff_remove(puff);
                continue;
            }
            node = &NAT_AT(models, puff_handle(puff));
            if (puff->frame == -1) {
                if (node->scaleA < puff->life)
                    node->scaleA = node->scaleA + 0.04f;
                else
                    puff->frame = 0;
            } else {
                if (puff->frame < 8)
                    node->scaleA = node->scaleA - 0.03f;
                else
                    node->scaleA = node->scaleA + 0.03f;
                if (puff->frame >= 14)
                    puff->frame = 0;
                else
                    puff->frame = (s16)(puff->frame + 1);
            }
            player = &NAT_AT(game_car, car);
            at[0] = player->pos[0];
            at[1] = player->pos[1];
            at[2] = player->pos[2];
            at[0] = at[0] + player->matrix[0 * 3 + 0] * puff->velocity[0];
            at[1] = at[1] + player->matrix[0 * 3 + 1] * puff->velocity[0];
            at[2] = at[2] + player->matrix[0 * 3 + 2] * puff->velocity[0];
            at[0] = at[0] + player->matrix[2 * 3 + 0] * puff->velocity[2];
            at[1] = at[1] + player->matrix[2 * 3 + 1] * puff->velocity[2];
            at[2] = at[2] + player->matrix[2 * 3 + 2] * puff->velocity[2];
            at[0] = at[0] + player->matrix[1 * 3 + 0] * NAT_AT(arr_8011744C, cars[car].car_type);
            at[1] = at[1] + player->matrix[1 * 3 + 1] * arr_8011744C[cars[car].car_type];
            at[2] = at[2] + player->matrix[1 * 3 + 2] * arr_8011744C[cars[car].car_type];
            puff->position[0] = at[0];
            puff->position[1] = at[1];
            puff->position[2] = at[2];
        } else {
            ModelRec *node;

            puff->life = puff->life - tick_dt;
            if (puff->life <= 0.0f) {
                puff_remove(puff);
                continue;
            }
            node = &NAT_AT(models, puff_handle(puff));
            if (puff->life < 1.0f) {
                if (node->alpha >= 9)
                    node->alpha = (u8)(node->alpha - 9);
            }
            if (type == 4) {
                puff->position[0] = puff->position[0] + (pp_rand_float_max(0.3f) - 0.15f);
                puff->position[1] = puff->position[1] + pp_rand_float_max(0.25f);
                puff->position[2] = puff->position[2] + (pp_rand_float_max(0.15f) - 0.075f);
                node->scaleA = node->scaleA + 0.05f;
            }
            puff->timer = puff->timer - tick_dt;
            if (puff->timer <= 0.0f) {
                if (unk_80156994 || track_index >= 6) {
                    pp_resource_set_frame(puff->index, NAT_AT(texframes, 196 + nat_idx(puff->frame, 9)).tex_id_0);
                    if (puff->flags & 1) {
                        puff->frame = (s16)(puff->frame + 1);
                        if (puff->frame >= 8)
                            puff->frame = 0;
                    } else {
                        puff->frame = (s16)(puff->frame - 1);
                        if (puff->frame < 0)
                            puff->frame = 7;
                    }
                }
                puff->timer = 0.0333333f;
            }
            if (type >= 6)
                node->scaleA = node->scaleA + 0.03f;
            else
                node->scaleA = node->scaleA + 0.05f;
            puff->position[0] = puff->position[0] + puff->velocity[0] * tick_dt;
            puff->position[1] = puff->position[1] + puff->velocity[1] * tick_dt;
            puff->position[2] = puff->position[2] + puff->velocity[2] * tick_dt;
        }
    }
}

PPRet pp_thunk_car_effect_entities_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_effect_entities_update();
    return r;
}
const PPPortInfo pp_info_car_effect_entities_update = { "car_effect_entities_update", 0x800CADA4u, "", 'v', 32, pp_thunk_car_effect_entities_update, 'g' };
