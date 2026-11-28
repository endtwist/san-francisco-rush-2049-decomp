/*
 * explosion_ring_update — effect-node callback that animates a per-car expanding effect.
 *
 * Does nothing while walk_disable is non-zero. The effect is freed when the update flag is 0 or when the car's enabled byte is clear (the scene node
 * of the effect record goes with it). Otherwise the effect record (car_effect_recs[car]) follows the car position; its delay counts down by the frame
 * time and, each time it expires, the scale grows by 1.5, the phase advances and the delay resets to 1/30. From phase 7 the colour is white with the
 * stored alpha, which drops by 24 per step while it is at least 25; at phase 16 the scene node and the effect node are freed.
 *
 * Native: the node is the EffectNode (its state is the car index), the record a CarEffectRec; the colour word is the scene node's v3C.
 *
 * ROM: 0x80090B68 (820 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
void effect_node_free(EffectNode *node, s32 unlink);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);


void explosion_ring_update(EffectNode *node, s16 update);

void explosion_ring_update(EffectNode *node, s16 update)
{
    s32 car;
    CarEffectRec *rec;

    if (walk_disable)
        return;
    car = (s32)(node->state);
    rec = &ARRAY_AT(car_effect_recs, car);
    if (!ARRAY_AT(cars, car).enabled) {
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
    rec->position[0] = ARRAY_AT(game_car, car).pos[0];
    rec->position[1] = ARRAY_AT(game_car, car).pos[1];
    rec->position[2] = ARRAY_AT(game_car, car).pos[2];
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
            ARRAY_AT(models, (s16)rec->handle).v3C = 0xFFFFFF00u | rec->alpha;
            if (rec->alpha >= 25)
                rec->alpha = (u8)(rec->alpha - 24);
        }
        rec->phase = (u8)(rec->phase + 1);
        rec->delay = 0.0333333f;
    }
}
