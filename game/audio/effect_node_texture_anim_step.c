/*
 * effect_node_texture_anim_step — steps a texture-frame animation on an object.
 *
 * With mode 0 the object is released with effect_node_free(obj, 1). Otherwise
 * it returns while the s32 at 0x801170FC is non-zero. The frame time
 * (0x8002EB94) is subtracted from the object's timer (+16); when the timer runs
 * out the frame (+4) advances and the timer is reloaded with 0.0625. When the
 * frame reaches the model's frame count (+90 of the model record), the object
 * kind's flags (table 0x80117530, stride 48, flags at +18) decide: bit 0x1000
 * releases the object, bit 0x2000 frees the scene node first and then releases
 * it, otherwise the frame wraps to 0. Finally, if the model's base frame plus
 * the current frame differs from its current frame field (+80), the texture id
 * from the table at 0x801427C0 is written into the entity record (0x8012E700 +
 * id * 68 + 20) and the field is updated.
 *
 * ROM: 0x80094888 (332 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include <assert.h>
#include "rom_calls.h"
#undef effect_node_free   /* rom_calls.h names the registry call below */
#define effect_node_free(a0, a1) pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(a0), pp_ai(a1))

void pp_effect_node_texture_anim_step(EffectNode *obj, s16 mode);

/* The model record an effect node drives (EffectNode.link). The record table has no struct for it, so this is the N64 layout of the
 * members the function uses (offsets 14, 16, 80, 88, 90), as the interior shapes of native/ptr_placeholders.h: whether native
 * storage has the same members is not checked, and no session reaches the function. */
typedef struct TexAnimModel {
    u8 gap_0[14];
    s16 id;        /* N64 +0xE: the scene node of the model */
    s16 type;      /* N64 +0x10: row of object_models */
    u8 gap_12[62];
    s16 cur;       /* N64 +0x50: the frame shown now */
    u8 gap_82[6];
    s16 base;      /* N64 +0x58: first frame of the animation */
    s16 count;     /* N64 +0x5A: number of frames */
} TexAnimModel;

void pp_effect_node_texture_anim_step(EffectNode *obj, s16 mode)
{
    TexAnimModel *m;
    s16 f;
    s16 id;
    u16 tex;
    if (mode != 0) {
        if (walk_disable != 0)
            return;
        m = (TexAnimModel *)obj->link;
        obj->value -= tick_dt;
        if (obj->value > 0.0f)
            return;
        obj->count = (s16)(obj->count + 1);
        obj->value = 0.0625f;
        if (obj->count >= m->count) {
            const ObjectModel *kind;
            assert(m->type >= 0 && m->type < (s32)(sizeof object_models / sizeof object_models[0]));
            kind = &object_models[m->type];
            if (kind->flags & 4096) {
                effect_node_free(nat_map_n64(obj), 1);
                return;
            }
            if (kind->flags & 8192) {
                scene_node_free(m->id, 0, 0);
                effect_node_free(nat_map_n64(obj), 1);
                return;
            }
            obj->count = 0;
        }
        f = (s16)(m->base + obj->count);
        if (f != m->cur) {
            id = m->id;
            assert(f >= 0 && f < (s32)(sizeof texframes / sizeof texframes[0]));
            assert(id >= 0 && id < (s32)(sizeof models / sizeof models[0]));
            tex = texframes[f].tex_id_0;
            models[id].id = tex;
            m->cur = f;
        }
        return;
    }
    effect_node_free(nat_map_n64(obj), 1);
}

PPRet pp_thunk_effect_node_texture_anim_step(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_effect_node_texture_anim_step((EffectNode *)nat_obj_at(NAT_SID_EffectNode, a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_effect_node_texture_anim_step = { "effect_node_texture_anim_step", 0x80094888u, "ii", 'v', 32, pp_thunk_effect_node_texture_anim_step, 'g' };
