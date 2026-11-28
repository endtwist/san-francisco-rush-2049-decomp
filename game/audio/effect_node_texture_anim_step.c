/*
 * effect_node_texture_anim_step — steps a texture-frame animation on an effect node.
 *
 * With mode 0 the node is released with effect_node_free(node, 1). Otherwise it returns while walk_disable is non-zero. The frame time
 * (tick_dt) is subtracted from the node's timer (value); when the timer runs out the frame (count) advances and the timer is reloaded with
 * 0.0625. When the frame reaches the model's frame count, the node kind's flags (object_models[model type].flags) decide: bit 0x1000 releases the
 * node, bit 0x2000 frees the scene node first and then releases it, otherwise the frame wraps to 0. Finally, if the model's base frame plus
 * the current frame differs from its current frame field, the texture id from the texframes table is written into the models record of the scene
 * node and the field is updated.
 *
 * ROM: 0x80094888 (332 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/array_bounds.h"
#include "native/level_obj.h"
#include <string.h>

void effect_node_free(EffectNode *node, s32 unlink);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);

/* The model the node drives is the level object its link names (a pool record of level_objects, read as a Target): the frame count is its
 * state (+0x5A), the base frame its texture (+0x58), the current frame its base_texture (+0x50), the scene node its node's low half (+0xE). */
void effect_node_texture_anim_step(EffectNode *obj, s16 mode)
{
    Target *m;
    s16 f;
    s16 id;
    u16 tex;
    if (mode != 0) {
        if (walk_disable != 0)
            return;
        m = target_of(obj->link);
        obj->value -= tick_dt;
        if (obj->value > 0.0f)
            return;
        obj->count = (s16)(obj->count + 1);
        obj->value = 0.0625f;
        if (obj->count >= m->state) {
            const ObjectModel *kind;
            kind = &ARRAY_AT(object_models, m->type);
            if (kind->flags & 4096) {
                effect_node_free(obj, 1);
                return;
            }
            if (kind->flags & 8192) {
                scene_node_free((s16)m->node, 0, 0);
                effect_node_free(obj, 1);
                return;
            }
            obj->count = 0;
        }
        f = (s16)(m->texture + obj->count);
        if (f != m->base_texture) {
            id = (s16)m->node;
            tex = ARRAY_AT(texframes, f).res_id;
            ARRAY_AT(models, id).id = tex;
            m->base_texture = f;
        }
        return;
    }
    effect_node_free(obj, 1);
}
