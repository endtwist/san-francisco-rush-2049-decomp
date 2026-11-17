/*
 * update_game_data — copies each in-game car's model state into its game
 * record.
 *
 * Stops the thread at 0x80034840 for the duration, runs game_reckon_all and
 * then, for each of the 6 cars that is in the game and whose record state
 * (+857) is below 2, copies time, position, velocity, acceleration and
 * orientation from the car model (0x8014A250, 0x808 bytes each) into the
 * record at 0x80152818 (952 bytes each). The model's +736 vector is moved to
 * the record and zeroed. Body roll and pitch are low-passed (0.6/0.4 and
 * 0.7/0.3) from the summed wheel forces through the body's curve table and
 * applied to a second orientation matrix, and the four tyre positions are
 * rotated by the orientation and offset by the position. For slot kinds 0
 * and 6 it also derives the in-tunnel flag from the most common wheel sound
 * flag, sets or clears the model's appearance bits (crash, wheel contact at
 * speed above 20, thump, collidable) and calls wheel_surface_flags_update.
 * Finally the appearance, collidable and data_valid fields are copied and
 * the collide time and state are managed. The thread is restarted at the end.
 *
 * ROM: 0x800E847C (2100 bytes)
 */
#include "pp_rt.h"

void pp_update_game_data(void);

