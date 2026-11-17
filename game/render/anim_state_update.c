/*
 * anim_state_update — per-frame update of one wheel visual of a car.
 *
 * v is the visual record (tire index, car slot, scene object id, accumulated
 * spin angle and its last update time). With op 0 it hides the scene object,
 * clears the callback and object id and returns. Otherwise it shows or hides
 * the object (visual_show_set, visual_part_show_set), takes the wheel height
 * from the suspension plus the tire radius and position from the car config
 * (clamped to 0..0.5, with random jitter when the surface code is 1), adds a
 * camera-shake term for the controlling player's front-left wheel, advances
 * the spin angle by angular velocity times elapsed time (a fixed step above
 * 64 rad/s), steers the front wheels, and for tire 0 picks the blurred or
 * sharp tire texture. It then builds the rotation, applies a per-car-type
 * scale and sets the scene node pose; translucency toggles node flag bit 31.
 *
 * ROM: 0x8008D93C (1840 bytes)
 */
#include "pp_rt.h"

void pp_anim_state_update(u32 v, s16 op);

/* anim_state_update @ 0x8008D93C */
void pp_anim_state_update(u32 v, s16 op)
{
    PP_FRAME(_fp, 64);
    {
        f32 spring;
        f32 spring2;
        f32 t;
        f32 vel;
        f32 lastpos;
        f32 scale;
        u32 car;
        u32 m;
        u32 config;
        s16 tire;
        s16 slot;
        s16 mph;
        s16 row;
        s16 index;
        s8 controller;
        s32 lucent;
        s32 show;
        s32 appearance;
        if (op == 0)
            {
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s16(v + 6 /*Visual.object*/)), pp_ai(1), pp_ai(15));
                pp_st_u32(v + 20 /*Visual.callback*/, 0);
                pp_st_s16(v + 6 /*Visual.object*/, -1);
                return;
            }
        slot = pp_ld_s16(v + 8 /*Visual.slot*/);
        tire = pp_ld_s16(v + 4 /*Visual.tire*/);
        m = 0x8014A250u + (u32)slot * 2056u;
        car = 0x80152818u + (u32)slot * 952u;
        spring = pp_ld_f32(m + 1484 /*Model2056.suspension*/ + (u32)tire * 4u);
        lucent = pp_ld_s8(0x80140418u) != 0;
        if (!lucent)
            lucent = (pp_ld_u32(car + 232 /*Car952.appearance*/) & 8) != 0;
        mph = (s16)(pp_ld_s16(car + 248 /*Car952.mph*/) >> 2);
        controller = pp_ld_s8(car + 860 /*Car952.controller*/);
        appearance = (s32)pp_ld_u32(car + 232 /*Car952.appearance*/);
        if (pp_ld_s8(m + 1996 /*Model2056.mode*/) == 2)
            row = (s16)(pp_ld_s16(m + 1990 /*Model2056.player*/) + 1);
        else
            row = 0;
        config = pp_ld_u32(0x80110D08u + pp_ld_u8(m + 8 /*Model2056.car_type*/) * 4u);
        show = (appearance & 16) == 0;
        if (show)
            show = pp_ld_s8(car + 863 /*Car952.hidden*/) == 0;
        if (!(s32)pp_call_i(0x8008B26Cu, "ii", "visual_show_set", 2, pp_ai((u32)show), pp_ai(v)))
            return;
        (s32)pp_call_i(0x8008D8D8u, "iii", "visual_part_show_set", 3, pp_ai(v), pp_ai((u32)(pp_ld_s8(car + 861 /*Car952.render_state*/) >= 2)), pp_ai((u32)(s32)controller));
        if (pp_ld_u16(m + 1564 /*Model2056.visual_code*/ + (u32)tire * 2u) == 1)
            {
                t = (f32)(mph >> 2) * pp_ld_f32(0x80123940u);
                if (t > pp_ld_f32(0x8012393Cu))
                    t = pp_ld_f32(0x8012393Cu);
                spring = spring + ((f32)(s32)pp_call_i(0x8008B2B4u, "", "rand", 0) * t) / 32768.0f;
            }
        if (spring < (f32)0)
            spring = (f32)0;
        else
            if (spring > 0.5f)
                spring = 0.5f;
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(config + 112 /*CarConfig.tire_position*/ + (u32)tire * 12u + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, (pp_ld_f32(pp_ld_u32(config + 96 /*CarConfig.radius*/ + (u32)tire * 4u)) + pp_ld_f32(config + 112 /*CarConfig.tire_position*/ + (u32)tire * 12u + 1 * 4u)) + spring);
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(config + 112 /*CarConfig.tire_position*/ + (u32)tire * 12u + 2 * 4u));
        if (controller >= 0 && pp_ld_s8(car + 861 /*Car952.render_state*/) == 1 && tire == 0)
            {
                t = (f32)(mph >> 2) * pp_ld_f32(0x80123944u);
                if (pp_ld_u16(m + 1564 /*Model2056.visual_code*/ + (u32)tire * 2u) == 1)
                    spring2 = (((f32)(s32)pp_call_i(0x8008B2B4u, "", "rand", 0) * 2.0f) / 32768.0f - 1.0f) * t;
                else
                    if (pp_ld_u16(m + 1564 /*Model2056.visual_code*/ + (u32)tire * 2u) == 8)
                        spring2 = (f32)0;
                    else
                        spring2 = ((((f32)(s32)pp_call_i(0x8008B2B4u, "", "rand", 0) * 2.0f) / 32768.0f - 1.0f) * t) * 0.25f;
                pp_st_f32(0x80150B70u + (u32)controller * 152u + 144 /*Control152.spring_save*/, pp_ld_f32(0x80150B70u + (u32)controller * 152u + 144 /*Control152.spring_save*/) * 0.75f + spring2);
            }
        vel = pp_ld_f32(m + 1080 /*Model2056.tires*/ + (u32)tire * 92u + 64 /*Tire92.angular_velocity*/);
        lastpos = pp_ld_f32(v + 12 /*Visual.angle*/);
        if (vel > 64.0f)
            lastpos = lastpos + pp_ld_f32(0x80123948u);
        else
            lastpos = lastpos + vel * (pp_ld_f32(0x801543CCu) - pp_ld_f32(v + 16 /*Visual.time*/));
        pp_st_f32(v + 12 /*Visual.angle*/, lastpos);
        pp_st_f32(v + 16 /*Visual.time*/, pp_ld_f32(0x801543CCu));
        pp_st_f32(_fp + 48 + 0 * 4u, -lastpos);
        pp_st_f32(_fp + 48 + 1 * 4u, tire < 2 ? -pp_ld_f32(m + 944 /*Model2056.steering*/) : (f32)0);
        pp_st_f32(_fp + 48 + 2 * 4u, (f32)0);
        if (tire == 0)
            {
                index = pp_ld_s8(m + 15 /*Model2056.body_type*/);
                if (vel > 64.0f)
                    {
                        if (!pp_ld_s8(0x80156994u) && pp_ld_s8(0x8015978Cu) >= 0 && pp_ld_s8(0x8015978Cu) < 6)
                            index = 0;
                        else
                            index = pp_ld_u8(0x80123264u + (u32)index * 1u);
                    }
                else
                    {
                        index = (s16)(index + 3);
                        if (!pp_ld_s8(0x80156994u) && pp_ld_s8(0x8015978Cu) >= 0 && pp_ld_s8(0x8015978Cu) < 6)
                            index = 16;
                    }
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)pp_ld_s16(v + 6 /*Visual.object*/)), pp_ai((u32)pp_ld_s32(0x80143F68u + (u32)index * 4u)), pp_ai((u32)-1));
            }
        pp_call_v(0x8008D764u, "ii", "euler_to_matrix", 2, pp_ai(_fp + 12), pp_ai(_fp + 48));
        if (tire >= 2)
            scale = pp_ld_f32(0x801113E0u + (u32)row * 52u + pp_ld_u8(m + 8 /*Model2056.car_type*/) * 4u);
        else
            scale = pp_ld_f32(0x801112DCu + (u32)row * 52u + pp_ld_u8(m + 8 /*Model2056.car_type*/) * 4u);
        if (scale != 1.0f)
            pp_call_v(0x8008B32Cu, "iif", "mat3_scale", 3, pp_ai(_fp + 12), pp_ai(_fp + 12), pp_af(scale));
        pp_call_v(0x8008D6FCu, "iii", "scene_node_pose_set", 3, pp_ai((u32)pp_ld_s16(v + 6 /*Visual.object*/)), pp_ai(_fp + 0), pp_ai(_fp + 12));
        if (lucent)
            ({ u32 _t1 = 0x8012E700u + (u32)pp_ld_s16(v + 6 /*Visual.object*/) * 68u + 0 /*Object68.flags*/; pp_st_u32(_t1, pp_ld_u32(_t1) ^ 2147483648u); });
        else
            ({ u32 _t2 = 0x8012E700u + (u32)pp_ld_s16(v + 6 /*Visual.object*/) * 68u + 0 /*Object68.flags*/; pp_st_u32(_t2, pp_ld_u32(_t2) & 2147483647u); });
    }
}

PPRet pp_thunk_anim_state_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_anim_state_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_anim_state_update = { "anim_state_update", 0x8008D93Cu, "ii", 'v', 32, pp_thunk_anim_state_update, 'g' };
