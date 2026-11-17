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

void pp_effect_node_texture_anim_step(u32 obj, s16 mode);

void pp_effect_node_texture_anim_step(u32 obj, s16 mode)
{
    {
        u32 m;
        u32 kind;
        s16 f;
        s16 id;
        u16 tex;
        if (mode == 0)
            {
apply:
                pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(obj), pp_ai(1));
                return;
            }
        if (pp_ld_s32(0x801170FCu) != 0)
            {
                return;
            }
        m = pp_ld_u32(obj + 12 /*Obj.model*/);
        ({ u32 _t1 = obj + 16 /*Obj.timer*/; pp_st_f32(_t1, pp_ld_f32(_t1) - pp_ld_f32(0x8002EB94u)); });
        if (pp_ld_f32(obj + 16 /*Obj.timer*/) > 0.0f)
            {
                return;
            }
        ({ u32 _t2 = obj + 4 /*Obj.frame*/; s16 _o = pp_ld_s16(_t2); s16 _n = (s16)(_o + 1); pp_st_s16(_t2, _n); _o; });
        pp_st_f32(obj + 16 /*Obj.timer*/, 0.0625f);
        if (pp_ld_s16(obj + 4 /*Obj.frame*/) >= pp_ld_s16(m + 90 /*Model.count*/))
            {
                kind = 0x80117530u + (u32)pp_ld_s16(m + 16 /*Model.type*/) * 48u;
                if (pp_ld_u16(kind + 18 /*Kind.flags*/) & 4096)
                    {
                        goto apply;
                    }
                if (pp_ld_u16(kind + 18 /*Kind.flags*/) & 8192)
                    {
                        pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)pp_ld_s16(m + 14 /*Model.id*/)), pp_ai(0), pp_ai(0));
                        goto apply;
                    }
                pp_st_s16(obj + 4 /*Obj.frame*/, 0);
            }
        f = (s16)(pp_ld_s16(m + 88 /*Model.base*/) + pp_ld_s16(obj + 4 /*Obj.frame*/));
        if (f != pp_ld_s16(m + 80 /*Model.cur*/))
            {
                id = pp_ld_s16(m + 14 /*Model.id*/);
                tex = pp_ld_u16(0x801427C0u + (u32)f * 2u);
                pp_st_u16(0x8012E700u + (u32)id * 68u + 20 /*Ent.tex*/, tex);
                pp_st_s16(m + 80 /*Model.cur*/, f);
            }
    }
}

PPRet pp_thunk_effect_node_texture_anim_step(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_effect_node_texture_anim_step(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_effect_node_texture_anim_step = { "effect_node_texture_anim_step", 0x80094888u, "ii", 'v', 32, pp_thunk_effect_node_texture_anim_step, 'g' };
