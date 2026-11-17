/*
 * entity_collision_detect — effect-node callback that animates a per-car expanding effect.
 *
 * Does nothing while 0x801170FC is non-zero. The effect is freed when the
 * update flag is 0 or when the car's enabled byte (+1600 of the 2056-byte
 * record) is clear. Otherwise the effect record (60 bytes at 0x80154FD8 per
 * car) follows the car position; its delay counts down by the frame time and,
 * each time it expires, the scale grows by 1.5, the phase (+53) advances and
 * the delay resets to 1/30. From phase 7 the colour is white with the stored
 * alpha, which drops by 24 per step while it is at least 25; at phase 16 the
 * scene node and the effect node are freed.
 *
 * ROM: 0x80090B68 (820 bytes)
 */
#include "pp_rt.h"

void pp_entity_collision_detect(u32 node, s16 update);

/* entity_collision_detect @ 0x80090B68 */
void pp_entity_collision_detect(u32 node, s16 update)
{
    PP_FRAME(_fp, 16);
    {
        s32 phase;
        if (pp_ld_s32(0x801170FCu))
            return;
        if (!pp_ld_s8(0x8014A250u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 2056u + 1600 /*Car.enabled*/))
            {
                if (pp_ld_s32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 0 /*Effect.id*/ + 0 /*Id.handle*/) != -1)
                    {
                        pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)(s16)pp_ld_s32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 0 /*Effect.id*/ + 0 /*Id.handle*/)), pp_ai(0), pp_ai(0));
                        pp_st_s32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 0 /*Effect.id*/ + 0 /*Id.handle*/, -1);
                    }
                goto release;
            }
        if (!update)
            {
release:
                pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(node), pp_ai(1));
                return;
            }
        pp_st_f32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 40 /*Effect.position*/ + 0 /*Vec3.x*/, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 952u + 8 /*Player.position*/ + 0 /*Vec3.x*/));
        pp_st_f32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 40 /*Effect.position*/ + 4 /*Vec3.y*/, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 952u + 8 /*Player.position*/ + 4 /*Vec3.y*/));
        pp_st_f32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 40 /*Effect.position*/ + 8 /*Vec3.z*/, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 952u + 8 /*Player.position*/ + 8 /*Vec3.z*/));
        ({ u32 _t1 = 0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 56 /*Effect.delay*/; pp_st_f32(_t1, pp_ld_f32(_t1) - pp_ld_f32(0x8002EB94u)); });
        if (pp_ld_f32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 56 /*Effect.delay*/) <= 0.0f)
            {
                ({ u32 _t2 = 0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 4 /*Effect.matrix*/ + 0 * 12u + 0 * 4u; pp_st_f32(_t2, pp_ld_f32(_t2) + 1.5f); });
                ({ u32 _t3 = 0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 4 /*Effect.matrix*/ + 1 * 12u + 1 * 4u; pp_st_f32(_t3, pp_ld_f32(_t3) + 1.5f); });
                ({ u32 _t4 = 0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 4 /*Effect.matrix*/ + 2 * 12u + 2 * 4u; pp_st_f32(_t4, pp_ld_f32(_t4) + 1.5f); });
                phase = pp_ld_u8(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 53 /*Effect.phase*/);
                if (phase >= 16)
                    {
                        if (pp_ld_s32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 0 /*Effect.id*/ + 0 /*Id.handle*/) != -1)
                            {
                                pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)(s16)pp_ld_s32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 0 /*Effect.id*/ + 0 /*Id.handle*/)), pp_ai(0), pp_ai(0));
                                pp_st_s32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 0 /*Effect.id*/ + 0 /*Id.handle*/, -1);
                            }
                        goto release;
                    }
                if (phase >= 7)
                    {
                        pp_st_u8(_fp + 12 + 0 /*Color.component*/ + 0 /*.red*/, 255);
                        pp_st_u8(_fp + 12 + 0 /*Color.component*/ + 1 /*.green*/, 255);
                        pp_st_u8(_fp + 12 + 0 /*Color.component*/ + 2 /*.blue*/, 255);
                        pp_st_u8(_fp + 12 + 0 /*Color.component*/ + 3 /*.alpha*/, pp_ld_u8(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 52 /*Effect.alpha*/));
                        phase = pp_ld_s16(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 0 /*Effect.id*/ + 0 /*Id.part*/ + 2 /*.index*/);
                        pp_st_u32(0x8012E700u + (u32)phase * 68u + 60 /*Resource.color*/, pp_ld_u32(_fp + 12 + 0 /*Color.word*/));
                        if (pp_ld_u8(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 52 /*Effect.alpha*/) >= 25)
                            {
                                ({ u32 _t5 = 0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 52 /*Effect.alpha*/; pp_st_u8(_t5, (u8)(pp_ld_u8(_t5) - 24)); });
                            }
                    }
                ({ u32 _t6 = 0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 53 /*Effect.phase*/; u8 _o = pp_ld_u8(_t6); u8 _n = (u8)(_o + 1); pp_st_u8(_t6, _n); _o; });
                pp_st_f32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 56 /*Effect.delay*/, 0.0333333f);
            }
        return;
    }
}

PPRet pp_thunk_entity_collision_detect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_collision_detect(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_entity_collision_detect = { "entity_collision_detect", 0x80090B68u, "ii", 'v', 32, pp_thunk_entity_collision_detect, 'g' };
