/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_80090308
 *   ROM addr : 0x80090308   size: 1128 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/ipa-groups/codex_effect_spawner_a167/effects.c:func_80090308 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_80090308.c. */
#include "pp_rt.h"

void pp_func_80090308(s16 car);

/* func_80090308 @ 0x80090308: mechanically ported by port.py */
void pp_func_80090308(s16 car)
{
    PP_FRAME(_fp, 8);
    {
        pp_copy((_fp + 0), 0x8011B550u, 4u);
        u32 node = (u32)(pp_call_i(0x80090284u, "", "func_80090284", 0));
        u32 p;
        u32 vehicle;
        u32 texture;
        if (node)
            {
                pp_st_u32((node + 20 /*Node.callback*/), 0x80090FECu);
                pp_st_f32((node + 16 /*Node.value*/), pp_ld_f32(0x801543CCu));
                pp_st_s16((node + 8 /*Node.state*/), car);
                pp_st_u8((((_fp + 0) + 0 /*Color.c*/) + 0 /*.r*/), ((u8)(244)));
                pp_st_u8((((_fp + 0) + 0 /*Color.c*/) + 1 /*.g*/), ((u8)(205)));
                pp_st_u8((((_fp + 0) + 0 /*Color.c*/) + 2 /*.b*/), ((u8)(20)));
                (p = (u32)(((0x80154660u + (u32)(car) * 400u) + 0 /*ParticlePool.particles*/)));
                (vehicle = (u32)((0x80152818u + (u32)(car) * 952u)));
                (texture = (u32)((0x801427C0u + (u32)(158) * 2u)));
                do
                    {
                        u32 current = (u32)(p);
                        if ((pp_ld_s32(((p + 0 /*Particle.handle*/) + 0 /*Handle.word*/)) != (-1)))
                            pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(((s16)(pp_ld_s32(((p + 0 /*Particle.handle*/) + 0 /*Handle.word*/)))))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(0x8011418Cu)), pp_ai((u32)((p + 4 /*Particle.matrix*/))));
                        pp_st_f32(((p + 40 /*Particle.pos*/) + (u32)(0) * 4u), pp_ld_f32(((vehicle + 8 /*Car952.pos*/) + (u32)(0) * 4u)));
                        pp_st_f32(((p + 40 /*Particle.pos*/) + (u32)(1) * 4u), (pp_ld_f32(((vehicle + 8 /*Car952.pos*/) + (u32)(1) * 4u)) - 0x1.8000000000000p+1f));
                        pp_st_f32(((p + 40 /*Particle.pos*/) + (u32)(2) * 4u), pp_ld_f32(((vehicle + 8 /*Car952.pos*/) + (u32)(2) * 4u)));
                        pp_st_s32(((p + 0 /*Particle.handle*/) + 0 /*Handle.word*/), ((s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(pp_ld_u16(texture))), pp_ai((u32)((p + 4 /*Particle.matrix*/))), pp_ai((u32)((-1))), pp_ai((u32)(((u32)(270336)))))));
                        pp_st_f32((p + 52 /*Particle.size*/), pp_ld_f32(0x801239A8u));
                        pp_st_u8((((_fp + 0) + 0 /*Color.c*/) + 3 /*.a*/), ((u8)(128)));
                        pp_st_f32((((p + 4 /*Particle.matrix*/) + (u32)(0) * 12u) + (u32)(0) * 4u), pp_st_f32((((p + 4 /*Particle.matrix*/) + (u32)(1) * 12u) + (u32)(1) * 4u), pp_st_f32((((p + 4 /*Particle.matrix*/) + (u32)(2) * 12u) + (u32)(2) * 4u), pp_ld_f32((p + 52 /*Particle.size*/)))));
                        pp_st_f32((p + 56 /*Particle.stretch*/), (((((f32)((((((pp_st_u32(0x8011735Cu, ((pp_ld_u32(0x8011735Cu) * ((u32)(1103515245))) + ((u32)(12345))))) >> 16)) & ((u32)(32767)))))) * pp_ld_f32(0x801239B4u)) / 0x1.0000000000000p+15f) + pp_ld_f32(0x801239B8u)));
                        pp_st_f32((p + 60 /*Particle.zero60*/), 0x0.0p+0f);
                        pp_st_f32((p + 64 /*Particle.spin_y*/), (pp_ld_f32(0x801239B0u) - ((((f32)((((((pp_st_u32(0x8011735Cu, ((pp_ld_u32(0x8011735Cu) * ((u32)(1103515245))) + ((u32)(12345))))) >> 16)) & ((u32)(32767)))))) * pp_ld_f32(0x801239ACu)) / 0x1.0000000000000p+15f)));
                        pp_st_f32((p + 68 /*Particle.zero68*/), 0x0.0p+0f);
                        pp_st_f32((p + 72 /*Particle.spin_z*/), (pp_ld_f32(0x801239B0u) - ((((f32)((((((pp_st_u32(0x8011735Cu, ((pp_ld_u32(0x8011735Cu) * ((u32)(1103515245))) + ((u32)(12345))))) >> 16)) & ((u32)(32767)))))) * pp_ld_f32(0x801239ACu)) / 0x1.0000000000000p+15f)));
                        pp_st_u8((p + 76 /*Particle.alpha*/), ((u8)(128)));
                        pp_st_u8((p + 77 /*Particle.timer*/), ((u8)((pp_f2i_s32((((((f32)((((((pp_st_u32(0x8011735Cu, ((pp_ld_u32(0x8011735Cu) * ((u32)(1103515245))) + ((u32)(12345))))) >> 16)) & ((u32)(32767)))))) * 0x1.4000000000000p+3f) / 0x1.0000000000000p+15f))) + 25))));
                        pp_st_f32((p + 80 /*Particle.zero80*/), 0x0.0p+0f);
                        pp_copy(((0x8012E700u + (u32)(pp_ld_s16((((current + 0 /*Particle.handle*/) + 0 /*Handle.half*/) + 2 /*.low*/))) * 68u) + 60 /*Object68.color*/), (_fp + 0), 4u);
                        ({ u32 _o = p; p += 84u; _o; });
                        ({ u32 _o = texture; texture += 2u; _o; });
                    }
                while ((texture != (0x801427C0u + (u32)(162) * 2u)));
                if (((((s32)(pp_ld_s16(0x8014A108u))) < 4) && ((((s32)(pp_ld_s8(0x80156994u))) || (((s32)(pp_ld_s8(0x8014978Cu))) >= 6)))))
                    {
                        u32 extra = (u32)(((0x80154660u + (u32)(car) * 400u) + 336 /*ParticlePool.extra*/));
                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(0x8011418Cu)), pp_ai((u32)((extra + 4 /*ExtraParticle.matrix*/))));
                        pp_st_f32(((extra + 40 /*ExtraParticle.pos*/) + (u32)(0) * 4u), pp_ld_f32(((vehicle + 8 /*Car952.pos*/) + (u32)(0) * 4u)));
                        pp_st_f32(((extra + 40 /*ExtraParticle.pos*/) + (u32)(1) * 4u), pp_ld_f32(((vehicle + 8 /*Car952.pos*/) + (u32)(1) * 4u)));
                        pp_st_f32(((extra + 40 /*ExtraParticle.pos*/) + (u32)(2) * 4u), pp_ld_f32(((vehicle + 8 /*Car952.pos*/) + (u32)(2) * 4u)));
                        if ((pp_ld_s32((extra + 0 /*ExtraParticle.handle*/)) != (-1)))
                            pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(((s16)(pp_ld_s32((extra + 0 /*ExtraParticle.handle*/)))))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                        pp_st_s32((extra + 0 /*ExtraParticle.handle*/), ((s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(pp_ld_u16(0x80142904u))), pp_ai((u32)((extra + 4 /*ExtraParticle.matrix*/))), pp_ai((u32)((-1))), pp_ai((u32)(((u32)(335872)))))));
                        pp_st_u8((extra + 52 /*ExtraParticle.alpha*/), ((u8)(95)));
                        pp_st_u8((extra + 53 /*ExtraParticle.flag*/), ((u8)(0)));
                        pp_st_f32(((0x8012E700u + (u32)(pp_ld_s32((extra + 0 /*ExtraParticle.handle*/))) * 68u) + 12 /*Object68.scale*/), pp_ld_f32(0x801239ACu));
                        pp_st_f32(((0x8012E700u + (u32)(pp_ld_s32((extra + 0 /*ExtraParticle.handle*/))) * 68u) + 16 /*Object68.scale2*/), pp_ld_f32(0x801239BCu));
                        pp_st_u8((((_fp + 0) + 0 /*Color.c*/) + 0 /*.r*/), pp_st_u8((((_fp + 0) + 0 /*Color.c*/) + 1 /*.g*/), pp_st_u8((((_fp + 0) + 0 /*Color.c*/) + 2 /*.b*/), ((u8)(255)))));
                        pp_st_u8((((_fp + 0) + 0 /*Color.c*/) + 3 /*.a*/), ((u8)(95)));
                        pp_copy(((0x8012E700u + (u32)(pp_ld_s32((extra + 0 /*ExtraParticle.handle*/))) * 68u) + 60 /*Object68.color*/), (_fp + 0), 4u);
                    }
                pp_st_f32((((0x80154660u + (u32)(car) * 400u) + 336 /*ParticlePool.extra*/) + 56 /*ExtraParticle.delay*/), pp_ld_f32(0x801239C0u));
                pp_st_f32((((0x80154660u + (u32)(car) * 400u) + 336 /*ParticlePool.extra*/) + 60 /*ExtraParticle.time*/), pp_ld_f32(0x801239C4u));
                pp_st_u32((node + 0 /*Node.next*/), pp_ld_u32(0x801391F0u));
                pp_st_u32(0x801391F0u, node);
            }
        if (((((s32)(pp_ld_s16(0x8014A108u))) < 4) && ((((s32)(pp_ld_s8(0x80156994u))) || (((s32)(pp_ld_s8(0x8014978Cu))) >= 6)))))
            pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)(car)), pp_ai((u32)(5)), pp_ai((u32)(0)), pp_ai((u32)(0)));
    }
}

PPRet pp_thunk_func_80090308(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80090308((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80090308 = { "func_80090308", 0x80090308u, "i", 'v', 32, pp_thunk_func_80090308, 'g' };