void pp_update_game_data(void)
{
    PP_FRAME(_fp, 24);
    {
        s16 i;
        s16 j;
        s16 k;
        s16 l;
        s16 high_index;
        u32 m;
        u32 gc;
        u32 curve;
        f32 value;
        u16 snd_flags;
        f32 bound;
        pp_call_v(0x8000BD90u, "i", "osStopThread", 1, pp_ai(0x80034840u));
        pp_call_v(0x800D4EF4u, "f", "game_reckon_all", 1, pp_af(pp_ld_f32(0x801543CCu)));
        for (i = 0; i < 6; i++)
            {
                gc = 0x80152818u + (u32)i * 952u;
                if (!pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1992 /*Model.in_game*/) || pp_ld_s8(gc + 857 /*CarData.f359*/) >= 2)
                    {
                        continue;
                    }
                m = 0x8014A250u + (u32)i * 2056u;
                pp_st_u32(gc + 0 /*CarData.u0*/, pp_ld_u32(m + 1808 /*Model.u710*/));
                pp_st_f32(gc + 4 /*CarData.f4*/, pp_ld_f32(m + 1812 /*Model.f714*/));
                pp_st_f32(gc + 8 /*CarData.dr_pos*/ + 0 * 4u, pp_ld_f32(m + 1940 /*Model.pos*/ + 0 * 4u));
                pp_st_f32(gc + 8 /*CarData.dr_pos*/ + 1 * 4u, pp_ld_f32(m + 1940 /*Model.pos*/ + 1 * 4u));
                pp_st_f32(gc + 8 /*CarData.dr_pos*/ + 2 * 4u, pp_ld_f32(m + 1940 /*Model.pos*/ + 2 * 4u));
                pp_st_f32(gc + 872 /*CarData.f368*/ + 0 * 4u, pp_ld_f32(m + 736 /*Model.f2E0*/ + 0 * 4u));
                pp_st_f32(gc + 872 /*CarData.f368*/ + 1 * 4u, pp_ld_f32(m + 736 /*Model.f2E0*/ + 1 * 4u));
                pp_st_f32(gc + 872 /*CarData.f368*/ + 2 * 4u, pp_ld_f32(m + 736 /*Model.f2E0*/ + 2 * 4u));
                pp_st_f32(m + 736 /*Model.f2E0*/ + 0 * 4u, (f32)0);
                pp_st_f32(m + 736 /*Model.f2E0*/ + 1 * 4u, (f32)0);
                pp_st_f32(m + 736 /*Model.f2E0*/ + 2 * 4u, (f32)0);
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(m + 1952 /*Model.uvs*/), pp_ai(gc + 44 /*CarData.dr_uvs*/));
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(m + 1952 /*Model.uvs*/), pp_ai(gc + 80 /*CarData.uvs2*/));
                pp_st_f32(_fp + 8 + 0 * 4u, pp_ld_f32(m + 100 /*Model.force*/ + 0 * 12u + 0 * 4u) + pp_ld_f32(m + 100 /*Model.force*/ + 1 * 12u + 0 * 4u));
                pp_st_f32(_fp + 8 + 1 * 4u, pp_ld_f32(m + 100 /*Model.force*/ + 0 * 12u + 1 * 4u) + pp_ld_f32(m + 100 /*Model.force*/ + 1 * 12u + 1 * 4u));
                pp_st_f32(_fp + 8 + 2 * 4u, pp_ld_f32(m + 100 /*Model.force*/ + 0 * 12u + 2 * 4u) + pp_ld_f32(m + 100 /*Model.force*/ + 1 * 12u + 2 * 4u));
                pp_st_f32(_fp + 8 + 0 * 4u, pp_ld_f32(_fp + 8 + 0 * 4u) + pp_ld_f32(m + 100 /*Model.force*/ + 2 * 12u + 0 * 4u));
                pp_st_f32(_fp + 8 + 1 * 4u, pp_ld_f32(_fp + 8 + 1 * 4u) + pp_ld_f32(m + 100 /*Model.force*/ + 2 * 12u + 1 * 4u));
                pp_st_f32(_fp + 8 + 2 * 4u, pp_ld_f32(_fp + 8 + 2 * 4u) + pp_ld_f32(m + 100 /*Model.force*/ + 2 * 12u + 2 * 4u));
                pp_st_f32(_fp + 8 + 0 * 4u, pp_ld_f32(_fp + 8 + 0 * 4u) + pp_ld_f32(m + 100 /*Model.force*/ + 3 * 12u + 0 * 4u));
                pp_st_f32(_fp + 8 + 1 * 4u, pp_ld_f32(_fp + 8 + 1 * 4u) + pp_ld_f32(m + 100 /*Model.force*/ + 3 * 12u + 1 * 4u));
                pp_st_f32(_fp + 8 + 2 * 4u, pp_ld_f32(_fp + 8 + 2 * 4u) + pp_ld_f32(m + 100 /*Model.force*/ + 3 * 12u + 2 * 4u));
                curve = pp_ld_u32(0x80111560u + (u32)pp_ld_s8(0x8011156Cu + pp_ld_u8(m + 8 /*Model.body*/) * 1u) * 4u);
                value = pp_ld_f32(_fp + 8 + 2 * 4u) - pp_ld_f32(curve + 0 * 4u);
                if (value > 0.0f)
                    {
                        bound = pp_ld_f32(curve + 2 * 4u);
                        value = value * (bound / pp_ld_f32(curve + 1 * 4u));
                        if (bound < value)
                            {
                                value = bound;
                            }
                    }
                else
                    {
                        value = pp_ld_f32(_fp + 8 + 2 * 4u) - pp_ld_f32(curve + 3 * 4u);
                        if (value < 0.0f)
                            {
                                bound = pp_ld_f32(curve + 5 * 4u);
                                value = value * (-bound / pp_ld_f32(curve + 4 * 4u));
                                if (value < bound)
                                    {
                                        value = bound;
                                    }
                            }
                        else
                            {
                                value = 0.0f;
                            }
                    }
                pp_st_f32(gc + 224 /*CarData.roll*/, pp_ld_f32(gc + 224 /*CarData.roll*/) * 0.6f + 0.4f * value);
                pp_call_v(0x80090F44u, "fi", "mat3_rotate_x", 2, pp_af(pp_ld_f32(gc + 224 /*CarData.roll*/)), pp_ai(gc + 80 /*CarData.uvs2*/));
                bound = pp_ld_f32(curve + 6 * 4u);
                value = pp_ld_f32(_fp + 8 + 0 * 4u) - bound;
                if (value > 0.0f)
                    {
                        bound = pp_ld_f32(curve + 8 * 4u);
                        value = value * (-bound / pp_ld_f32(curve + 7 * 4u));
                        if (bound < value)
                            {
                                value = bound;
                            }
                    }
                else
                    {
                        value = pp_ld_f32(_fp + 8 + 0 * 4u) + bound;
                        if (value < 0.0f)
                            {
                                bound = -pp_ld_f32(curve + 8 * 4u);
                                value = value * (bound / pp_ld_f32(curve + 7 * 4u));
                                if (value < bound)
                                    {
                                        value = bound;
                                    }
                            }
                        else
                            {
                                value = 0.0f;
                            }
                    }
                pp_st_f32(gc + 228 /*CarData.pitch*/, pp_ld_f32(gc + 228 /*CarData.pitch*/) * 0.7f + 0.3f * value);
                pp_call_v(0x8009EA68u, "fi", "mat3_rotate_z", 2, pp_af(pp_ld_f32(gc + 228 /*CarData.pitch*/)), pp_ai(gc + 80 /*CarData.uvs2*/));
                for (j = 0; j < 4; j++)
                    {
                        pp_st_f32(gc + 176 /*CarData.TIRER*/ + (u32)j * 12u + 0 * 4u, pp_ld_f32(pp_ld_u32(m + 0 /*Model.tires*/) + 112 /*TireData.tirer*/ + (u32)j * 12u + 0 * 4u));
                        pp_st_f32(gc + 176 /*CarData.TIRER*/ + (u32)j * 12u + 1 * 4u, pp_ld_f32(pp_ld_u32(m + 0 /*Model.tires*/) + 112 /*TireData.tirer*/ + (u32)j * 12u + 1 * 4u));
                        pp_st_f32(gc + 176 /*CarData.TIRER*/ + (u32)j * 12u + 2 * 4u, pp_ld_f32(pp_ld_u32(m + 0 /*Model.tires*/) + 112 /*TireData.tirer*/ + (u32)j * 12u + 2 * 4u));
                        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(pp_ld_u32(m + 0 /*Model.tires*/) + 112 /*TireData.tirer*/ + (u32)j * 12u), pp_ai(gc + 116 /*CarData.dr_tirepos*/ + (u32)j * 12u), pp_ai(gc + 44 /*CarData.dr_uvs*/));
                        pp_st_f32(gc + 116 /*CarData.dr_tirepos*/ + (u32)j * 12u + 0 * 4u, pp_ld_f32(gc + 116 /*CarData.dr_tirepos*/ + (u32)j * 12u + 0 * 4u) + pp_ld_f32(gc + 8 /*CarData.dr_pos*/ + 0 * 4u));
                        pp_st_f32(gc + 116 /*CarData.dr_tirepos*/ + (u32)j * 12u + 1 * 4u, pp_ld_f32(gc + 116 /*CarData.dr_tirepos*/ + (u32)j * 12u + 1 * 4u) + pp_ld_f32(gc + 8 /*CarData.dr_pos*/ + 1 * 4u));
                        pp_st_f32(gc + 116 /*CarData.dr_tirepos*/ + (u32)j * 12u + 2 * 4u, pp_ld_f32(gc + 116 /*CarData.dr_tirepos*/ + (u32)j * 12u + 2 * 4u) + pp_ld_f32(gc + 8 /*CarData.dr_pos*/ + 2 * 4u));
                    }
                pp_st_f32(gc + 20 /*CarData.dr_acc*/ + 0 * 4u, pp_ld_f32(m + 1928 /*Model.acc*/ + 0 * 4u));
                pp_st_f32(gc + 20 /*CarData.dr_acc*/ + 1 * 4u, pp_ld_f32(m + 1928 /*Model.acc*/ + 1 * 4u));
                pp_st_f32(gc + 20 /*CarData.dr_acc*/ + 2 * 4u, pp_ld_f32(m + 1928 /*Model.acc*/ + 2 * 4u));
                pp_st_f32(gc + 32 /*CarData.dr_vel*/ + 0 * 4u, pp_ld_f32(m + 1916 /*Model.vel*/ + 0 * 4u));
                pp_st_f32(gc + 32 /*CarData.dr_vel*/ + 1 * 4u, pp_ld_f32(m + 1916 /*Model.vel*/ + 1 * 4u));
                pp_st_f32(gc + 32 /*CarData.dr_vel*/ + 2 * 4u, pp_ld_f32(m + 1916 /*Model.vel*/ + 2 * 4u));
                if (pp_ld_u8(0x80153E88u + (u32)i * 8u + 7 /*Slot.b7*/) == 0 || pp_ld_u8(0x80153E88u + (u32)i * 8u + 7 /*Slot.b7*/) == 6)
                    {
                        high_index = 0;
                        for (k = 0; k < 4; k++)
                            {
                                pp_st_u16(gc + 836 /*CarData.sound_flags*/ + (u32)k * 2u, pp_ld_u16(m + 1580 /*Model.sound_flags*/ + (u32)k * 2u));
                                pp_st_s16(_fp + 0 + (u32)k * 2u, 0);
                                if (pp_ld_u16(m + 1564 /*Model.sviscode*/ + (u32)k * 2u) != 8 || pp_ld_u16(m + 1580 /*Model.sound_flags*/ + (u32)k * 2u) != 0)
                                    {
                                        for (l = (s16)(k + 1); l < 4; l++)
                                            {
                                                if (pp_ld_u16(m + 1580 /*Model.sound_flags*/ + (u32)k * 2u) == pp_ld_u16(m + 1580 /*Model.sound_flags*/ + (u32)l * 2u))
                                                    {
                                                        pp_st_s16(_fp + 0 + (u32)k * 2u, (s16)(pp_ld_s16(_fp + 0 + (u32)k * 2u) + 1));
                                                    }
                                            }
                                    }
                                if (pp_ld_s16(_fp + 0 + (u32)k * 2u) >= pp_ld_s16(_fp + 0 + (u32)high_index * 2u))
                                    {
                                        high_index = k;
                                        snd_flags = pp_ld_u16(m + 1580 /*Model.sound_flags*/ + (u32)k * 2u);
                                    }
                            }
                        pp_st_u8(gc + 858 /*CarData.in_tunnel*/, (u8)((snd_flags & 256) >> 8));
                        if (pp_ld_f32(m + 980 /*Model.crashflag*/) != 0.0f)
                            {
                                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) | 4096);
                            }
                        else
                            {
                                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) & (u32)~4096);
                            }
                        if (pp_ld_f32(m + 1008 /*Model.magvel*/) > 2.0e1f && pp_ld_f32(m + 192 /*Model.bodyforce*/ + 0 * 12u + 1 * 4u) != 0.0f)
                            {
                                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) | 128);
                            }
                        else
                            {
                                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) & (u32)~128);
                            }
                        if (pp_ld_f32(m + 1008 /*Model.magvel*/) > 2.0e1f && pp_ld_f32(m + 192 /*Model.bodyforce*/ + 2 * 12u + 1 * 4u) != 0.0f)
                            {
                                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) | 16384);
                            }
                        else
                            {
                                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) & (u32)~16384);
                            }
                        if (pp_ld_f32(m + 1008 /*Model.magvel*/) > 2.0e1f && pp_ld_f32(m + 192 /*Model.bodyforce*/ + 1 * 12u + 1 * 4u) != 0.0f)
                            {
                                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) | 256);
                            }
                        else
                            {
                                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) & (u32)~256);
                            }
                        if (pp_ld_f32(m + 1008 /*Model.magvel*/) > 2.0e1f && pp_ld_f32(m + 192 /*Model.bodyforce*/ + 3 * 12u + 1 * 4u) != 0.0f)
                            {
                                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) | 8192);
                            }
                        else
                            {
                                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) & (u32)~8192);
                            }
                        if (pp_ld_s8(m + 1602 /*Model.thumpflag*/) > 2)
                            {
                                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) | 2048);
                            }
                        else
                            if (pp_ld_s8(m + 1602 /*Model.thumpflag*/) == 0)
                                {
                                    pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) & (u32)~2048);
                                }
                        if (pp_ld_s8(gc + 777 /*CarData.collidable*/) && !pp_ld_s8(m + 2027 /*Model.collidable*/))
                            {
                                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) & (u32)~8);
                            }
                        else
                            if (!pp_ld_s8(gc + 777 /*CarData.collidable*/) && pp_ld_s8(m + 2027 /*Model.collidable*/))
                                {
                                    pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) | 8);
                                }
                        pp_call_v(0x800E7FA0u, "i", "wheel_surface_flags_update", 1, pp_ai((u32)i));
                        pp_st_f32(gc + 164 /*CarData.V*/ + 0 * 4u, pp_ld_f32(m + 64 /*Model.V*/ + 0 * 4u));
                        pp_st_f32(gc + 164 /*CarData.V*/ + 1 * 4u, pp_ld_f32(m + 64 /*Model.V*/ + 1 * 4u));
                        pp_st_f32(gc + 164 /*CarData.V*/ + 2 * 4u, pp_ld_f32(m + 64 /*Model.V*/ + 2 * 4u));
                        pp_st_s16(gc + 248 /*CarData.mph*/, pp_ld_s16(m + 1880 /*Model.mph*/));
                    }
                pp_st_u32(gc + 232 /*CarData.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/));
                pp_st_u32(m + 2004 /*Model.appearance*/, pp_ld_u32(m + 2004 /*Model.appearance*/) & (u32)~1048576);
                pp_st_s8(gc + 776 /*CarData.f308*/, pp_ld_s8(m + 2026 /*Model.f7EA*/));
                pp_st_s8(gc + 777 /*CarData.collidable*/, pp_ld_s8(m + 2027 /*Model.collidable*/));
                if (pp_ld_s8(gc + 777 /*CarData.collidable*/) == 0 && pp_ld_f32(gc + 780 /*CarData.collide_time*/) == 0.0f)
                    {
                        pp_st_s8(gc + 785 /*CarData.collide_count*/, -1);
                        pp_st_s8(gc + 784 /*CarData.collide_state*/, -1);
                        pp_st_f32(gc + 780 /*CarData.collide_time*/, pp_ld_f32(m + 1812 /*Model.f714*/));
                    }
                if (pp_ld_s8(gc + 777 /*CarData.collidable*/) == 1)
                    {
                        pp_st_f32(gc + 780 /*CarData.collide_time*/, 0.0f);
                    }
                pp_st_s8(gc + 236 /*CarData.data_valid*/, pp_ld_s8(m + 2013 /*Model.data_valid*/));
            }
        pp_call_v(0x80007080u, "i", "osStartThread", 1, pp_ai(0x80034840u));
    }
}

PPRet pp_thunk_update_game_data(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_update_game_data();
    return r;
}
const PPPortInfo pp_info_update_game_data = { "update_game_data", 0x800E847Cu, "", 'v', 32, pp_thunk_update_game_data, 'g' };
