/*
 * car_explosion_particles_update — effect-node callback of the car explosion.
 *
 * Installed by car_explosion_spawn. Nothing happens while 0x801170FC is
 * non-zero. The explosion lifetime (float at +392 of the car's 400-byte pool
 * entry at 0x80154660) counts down by the frame time (0x8002EB94); when it
 * reaches 0, or the car's respawn state (+1732 of its 2056-byte record) is
 * non-negative, the four particle scene nodes are freed. When the car's active
 * byte (+1600) is clear it also frees the glow node (with fewer than four
 * players and either 0x80156994 or 0x8014978C >= 6), frees the particles and
 * the effect node. While running it copies the car position into the pool entry
 * (+376) and animates the particles with the random generator at 0x8011735C and
 * the matrix rotations mat3_rotate_x and mat3_rotate_y.
 *
 * ROM: 0x80090FEC (2184 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

void pp_car_explosion_particles_update(u32 obj, s16 mode);

/* car_explosion_particles_update @ 0x80090FEC */
void pp_car_explosion_particles_update(u32 obj, s16 mode)
{
    PP_FRAME(_fp, 104);
    {
        f32 dx;
        f32 dz;
        s32 i;
        u32 p;
        if (LD(walk_disable) != 0)
            return;
        ({ u32 _t1 = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 392 /*.life*/; STR(track_8260, _t1, life, LDR(track_8260, _t1, life) - LD(tick_dt)); });
        if (LD(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), life) <= 0.0f || LD(cars, pp_ld_s16(obj + 8 /*.car*/), respawn) >= 0)
            {
                for (i = 0; i < 4; i++)
                    {
                        p = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 0 /*.piece*/ + (u32)i * 84u;
                        if (pp_ld_s32(p + 0 /*.handle*/) != -1)
                            scene_node_free((s16)pp_ld_s32(p + 0 /*.handle*/), 0, 0);
                        pp_st_s32(p + 0 /*.handle*/, -1);
                    }
            }
        if (LD(cars, pp_ld_s16(obj + 8 /*.car*/), enabled) == 0)
            {
                if (pp_ld_s8(0x80156994u) != 0 || LD(g_track_index) >= 6)
                    {
                        if (LD(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), glow) != -1)
                            scene_node_free((s16)LD(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), glow), 0, 0);
                        ST(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), glow, -1);
                    }
                for (i = 0; i < 4; i++)
                    {
                        p = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 0 /*.piece*/ + (u32)i * 84u;
                        if (pp_ld_s32(p + 0 /*.handle*/) != -1)
                            scene_node_free((s16)pp_ld_s32(p + 0 /*.handle*/), 0, 0);
                        pp_st_s32(p + 0 /*.handle*/, -1);
                    }
                goto done;
            }
        if (mode == 0)
            {
done:
                effect_node_free(obj, 1);
                return;
            }
        pp_st_f32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 376 /*.pos*/ + 0 * 4u, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 952u + 8 /*.pos*/ + 0 * 4u));
        ST(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), pos[1], LD(game_car, pp_ld_s16(obj + 8 /*.car*/), pos[1]));
        ST(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), pos[2], LD(game_car, pp_ld_s16(obj + 8 /*.car*/), pos[2]));
        if (obj == 0)
            {
            }
        ({ u32 _t2 = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 396 /*.timer*/; STR(track_8264, _t2, timer, LDR(track_8264, _t2, timer) - LD(tick_dt)); });
        if (LD(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), timer) <= 0.0f)
            {
                if (LD(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), phase) == 0)
                    {
                        ({ u32 _t3 = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 388 /*.alpha*/; STR(track_8256, _t3, alpha, (u8)(LDR(track_8256, _t3, alpha) - 31)); });
                    }
                else
                    if (LD(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), phase) == 1)
                        {
                            ({ u32 _t4 = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 388 /*.alpha*/; STR(track_8256, _t4, alpha, (u8)(LDR(track_8256, _t4, alpha) + 31)); });
                        }
                    else
                        if (LD(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), phase) >= 2)
                            {
                                ST(g_seed, LD(g_seed) * 1103515245 + 12345);
                                ST(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), phase, (u8)(pp_f2i_s32(((f32)((LD(g_seed) >> 16) & 32767) * 3.0f) / 32768.0f) * -1));
                                ST(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), alpha, 95);
                            }
                ({ u32 _t5 = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 389 /*.phase*/; u8 _o = LDR(track_8257, _t5, phase); u8 _n = (u8)(_o + 1); STR(track_8257, _t5, phase, _n); _o; });
                if (LD(g_num_humans) < 4 && (pp_ld_s8(0x80156994u) != 0 || LD(g_track_index) >= 6))
                    {
                        pp_st_u8(_fp + 16 + 0 * 1u, 255);
                        pp_st_u8(_fp + 16 + 1 * 1u, 255);
                        pp_st_u8(_fp + 16 + 2 * 1u, 255);
                        pp_st_u8(_fp + 16 + 3 * 1u, LD(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), alpha));
                        ST(models, (s16)LD(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), glow), v3C, pp_ld_u32(_fp + 16));
                        if (LD(models, LD(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), glow), scaleA) < 1.0f)
                            ({ u32 _t6 = 0x8012E700u + (u32)LD(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), glow) * 68u + 12 /*.glow*/; pp_st_f32(_t6, pp_ld_f32(_t6) + 0.05f); });
                    }
                for (i = 0; i < 4; i++)
                    {
                        p = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 0 /*.piece*/ + (u32)i * 84u;
                        if (pp_ld_s32(p + 0 /*.handle*/) == -1)
                            continue;
                        pp_st_f32(p + 4 /*.mat*/ + 0 * 12u + 0 * 4u, pp_st_f32(p + 4 /*.mat*/ + 1 * 12u + 1 * 4u, pp_st_f32(p + 4 /*.mat*/ + 2 * 12u + 2 * 4u, pp_ld_f32(p + 52 /*.scale*/))));
                        pp_st_f32(p + 4 /*.mat*/ + 0 * 12u + 1 * 4u, pp_st_f32(p + 4 /*.mat*/ + 0 * 12u + 2 * 4u, 0.0f));
                        pp_st_f32(p + 4 /*.mat*/ + 1 * 12u + 0 * 4u, pp_st_f32(p + 4 /*.mat*/ + 1 * 12u + 2 * 4u, 0.0f));
                        pp_st_f32(p + 4 /*.mat*/ + 2 * 12u + 0 * 4u, pp_st_f32(p + 4 /*.mat*/ + 2 * 12u + 1 * 4u, 0.0f));
                        switch (i)
                            {
                                case 0:
                                    dx = dz = 0.0f;
                                break;
                                case 1:
                                    dz = dx = pp_ld_f32(p + 80 /*.height*/) * 0.5f;
                                break;
                                case 2:
                                    dz = dx = pp_ld_f32(p + 80 /*.height*/) * -0.5f;
                                break;
                                case 3:
                                    dx = pp_ld_f32(p + 80 /*.height*/) * -0.5f;
                                dz = pp_ld_f32(p + 80 /*.height*/) * 0.5f;
                                break;
                            }
                        pp_st_f32(p + 40 /*.pos*/ + 0 * 4u, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 952u + 8 /*.pos*/ + 0 * 4u) + dx);
                        pp_st_f32(p + 40 /*.pos*/ + 2 * 4u, LD(game_car, pp_ld_s16(obj + 8 /*.car*/), pos[2]) + dz);
                        pp_st_f32(p + 40 /*.pos*/ + 1 * 4u, (LD(game_car, pp_ld_s16(obj + 8 /*.car*/), pos[1]) + pp_ld_f32(p + 80 /*.height*/)) - 3.0f);
                        pp_st_f32(p + 80 /*.height*/, pp_ld_f32(p + 80 /*.height*/) + 0.2f);
                        mat3_rotate_x(pp_ld_f32(p + 68 /*.pitch*/), p + 4 /*.mat*/);
                        mat3_rotate_y(pp_ld_f32(p + 60 /*.yaw*/), p + 4 /*.mat*/);
                        pp_st_f32(p + 52 /*.scale*/, pp_ld_f32(p + 52 /*.scale*/) + pp_ld_f32(p + 56 /*.dscale*/));
                        pp_st_f32(p + 56 /*.dscale*/, pp_ld_f32(p + 56 /*.dscale*/) - 0.002f);
                        pp_st_f32(p + 60 /*.yaw*/, pp_ld_f32(p + 60 /*.yaw*/) + pp_ld_f32(p + 64 /*.dyaw*/));
                        pp_st_f32(p + 68 /*.pitch*/, pp_ld_f32(p + 68 /*.pitch*/) + pp_ld_f32(p + 72 /*.dpitch*/));
                        if (LD(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), life) < 0.2f)
                            {
                                pp_st_u8(_fp + 16 + 0 * 1u, 244);
                                pp_st_u8(_fp + 16 + 1 * 1u, 205);
                                pp_st_u8(_fp + 16 + 2 * 1u, 20);
                                pp_st_u8(_fp + 16 + 3 * 1u, pp_ld_u8(p + 76 /*.alpha*/));
                                if (pp_ld_u8(p + 77 /*.fade*/) < pp_ld_u8(p + 76 /*.alpha*/))
                                    pp_st_u8(p + 76 /*.alpha*/, (u8)(pp_ld_u8(p + 76 /*.alpha*/) - pp_ld_u8(p + 77 /*.fade*/)));
                                ST(models, (s16)pp_ld_s32(p + 0 /*.handle*/), v3C, pp_ld_u32(_fp + 16));
                            }
                    }
                ST(arr_80154660, pp_ld_s16(obj + 8 /*.car*/), timer, 0.0333333f);
            }
    }
}

PPRet pp_thunk_car_explosion_particles_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_explosion_particles_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_explosion_particles_update = { "car_explosion_particles_update", 0x80090FECu, "ii", 'v', 32, pp_thunk_car_explosion_particles_update, 'g' };
