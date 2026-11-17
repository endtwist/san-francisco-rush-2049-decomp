/*
 * car_visuals_update — update callback of a car's trail effect object (op 0 hides it).
 *
 * v is the 24-byte visual slot (callback set by car_trail_slot_init). With
 * op 0 it hides the scene object and clears the callback and object id.
 * Otherwise, while the car's model state (s16 +0x3F8) is nonzero it shows the
 * object, plays sound 61 for the car (kept in model +0x3FC), and scales the
 * object up in six steps (index 0..6, one step per timer interval from
 * 0x801239F4); when the state returns to zero it steps back down to nothing,
 * frees the sound and clears the flags. While active it also poses the object
 * from the car's pose angle and, in a one-player game (s16 0x8014A108 == 1),
 * calls entity_spawn_init 0x8008EA10 for the car. Visibility and translucency
 * follow the car flags (0x10 hides, 0x08 makes translucent).
 *
 * ROM: 0x800924F4 (1676 bytes)
 */
#include "pp_rt.h"

void pp_car_visuals_update(u32 v, s16 op);

/* buffer_swap @ 0x800924F4 */
void pp_car_visuals_update(u32 v, s16 op)
{
    PP_FRAME(_fp, 48);
    {
        s16 slot;
        s32 reverse;
        s32 lucent;
        s32 hulk;
        f32 sign;
        s32 handle;
        u32 model;
        u32 car;
        slot = pp_ld_s16(v + 8 /*B137Visual24.slot*/);
        if (op == 0)
            {
                if (pp_ld_s16(v + 6 /*B137Visual24.object*/) >= 0)
                    pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s16(v + 6 /*B137Visual24.object*/)), pp_ai(0), pp_ai(15));
                pp_st_u32(v + 20 /*B137Visual24.callback*/, 0);
                pp_st_s16(v + 6 /*B137Visual24.object*/, -1);
                return;
            }
        reverse = (pp_ld_u32(v + 12 /*B137Visual24.flags*/) & 1) != 0;
        sign = reverse ? 1.0f : -1.0f;
        model = 0x8014A250u + (u32)slot * 2056u;
        pp_st_f32(_fp + 0 + 0 * 4u, sign * pp_ld_f32(0x8011B4B4u + pp_ld_u8(model + 8 /*B137Model2056.type*/) * 12u + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(0x8011B4B4u + pp_ld_u8(model + 8 /*B137Model2056.type*/) * 12u + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, 0.0f);
        if (pp_ld_s16(model + 1016 /*B137Model2056.state*/) == 0 || pp_ld_s8(0x8013FECBu) != 0)
            {
                if (pp_ld_u32(v + 12 /*B137Visual24.flags*/) & 16)
                    {
                        pp_st_u32(v + 12 /*B137Visual24.flags*/, pp_ld_u32(v + 12 /*B137Visual24.flags*/) & (u32)~256);
                        pp_st_u32(v + 12 /*B137Visual24.flags*/, pp_ld_u32(v + 12 /*B137Visual24.flags*/) | 4608);
                        if (pp_ld_s32(model + 1020 /*B137Model2056.sound*/) == -1)
                            {
                                handle = (s32)pp_call_i(0x80092360u, "iiii", "snd_play", 4, pp_ai(61), pp_ai((u32)pp_ld_s16(model + 1990 /*B137Model2056.player*/)), pp_ai(2), pp_ai(2));
                                pp_st_s32(model + 1020 /*B137Model2056.sound*/, handle);
                                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
                                pp_call_v(0x80091CA4u, "iffff", "snd_params_set", 5, pp_ai((u32)handle), pp_af(-2.0f), pp_af(-2.0f), pp_af(-2.0f), pp_af(0.75f));
                                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
                                pp_call_v(0x80091E5Cu, "if", "snd_volume_set", 2, pp_ai((u32)pp_ld_s32(model + 1020 /*B137Model2056.sound*/)), pp_af(0.5f));
                            }
                    }
                else
                    if (!(pp_ld_u32(v + 12 /*B137Visual24.flags*/) & 4096))
                        {
                            pp_call_v(0x80092484u, "ii", "car_vis_flag_clear", 2, pp_ai((u32)slot), pp_ai((u32)(s16)reverse));
                            pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s16(v + 6 /*B137Visual24.object*/)), pp_ai(0), pp_ai(15));
                            return;
                        }
            }
        if (pp_ld_s16(model + 1016 /*B137Model2056.state*/) != 0 && !(pp_ld_u32(v + 12 /*B137Visual24.flags*/) & 16))
            {
                pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s16(v + 6 /*B137Visual24.object*/)), pp_ai(0), pp_ai(15));
                pp_st_u32(v + 12 /*B137Visual24.flags*/, pp_ld_u32(v + 12 /*B137Visual24.flags*/) | 4368);
                pp_st_s16(v + 4 /*B137Visual24.index*/, 0);
                pp_st_f32(v + 16 /*B137Visual24.time*/, pp_ld_f32(0x801543CCu) + pp_ld_f32(0x801239F0u));
                if (pp_ld_s32(model + 1020 /*B137Model2056.sound*/) == -1)
                    {
                        handle = (s32)pp_call_i(0x80092360u, "iiii", "snd_play", 4, pp_ai(61), pp_ai((u32)pp_ld_s16(model + 1990 /*B137Model2056.player*/)), pp_ai(2), pp_ai(2));
                        pp_st_s32(model + 1020 /*B137Model2056.sound*/, handle);
                        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
                        pp_call_v(0x80091CA4u, "iffff", "snd_params_set", 5, pp_ai((u32)handle), pp_af(-2.0f), pp_af(-2.0f), pp_af(-2.0f), pp_af(0.75f));
                        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
                        pp_call_v(0x80091E5Cu, "if", "snd_volume_set", 2, pp_ai((u32)pp_ld_s32(model + 1020 /*B137Model2056.sound*/)), pp_af(0.5f));
                    }
            }
        if (pp_ld_u32(v + 12 /*B137Visual24.flags*/) & 4096)
            {
                if (pp_ld_u32(v + 12 /*B137Visual24.flags*/) & 256)
                    {
grow:
                        if (pp_ld_f32(v + 16 /*B137Visual24.time*/) < pp_ld_f32(0x801543CCu))
                            {
                                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) * ((f32)pp_ld_s16(v + 4 /*B137Visual24.index*/) / 6.0f));
                                pp_call_v(0x8008D6FCu, "iii", "scene_node_pose_set", 3, pp_ai((u32)pp_ld_s16(v + 6 /*B137Visual24.object*/)), pp_ai(_fp + 0), pp_ai(0));
                                pp_st_s16(v + 4 /*B137Visual24.index*/, (s16)(pp_ld_s16(v + 4 /*B137Visual24.index*/) + 1));
                                pp_st_f32(v + 16 /*B137Visual24.time*/, pp_ld_f32(0x801543CCu) + pp_ld_f32(0x801239F4u));
                                if (pp_ld_s16(v + 4 /*B137Visual24.index*/) == 6)
                                    {
                                        pp_st_u32(v + 12 /*B137Visual24.flags*/, pp_ld_u32(v + 12 /*B137Visual24.flags*/) & (u32)~4352);
                                        if (pp_ld_s32(model + 1020 /*B137Model2056.sound*/) != -1)
                                            {
                                                pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32(model + 1020 /*B137Model2056.sound*/)));
                                                pp_st_s32(model + 1020 /*B137Model2056.sound*/, -1);
                                            }
                                    }
                            }
                    }
                else
                    if (pp_ld_u32(v + 12 /*B137Visual24.flags*/) & 512)
                        {
                            if (pp_ld_s16(model + 1016 /*B137Model2056.state*/) != 0 && pp_ld_s8(0x8013FECBu) == 0)
                                {
                                    pp_st_u32(v + 12 /*B137Visual24.flags*/, pp_ld_u32(v + 12 /*B137Visual24.flags*/) & (u32)~512);
                                    pp_st_u32(v + 12 /*B137Visual24.flags*/, pp_ld_u32(v + 12 /*B137Visual24.flags*/) | 256);
                                    goto grow;
                                }
                            if (pp_ld_f32(v + 16 /*B137Visual24.time*/) < pp_ld_f32(0x801543CCu))
                                {
                                    pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) * ((f32)pp_ld_s16(v + 4 /*B137Visual24.index*/) / 6.0f));
                                    pp_call_v(0x8008D6FCu, "iii", "scene_node_pose_set", 3, pp_ai((u32)pp_ld_s16(v + 6 /*B137Visual24.object*/)), pp_ai(_fp + 0), pp_ai(0));
                                    pp_st_s16(v + 4 /*B137Visual24.index*/, (s16)(pp_ld_s16(v + 4 /*B137Visual24.index*/) - 1));
                                    pp_st_f32(v + 16 /*B137Visual24.time*/, pp_ld_f32(0x801543CCu) + pp_ld_f32(0x801239F8u));
                                    if (pp_ld_s16(v + 4 /*B137Visual24.index*/) == -1)
                                        {
                                            pp_st_u32(v + 12 /*B137Visual24.flags*/, pp_ld_u32(v + 12 /*B137Visual24.flags*/) & (u32)~4624);
                                            if (pp_ld_s32(model + 1020 /*B137Model2056.sound*/) != -1)
                                                {
                                                    pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32(model + 1020 /*B137Model2056.sound*/)));
                                                    pp_st_s32(model + 1020 /*B137Model2056.sound*/, -1);
                                                }
                                        }
                                }
                        }
            }
        if (pp_ld_u32(v + 12 /*B137Visual24.flags*/) & 16)
            {
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(0x8011418Cu), pp_ai(_fp + 12));
                pp_call_v(0x80090F44u, "fi", "mat3_rotate_x", 2, pp_af(pp_ld_f32(pp_ld_u32(0x80152818u + (u32)slot * 952u + 896 /*B137Car952.pose*/) + 20 /*B137Pose.angle*/) * pp_ld_f32(0x801239FCu)), pp_ai(_fp + 12));
                pp_call_v(0x8008D6FCu, "iii", "scene_node_pose_set", 3, pp_ai((u32)pp_ld_s16(v + 6 /*B137Visual24.object*/)), pp_ai(0), pp_ai(_fp + 12));
                if (pp_ld_s16(0x8014A108u) == 1)
                    pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)slot), pp_ai((u32)(reverse ? 7 : 6)), pp_ai(0), pp_ai(_fp + 0));
            }
        car = 0x80152818u + (u32)slot * 952u;
        hulk = (pp_ld_u32(car + 232 /*B137Car952.flags*/) & 16) != 0;
        lucent = pp_ld_s8(0x80140418u) != 0 || (pp_ld_u32(car + 232 /*B137Car952.flags*/) & 8) != 0;
        if ((s32)pp_call_i(0x8008B26Cu, "ii", "visual_show_set", 2, pp_ai((u32)(!hulk && !pp_ld_s8(car + 863 /*B137Car952.hidden*/))), pp_ai(v)))
            {
                (s32)pp_call_i(0x8008D8D8u, "iii", "visual_part_show_set", 3, pp_ai(v), pp_ai((u32)(pp_ld_s8(car + 861 /*B137Car952.quality*/) >= 2)), pp_ai((u32)(s32)pp_ld_s8(car + 860 /*B137Car952.part*/)));
                if (lucent)
                    ({ u32 _t12 = 0x8012E700u + (u32)pp_ld_s16(v + 6 /*B137Visual24.object*/) * 68u + 0 /*B137Object68.flags*/; pp_st_u32(_t12, pp_ld_u32(_t12) ^ 2147483648u); });
                else
                    ({ u32 _t13 = 0x8012E700u + (u32)pp_ld_s16(v + 6 /*B137Visual24.object*/) * 68u + 0 /*B137Object68.flags*/; pp_st_u32(_t13, pp_ld_u32(_t13) & 2147483647); });
            }
    }
}

PPRet pp_thunk_car_visuals_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_visuals_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_visuals_update = { "car_visuals_update", 0x800924F4u, "ii", 'v', 32, pp_thunk_car_visuals_update, 'g' };
