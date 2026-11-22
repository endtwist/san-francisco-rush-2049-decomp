/*
 * explosion_ring_update — effect-node callback that animates a per-car expanding effect.
 *
 * Does nothing while walk_disable is non-zero. The effect is freed when the update flag is 0 or when the car's enabled byte is clear
 * (the scene node of the effect record goes with it). Otherwise the effect record (car_effect_recs[car]) follows the car position; its
 * delay counts down by the frame time and, each time it expires, the scale grows by 1.5, the phase advances and the delay resets to
 * 1/30. From phase 7 the colour is white with the stored alpha, which drops by 24 per step while it is at least 25; at phase 16 the
 * scene node and the effect node are freed.
 *
 * Native: the node is the EffectNode (its state is the car index), the record a CarEffectRec; the colour word is the scene node's
 * v3C. The scene node and the effect node are freed through the registry calls (scene_node_free takes the node index, effect_node_free
 * the node's address).
 *
 * ROM: 0x80090B68 (820 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
void effect_node_free(EffectNode *node, s32 unlink);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);

#undef explosion_ring_update /* rom_calls.h: the registry call macro of this function */

void explosion_ring_update(EffectNode *node, s16 update);

void explosion_ring_update(EffectNode *node, s16 update)
{
    s32 car;
    CarEffectRec *rec;

    if (walk_disable)
        return;
    car = (s32)nat_idx(node->state, 6);
    rec = &car_effect_recs[car];
    if (!cars[car].enabled) {
        if (rec->handle != -1) {
            scene_node_free((s16)rec->handle, 0, 0);
            rec->handle = -1;
        }
        effect_node_free(node, 1);
        return;
    }
    if (!update) {
        effect_node_free(node, 1);
        return;
    }
    rec->position[0] = game_car[car].pos[0];
    rec->position[1] = game_car[car].pos[1];
    rec->position[2] = game_car[car].pos[2];
    rec->delay = rec->delay - tick_dt;
    if (rec->delay <= 0.0f) {
        s32 phase;

        rec->mat[0] = rec->mat[0] + 1.5f;
        rec->mat[4] = rec->mat[4] + 1.5f;
        rec->mat[8] = rec->mat[8] + 1.5f;
        phase = rec->phase;
        if (phase >= 16) {
            if (rec->handle != -1) {
                scene_node_free((s16)rec->handle, 0, 0);
                rec->handle = -1;
            }
            effect_node_free(node, 1);
            return;
        }
        if (phase >= 7) {
            /* white (255, 255, 255) with the effect's alpha in the low byte: the scene node's colour word */
            models[nat_idx((s16)rec->handle, 600)].v3C = 0xFFFFFF00u | rec->alpha;
            if (rec->alpha >= 25)
                rec->alpha = (u8)(rec->alpha - 24);
        }
        rec->phase = (u8)(rec->phase + 1);
        rec->delay = 0.0333333f;
    }
}

PPRet pp_thunk_explosion_ring_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    explosion_ring_update((EffectNode *)nat_ptr(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_explosion_ring_update = { "explosion_ring_update", 0x80090B68u, "ii", 'v', 32, pp_thunk_explosion_ring_update, 'g' };
