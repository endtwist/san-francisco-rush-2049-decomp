/*
 * explosion_ring_update — effect-node callback that animates a per-car expanding effect.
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
#include "state.h"
#include "rom_calls.h"

void pp_explosion_ring_update(u32 node, s16 update);

/* explosion_ring_update @ 0x80090B68 */
void pp_explosion_ring_update(u32 node, s16 update)
{
    PP_FRAME(_fp, 16);
    {
        s32 phase;
        if (LD(walk_disable))
            return;
        if (!LD(cars, pp_ld_s16(node + 8 /*Node.index*/), enabled))
            {
                if (LD(arr_80154FD8, pp_ld_s16(node + 8 /*Node.index*/), id) != -1)
                    {
                        scene_node_free((s16)pp_ld_s32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 0 /*Effect.id*/ + 0 /*Id.handle*/), 0, 0);
                        ST(arr_80154FD8, pp_ld_s16(node + 8 /*Node.index*/), id, -1);
                    }
                goto release;
            }
        if (!update)
            {
release:
                effect_node_free(node, 1);
                return;
            }
        pp_st_f32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 40 /*Effect.position*/ + 0 /*Vec3.x*/, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 952u + 8 /*Player.position*/ + 0 /*Vec3.x*/));
        ST(arr_80154FD8, pp_ld_s16(node + 8 /*Node.index*/), position[1], LD(game_car, pp_ld_s16(node + 8 /*Node.index*/), pos[1]));
        ST(arr_80154FD8, pp_ld_s16(node + 8 /*Node.index*/), position[2], LD(game_car, pp_ld_s16(node + 8 /*Node.index*/), pos[2]));
        ({ u32 _t1 = 0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 56 /*Effect.delay*/; pp_st_f32(_t1, pp_ld_f32(_t1) - LD(tick_dt)); });
        if (LD(arr_80154FD8, pp_ld_s16(node + 8 /*Node.index*/), delay) <= 0.0f)
            {
                ({ u32 _t2 = 0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 4 /*Effect.matrix*/ + 0 * 12u + 0 * 4u; pp_st_f32(_t2, pp_ld_f32(_t2) + 1.5f); });
                ({ u32 _t3 = 0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 4 /*Effect.matrix*/ + 1 * 12u + 1 * 4u; pp_st_f32(_t3, pp_ld_f32(_t3) + 1.5f); });
                ({ u32 _t4 = 0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 4 /*Effect.matrix*/ + 2 * 12u + 2 * 4u; pp_st_f32(_t4, pp_ld_f32(_t4) + 1.5f); });
                phase = LD(arr_80154FD8, pp_ld_s16(node + 8 /*Node.index*/), phase);
                if (phase >= 16)
                    {
                        if (LD(arr_80154FD8, pp_ld_s16(node + 8 /*Node.index*/), id) != -1)
                            {
                                scene_node_free((s16)pp_ld_s32(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 0 /*Effect.id*/ + 0 /*Id.handle*/), 0, 0);
                                ST(arr_80154FD8, pp_ld_s16(node + 8 /*Node.index*/), id, -1);
                            }
                        goto release;
                    }
                if (phase >= 7)
                    {
                        pp_st_u8(_fp + 12 + 0 /*Color.component*/ + 0 /*.red*/, 255);
                        pp_st_u8(_fp + 12 + 0 /*Color.component*/ + 1 /*.green*/, 255);
                        pp_st_u8(_fp + 12 + 0 /*Color.component*/ + 2 /*.blue*/, 255);
                        pp_st_u8(_fp + 12 + 0 /*Color.component*/ + 3 /*.alpha*/, LD(arr_80154FD8, pp_ld_s16(node + 8 /*Node.index*/), alpha));
                        phase = pp_ld_s16(0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 0 /*Effect.id*/ + 0 /*Id.part*/ + 2 /*.index*/);
                        ST(models, phase, v3C, pp_ld_u32(_fp + 12 + 0 /*Color.word*/));
                        if (LD(arr_80154FD8, pp_ld_s16(node + 8 /*Node.index*/), alpha) >= 25)
                            {
                                ({ u32 _t5 = 0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 52 /*Effect.alpha*/; pp_st_u8(_t5, (u8)(pp_ld_u8(_t5) - 24)); });
                            }
                    }
                ({ u32 _t6 = 0x80154FD8u + (u32)pp_ld_s16(node + 8 /*Node.index*/) * 60u + 53 /*Effect.phase*/; u8 _o = pp_ld_u8(_t6); u8 _n = (u8)(_o + 1); pp_st_u8(_t6, _n); _o; });
                ST(arr_80154FD8, pp_ld_s16(node + 8 /*Node.index*/), delay, 0.0333333f);
            }
        return;
    }
}

PPRet pp_thunk_explosion_ring_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_explosion_ring_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_explosion_ring_update = { "explosion_ring_update", 0x80090B68u, "ii", 'v', 32, pp_thunk_explosion_ring_update, 'g' };
