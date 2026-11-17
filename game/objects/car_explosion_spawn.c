/*
 * car_explosion_spawn — creates the explosion particles of a car.
 *
 * Allocates an effect node (callback car_explosion_particles_update, state = car
 * slot) and fills the car's four particles (84 bytes each at 0x80154660 +
 * car * 400): a scene node per particle at the car's position lowered by 3,
 * orange-yellow colour (244, 205, 20, alpha 128), with random stretch, spin and
 * a timer of 25 to 34 drawn from the linear congruential generator at
 * 0x8011735C. With fewer than four players and either 0x80156994 or
 * 0x8014978C >= 6 it also creates a white extra particle and starts crash
 * effect 5. The node is linked at the head of the list 0x801391F0.
 *
 * ROM: 0x80090308 (1128 bytes)
 */
#include "pp_rt.h"

void pp_car_explosion_spawn(s16 car);

/* car_explosion_spawn @ 0x80090308 */
void pp_car_explosion_spawn(s16 car)
{
    PP_FRAME(_fp, 8);
    {
        pp_copy(_fp + 0, 0x8011B550u, 4u);
        u32 node = pp_call_i(0x80090284u, "", "effect_node_alloc", 0);
        u32 p;
        u32 vehicle;
        u32 texture;
        if (node)
            {
                pp_st_u32(node + 20 /*Node.callback*/, 0x80090FECu);
                pp_st_f32(node + 16 /*Node.value*/, pp_ld_f32(0x801543CCu));
                pp_st_s16(node + 8 /*Node.state*/, car);
                pp_st_u8(_fp + 0 + 0 /*Color.c*/ + 0 /*.r*/, 244);
                pp_st_u8(_fp + 0 + 0 /*Color.c*/ + 1 /*.g*/, 205);
                pp_st_u8(_fp + 0 + 0 /*Color.c*/ + 2 /*.b*/, 20);
                p = 0x80154660u + (u32)car * 400u + 0 /*ParticlePool.particles*/;
                vehicle = 0x80152818u + (u32)car * 952u;
                texture = 0x801427C0u + 158 * 2u;
                do
                    {
                        u32 current = p;
                        if (pp_ld_s32(p + 0 /*Particle.handle*/ + 0 /*Handle.word*/) != -1)
                            pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)(s16)pp_ld_s32(p + 0 /*Particle.handle*/ + 0 /*Handle.word*/)), pp_ai(0), pp_ai(0));
                        pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(0x8011418Cu), pp_ai(p + 4 /*Particle.matrix*/));
                        pp_st_f32(p + 40 /*Particle.pos*/ + 0 * 4u, pp_ld_f32(vehicle + 8 /*Car952.pos*/ + 0 * 4u));
                        pp_st_f32(p + 40 /*Particle.pos*/ + 1 * 4u, pp_ld_f32(vehicle + 8 /*Car952.pos*/ + 1 * 4u) - 3.0f);
                        pp_st_f32(p + 40 /*Particle.pos*/ + 2 * 4u, pp_ld_f32(vehicle + 8 /*Car952.pos*/ + 2 * 4u));
                        pp_st_s32(p + 0 /*Particle.handle*/ + 0 /*Handle.word*/, (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai(pp_ld_u16(texture)), pp_ai(p + 4 /*Particle.matrix*/), pp_ai((u32)-1), pp_ai(270336)));
                        pp_st_f32(p + 52 /*Particle.size*/, pp_ld_f32(0x801239A8u));
                        pp_st_u8(_fp + 0 + 0 /*Color.c*/ + 3 /*.a*/, 128);
                        pp_st_f32(p + 4 /*Particle.matrix*/ + 0 * 12u + 0 * 4u, pp_st_f32(p + 4 /*Particle.matrix*/ + 1 * 12u + 1 * 4u, pp_st_f32(p + 4 /*Particle.matrix*/ + 2 * 12u + 2 * 4u, pp_ld_f32(p + 52 /*Particle.size*/))));
                        pp_st_f32(p + 56 /*Particle.stretch*/, ((f32)((pp_st_u32(0x8011735Cu, pp_ld_u32(0x8011735Cu) * 1103515245 + 12345) >> 16) & 32767) * pp_ld_f32(0x801239B4u)) / 32768.0f + pp_ld_f32(0x801239B8u));
                        pp_st_f32(p + 60 /*Particle.zero60*/, 0.0f);
                        pp_st_f32(p + 64 /*Particle.spin_y*/, pp_ld_f32(0x801239B0u) - ((f32)((pp_st_u32(0x8011735Cu, pp_ld_u32(0x8011735Cu) * 1103515245 + 12345) >> 16) & 32767) * pp_ld_f32(0x801239ACu)) / 32768.0f);
                        pp_st_f32(p + 68 /*Particle.zero68*/, 0.0f);
                        pp_st_f32(p + 72 /*Particle.spin_z*/, pp_ld_f32(0x801239B0u) - ((f32)((pp_st_u32(0x8011735Cu, pp_ld_u32(0x8011735Cu) * 1103515245 + 12345) >> 16) & 32767) * pp_ld_f32(0x801239ACu)) / 32768.0f);
                        pp_st_u8(p + 76 /*Particle.alpha*/, 128);
                        pp_st_u8(p + 77 /*Particle.timer*/, (u8)(pp_f2i_s32(((f32)((pp_st_u32(0x8011735Cu, pp_ld_u32(0x8011735Cu) * 1103515245 + 12345) >> 16) & 32767) * 1.0e1f) / 32768.0f) + 25));
                        pp_st_f32(p + 80 /*Particle.zero80*/, 0.0f);
                        pp_copy(0x8012E700u + (u32)pp_ld_s16(current + 0 /*Particle.handle*/ + 0 /*Handle.half*/ + 2 /*.low*/) * 68u + 60 /*Object68.color*/, _fp + 0, 4u);
                        ({ u32 _o = p; p += 84u; _o; });
                        ({ u32 _o = texture; texture += 2u; _o; });
                    }
                while (texture != 0x801427C0u + 162 * 2u);
                if (pp_ld_s16(0x8014A108u) < 4 && (pp_ld_s8(0x80156994u) || pp_ld_s8(0x8014978Cu) >= 6))
                    {
                        u32 extra = 0x80154660u + (u32)car * 400u + 336 /*ParticlePool.extra*/;
                        pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(0x8011418Cu), pp_ai(extra + 4 /*ExtraParticle.matrix*/));
                        pp_st_f32(extra + 40 /*ExtraParticle.pos*/ + 0 * 4u, pp_ld_f32(vehicle + 8 /*Car952.pos*/ + 0 * 4u));
                        pp_st_f32(extra + 40 /*ExtraParticle.pos*/ + 1 * 4u, pp_ld_f32(vehicle + 8 /*Car952.pos*/ + 1 * 4u));
                        pp_st_f32(extra + 40 /*ExtraParticle.pos*/ + 2 * 4u, pp_ld_f32(vehicle + 8 /*Car952.pos*/ + 2 * 4u));
                        if (pp_ld_s32(extra + 0 /*ExtraParticle.handle*/) != -1)
                            pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)(s16)pp_ld_s32(extra + 0 /*ExtraParticle.handle*/)), pp_ai(0), pp_ai(0));
                        pp_st_s32(extra + 0 /*ExtraParticle.handle*/, (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai(pp_ld_u16(0x80142904u)), pp_ai(extra + 4 /*ExtraParticle.matrix*/), pp_ai((u32)-1), pp_ai(335872)));
                        pp_st_u8(extra + 52 /*ExtraParticle.alpha*/, 95);
                        pp_st_u8(extra + 53 /*ExtraParticle.flag*/, 0);
                        pp_st_f32(0x8012E700u + (u32)pp_ld_s32(extra + 0 /*ExtraParticle.handle*/) * 68u + 12 /*Object68.scale*/, pp_ld_f32(0x801239ACu));
                        pp_st_f32(0x8012E700u + (u32)pp_ld_s32(extra + 0 /*ExtraParticle.handle*/) * 68u + 16 /*Object68.scale2*/, pp_ld_f32(0x801239BCu));
                        pp_st_u8(_fp + 0 + 0 /*Color.c*/ + 0 /*.r*/, pp_st_u8(_fp + 0 + 0 /*Color.c*/ + 1 /*.g*/, pp_st_u8(_fp + 0 + 0 /*Color.c*/ + 2 /*.b*/, 255)));
                        pp_st_u8(_fp + 0 + 0 /*Color.c*/ + 3 /*.a*/, 95);
                        pp_copy(0x8012E700u + (u32)pp_ld_s32(extra + 0 /*ExtraParticle.handle*/) * 68u + 60 /*Object68.color*/, _fp + 0, 4u);
                    }
                pp_st_f32(0x80154660u + (u32)car * 400u + 336 /*ParticlePool.extra*/ + 56 /*ExtraParticle.delay*/, pp_ld_f32(0x801239C0u));
                pp_st_f32(0x80154660u + (u32)car * 400u + 336 /*ParticlePool.extra*/ + 60 /*ExtraParticle.time*/, pp_ld_f32(0x801239C4u));
                pp_st_u32(node + 0 /*Node.next*/, pp_ld_u32(0x801391F0u));
                pp_st_u32(0x801391F0u, node);
            }
        if (pp_ld_s16(0x8014A108u) < 4 && (pp_ld_s8(0x80156994u) || pp_ld_s8(0x8014978Cu) >= 6))
            pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)car), pp_ai(5), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_car_explosion_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_explosion_spawn((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_explosion_spawn = { "car_explosion_spawn", 0x80090308u, "i", 'v', 32, pp_thunk_car_explosion_spawn, 'g' };
