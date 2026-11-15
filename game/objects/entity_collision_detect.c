/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : entity_collision_detect
 *   ROM addr : 0x80090B68   size: 820 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/entity_collision_detect.c (byte-matched; lock src/blob/entity_collision_detect.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/entity_collision_detect.c (see docs/058). */
#include "pp_rt.h"

void pp_entity_collision_detect(u32 node, s16 update);

/* entity_collision_detect @ 0x80090B68: mechanically ported by port.py */
void pp_entity_collision_detect(u32 node, s16 update)
{
    PP_FRAME(_fp, 16);
    {
        s32 phase;
        if (pp_ld_s32(0x801170FCu))
            return;
        if ((!pp_ld_s8(((0x8014A250u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 2056u) + 1600 /*Car.enabled*/))))
            {
                if ((pp_ld_s32((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 0 /*Effect.id*/) + 0 /*Id.handle*/)) != (-1)))
                    {
                        pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(((s16)(pp_ld_s32((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 0 /*Effect.id*/) + 0 /*Id.handle*/)))))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                        pp_st_s32((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 0 /*Effect.id*/) + 0 /*Id.handle*/), (-1));
                    }
                goto release;
            }
        if ((!update))
            {
release:
                pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(node)), pp_ai((u32)(1)));
                return;
            }
        pp_st_f32((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 40 /*Effect.position*/) + 0 /*Vec3.x*/), pp_ld_f32((((0x80152818u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 952u) + 8 /*Player.position*/) + 0 /*Vec3.x*/)));
        pp_st_f32((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 40 /*Effect.position*/) + 4 /*Vec3.y*/), pp_ld_f32((((0x80152818u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 952u) + 8 /*Player.position*/) + 4 /*Vec3.y*/)));
        pp_st_f32((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 40 /*Effect.position*/) + 8 /*Vec3.z*/), pp_ld_f32((((0x80152818u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 952u) + 8 /*Player.position*/) + 8 /*Vec3.z*/)));
        ({ u32 _t1 = ((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 56 /*Effect.delay*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) - (f32)(pp_ld_f32(0x8002EB94u)))); });
        if ((pp_ld_f32(((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 56 /*Effect.delay*/)) <= 0x0.0p+0f))
            {
                ({ u32 _t2 = ((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 4 /*Effect.matrix*/) + (u32)(0) * 12u) + (u32)(0) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(0x1.8000000000000p+0f))); });
                ({ u32 _t3 = ((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 4 /*Effect.matrix*/) + (u32)(1) * 12u) + (u32)(1) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(0x1.8000000000000p+0f))); });
                ({ u32 _t4 = ((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 4 /*Effect.matrix*/) + (u32)(2) * 12u) + (u32)(2) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) + (f32)(0x1.8000000000000p+0f))); });
                (phase = (s32)(((s32)(pp_ld_u8(((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 53 /*Effect.phase*/))))));
                if ((phase >= 16))
                    {
                        if ((pp_ld_s32((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 0 /*Effect.id*/) + 0 /*Id.handle*/)) != (-1)))
                            {
                                pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(((s16)(pp_ld_s32((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 0 /*Effect.id*/) + 0 /*Id.handle*/)))))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                                pp_st_s32((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 0 /*Effect.id*/) + 0 /*Id.handle*/), (-1));
                            }
                        goto release;
                    }
                if ((phase >= 7))
                    {
                        pp_st_u8((((_fp + 12) + 0 /*Color.component*/) + 0 /*.red*/), ((u8)(255)));
                        pp_st_u8((((_fp + 12) + 0 /*Color.component*/) + 1 /*.green*/), ((u8)(255)));
                        pp_st_u8((((_fp + 12) + 0 /*Color.component*/) + 2 /*.blue*/), ((u8)(255)));
                        pp_st_u8((((_fp + 12) + 0 /*Color.component*/) + 3 /*.alpha*/), pp_ld_u8(((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 52 /*Effect.alpha*/)));
                        (phase = (s32)(((s32)(pp_ld_s16(((((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 0 /*Effect.id*/) + 0 /*Id.part*/) + 2 /*.index*/))))));
                        pp_st_u32(((0x8012E700u + (u32)(phase) * 68u) + 60 /*Resource.color*/), pp_ld_u32(((_fp + 12) + 0 /*Color.word*/)));
                        if ((((s32)(pp_ld_u8(((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 52 /*Effect.alpha*/)))) >= 25))
                            {
                                ({ u32 _t5 = ((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 52 /*Effect.alpha*/); pp_st_u8(_t5, (u8)((s32)pp_ld_u8(_t5) - (s32)(24))); });
                            }
                    }
                ({ u32 _t6 = ((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 53 /*Effect.phase*/); u8 _o = pp_ld_u8(_t6); u8 _n = (u8)(_o + 1); pp_st_u8(_t6, _n); _o; });
                pp_st_f32(((0x80154FD8u + (u32)(pp_ld_s16((node + 8 /*Node.index*/))) * 60u) + 56 /*Effect.delay*/), 0x1.1111000000000p-5f);
            }
        return;
    }
}

PPRet pp_thunk_entity_collision_detect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_collision_detect((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_entity_collision_detect = { "entity_collision_detect", 0x80090B68u, "ii", 'v', 32, pp_thunk_entity_collision_detect, 'g' };
