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
        if (pp_ld_s32(0x801170FCu) != 0)
            return;
        ({ u32 _t1 = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 392 /*.life*/; pp_st_f32(_t1, pp_ld_f32(_t1) - pp_ld_f32(0x8002EB94u)); });
        if (pp_ld_f32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 392 /*.life*/) <= 0.0f || pp_ld_s16(0x8014A250u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 2056u + 1732 /*.resurrect*/) >= 0)
            {
                for (i = 0; i < 4; i++)
                    {
                        p = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 0 /*.piece*/ + (u32)i * 84u;
                        if (pp_ld_s32(p + 0 /*.handle*/) != -1)
                            pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)(s16)pp_ld_s32(p + 0 /*.handle*/)), pp_ai(0), pp_ai(0));
                        pp_st_s32(p + 0 /*.handle*/, -1);
                    }
            }
        if (pp_ld_s8(0x8014A250u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 2056u + 1600 /*.active*/) == 0)
            {
                if (pp_ld_s8(0x80156994u) != 0 || pp_ld_s8(0x8014978Cu) >= 6)
                    {
                        if (pp_ld_s32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 336 /*.glow*/) != -1)
                            pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)(s16)pp_ld_s32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 336 /*.glow*/)), pp_ai(0), pp_ai(0));
                        pp_st_s32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 336 /*.glow*/, -1);
                    }
                for (i = 0; i < 4; i++)
                    {
                        p = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 0 /*.piece*/ + (u32)i * 84u;
                        if (pp_ld_s32(p + 0 /*.handle*/) != -1)
                            pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)(s16)pp_ld_s32(p + 0 /*.handle*/)), pp_ai(0), pp_ai(0));
                        pp_st_s32(p + 0 /*.handle*/, -1);
                    }
                goto done;
            }
        if (mode == 0)
            {
done:
                pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(obj), pp_ai(1));
                return;
            }
        pp_st_f32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 376 /*.pos*/ + 0 * 4u, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 952u + 8 /*.pos*/ + 0 * 4u));
        pp_st_f32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 376 /*.pos*/ + 1 * 4u, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 952u + 8 /*.pos*/ + 1 * 4u));
        pp_st_f32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 376 /*.pos*/ + 2 * 4u, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 952u + 8 /*.pos*/ + 2 * 4u));
        if (obj == 0)
            {
            }
        ({ u32 _t2 = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 396 /*.timer*/; pp_st_f32(_t2, pp_ld_f32(_t2) - pp_ld_f32(0x8002EB94u)); });
        if (pp_ld_f32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 396 /*.timer*/) <= 0.0f)
            {
                if (pp_ld_u8(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 389 /*.phase*/) == 0)
                    {
                        ({ u32 _t3 = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 388 /*.alpha*/; pp_st_u8(_t3, (u8)(pp_ld_u8(_t3) - 31)); });
                    }
                else
                    if (pp_ld_u8(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 389 /*.phase*/) == 1)
                        {
                            ({ u32 _t4 = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 388 /*.alpha*/; pp_st_u8(_t4, (u8)(pp_ld_u8(_t4) + 31)); });
                        }
                    else
                        if (pp_ld_u8(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 389 /*.phase*/) >= 2)
                            {
                                pp_st_s32(0x8011735Cu, pp_ld_s32(0x8011735Cu) * 1103515245 + 12345);
                                pp_st_u8(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 389 /*.phase*/, (u8)(pp_f2i_s32(((f32)((pp_ld_s32(0x8011735Cu) >> 16) & 32767) * 3.0f) / 32768.0f) * -1));
                                pp_st_u8(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 388 /*.alpha*/, 95);
                            }
                ({ u32 _t5 = 0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 389 /*.phase*/; u8 _o = pp_ld_u8(_t5); u8 _n = (u8)(_o + 1); pp_st_u8(_t5, _n); _o; });
                if (pp_ld_s16(0x8014A108u) < 4 && (pp_ld_s8(0x80156994u) != 0 || pp_ld_s8(0x8014978Cu) >= 6))
                    {
                        pp_st_u8(_fp + 16 + 0 * 1u, 255);
                        pp_st_u8(_fp + 16 + 1 * 1u, 255);
                        pp_st_u8(_fp + 16 + 2 * 1u, 255);
                        pp_st_u8(_fp + 16 + 3 * 1u, pp_ld_u8(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 388 /*.alpha*/));
                        pp_st_u32(0x8012E700u + (u32)(s16)pp_ld_s32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 336 /*.glow*/) * 68u + 60 /*.color*/, pp_ld_u32(_fp + 16));
                        if (pp_ld_f32(0x8012E700u + (u32)pp_ld_s32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 336 /*.glow*/) * 68u + 12 /*.glow*/) < 1.0f)
                            ({ u32 _t6 = 0x8012E700u + (u32)pp_ld_s32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 336 /*.glow*/) * 68u + 12 /*.glow*/; pp_st_f32(_t6, pp_ld_f32(_t6) + 0.05f); });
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
                        pp_st_f32(p + 40 /*.pos*/ + 2 * 4u, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 952u + 8 /*.pos*/ + 2 * 4u) + dz);
                        pp_st_f32(p + 40 /*.pos*/ + 1 * 4u, (pp_ld_f32(0x80152818u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 952u + 8 /*.pos*/ + 1 * 4u) + pp_ld_f32(p + 80 /*.height*/)) - 3.0f);
                        pp_st_f32(p + 80 /*.height*/, pp_ld_f32(p + 80 /*.height*/) + 0.2f);
                        pp_call_v(0x80090F44u, "fi", "mat3_rotate_x", 2, pp_af(pp_ld_f32(p + 68 /*.pitch*/)), pp_ai(p + 4 /*.mat*/));
                        pp_call_v(0x80090E9Cu, "fi", "mat3_rotate_y", 2, pp_af(pp_ld_f32(p + 60 /*.yaw*/)), pp_ai(p + 4 /*.mat*/));
                        pp_st_f32(p + 52 /*.scale*/, pp_ld_f32(p + 52 /*.scale*/) + pp_ld_f32(p + 56 /*.dscale*/));
                        pp_st_f32(p + 56 /*.dscale*/, pp_ld_f32(p + 56 /*.dscale*/) - 0.002f);
                        pp_st_f32(p + 60 /*.yaw*/, pp_ld_f32(p + 60 /*.yaw*/) + pp_ld_f32(p + 64 /*.dyaw*/));
                        pp_st_f32(p + 68 /*.pitch*/, pp_ld_f32(p + 68 /*.pitch*/) + pp_ld_f32(p + 72 /*.dpitch*/));
                        if (pp_ld_f32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 392 /*.life*/) < 0.2f)
                            {
                                pp_st_u8(_fp + 16 + 0 * 1u, 244);
                                pp_st_u8(_fp + 16 + 1 * 1u, 205);
                                pp_st_u8(_fp + 16 + 2 * 1u, 20);
                                pp_st_u8(_fp + 16 + 3 * 1u, pp_ld_u8(p + 76 /*.alpha*/));
                                if (pp_ld_u8(p + 77 /*.fade*/) < pp_ld_u8(p + 76 /*.alpha*/))
                                    pp_st_u8(p + 76 /*.alpha*/, (u8)(pp_ld_u8(p + 76 /*.alpha*/) - pp_ld_u8(p + 77 /*.fade*/)));
                                pp_st_u32(0x8012E700u + (u32)(s16)pp_ld_s32(p + 0 /*.handle*/) * 68u + 60 /*.color*/, pp_ld_u32(_fp + 16));
                            }
                    }
                pp_st_f32(0x80154660u + (u32)pp_ld_s16(obj + 8 /*.car*/) * 400u + 396 /*.timer*/, 0.0333333f);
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
