/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : entity_anim_texture   ROM addr : 0x80091874   size: 636 bytes
 *   source   : src/blob/groups/codex_visual_tire_module_20261002/entity_anim_texture.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/entity_anim_texture.c. */
#include "pp_rt.h"

void pp_entity_anim_texture(u32 record, s16 mode);

/* entity_anim_texture @ 0x80091874: mechanically ported by port.py */
void pp_entity_anim_texture(u32 record, s16 mode)
{
    {
        u32 player;
        u32 pose;
        s32 side;
        s32 view;
        s32 enabled;
        f32 scale;
        if ((((s32)(mode)) == 0))
            {
                if ((((s32)(pp_ld_s16((record + 6 /*ModelObj.model*/)))) >= 0))
                    pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s16((record + 6 /*ModelObj.model*/)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
                pp_st_u32((record + 20 /*ModelObj.active*/), ((u32)(0)));
                pp_st_s16((record + 6 /*ModelObj.model*/), ((s16)((-1))));
                return;
            }
        (player = (u32)((0x80152818u + (u32)(pp_ld_s16((record + 8 /*ModelObj.player*/))) * 952u)));
        (side = (s32)((((pp_ld_u32((record + 12 /*ModelObj.flags*/)) & ((u32)(1)))) ? 1 : 0)));
        if ((pp_ld_u32((((player + 668 /*Player952.side*/) + (u32)(side) * 24u) + 0 /*Side24.flags*/)) & ((u32)(16))))
            {
                pp_call_v(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)(pp_ld_s16((record + 6 /*ModelObj.model*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
                (pose = (u32)(pp_ld_u32(((0x8012E700u + (u32)(pp_ld_s16((record + 6 /*ModelObj.model*/))) * 68u) + 8 /*Model68.pose*/))));
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)(pose)))));
                if (side)
                    (scale = (f32)((pp_ld_f32(((pp_ld_u32((player + 896 /*Player952.pose*/)) + 0 /*Pose.values*/) + (u32)(4) * 4u)) * 0x1.0000000000000p+3f)));
                else
                    (scale = (f32)((pp_ld_f32(((pp_ld_u32((player + 896 /*Player952.pose*/)) + 0 /*Pose.values*/) + (u32)(4) * 4u)) * (-0x1.0000000000000p+3f))));
                if ((scale < 0x1.0000000000000p+1f))
                    (scale = (f32)(0x1.0000000000000p+1f));
                pp_st_f32(((pose + 0 /*Pose.values*/) + (u32)(4) * 4u), scale);
            }
        else
            pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s16((record + 6 /*ModelObj.model*/)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
        (view = (s32)((((((s32)(pp_ld_s8(0x80140418u))) != 0)) || ((((pp_ld_u32((player + 232 /*Player952.flags*/)) & ((u32)(8)))) != ((u32)(0)))))));
        (enabled = (s32)((((((pp_ld_u32((player + 232 /*Player952.flags*/)) & ((u32)(16)))) == ((u32)(0)))) && ((((s32)(pp_ld_s8((player + 863 /*Player952.disabled*/)))) == 0)))));
        if (((s32)pp_call_i(0x8008B26Cu, "ii", "model_bounds_calc", 2, pp_ai((u32)(enabled)), pp_ai((u32)(record)))))
            {
                ((s32)pp_call_i(0x8008D8D8u, "iii", "matrix_scale_apply", 3, pp_ai((u32)(record)), pp_ai((u32)((((s32)(pp_ld_s8((player + 861 /*Player952.quality*/)))) >= 2))), pp_ai((u32)(((s32)(pp_ld_s8((player + 860 /*Player952.shift*/))))))));
                if (view)
                    ({ u32 _t1 = ((0x8012E700u + (u32)(pp_ld_s16((record + 6 /*ModelObj.model*/))) * 68u) + 0 /*Model68.flags*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) ^ (u32)(2147483648u))); });
                else
                    ({ u32 _t2 = ((0x8012E700u + (u32)(pp_ld_s16((record + 6 /*ModelObj.model*/))) * 68u) + 0 /*Model68.flags*/); pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) & (u32)(2147483647u))); });
            }
    }
}

PPRet pp_thunk_entity_anim_texture(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_anim_texture((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_entity_anim_texture = { "entity_anim_texture", 0x80091874u, "ii", 'v', 32, pp_thunk_entity_anim_texture, 'g' };
