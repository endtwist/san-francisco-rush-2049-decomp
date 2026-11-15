/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : anim_state_update   ROM addr : 0x8008D93C   size: 1840 bytes
 *   source   : src/blob/groups/codex_visual_tire_module_20261002/anim_tire_donor.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/anim_state_update.c. */
#include "pp_rt.h"

void pp_anim_state_update(u32 v, s16 op);

/* anim_state_update @ 0x8008D93C: mechanically ported by port.py */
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
        if ((((s32)(op)) == 0))
            {
                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s16((v + 6 /*Visual.object*/)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
                pp_st_u32((v + 20 /*Visual.callback*/), ((u32)(0)));
                pp_st_s16((v + 6 /*Visual.object*/), ((s16)((-1))));
                return;
            }
        (slot = (s16)(pp_ld_s16((v + 8 /*Visual.slot*/))));
        (tire = (s16)(pp_ld_s16((v + 4 /*Visual.tire*/))));
        (m = (u32)((0x8014A250u + (u32)(slot) * 2056u)));
        (car = (u32)((0x80152818u + (u32)(slot) * 952u)));
        (spring = (f32)(pp_ld_f32(((m + 1484 /*Model2056.suspension*/) + (u32)(tire) * 4u))));
        (lucent = (s32)((((s32)(pp_ld_s8(0x80140418u))) != 0)));
        if ((!lucent))
            (lucent = (s32)((((pp_ld_u32((car + 232 /*Car952.appearance*/)) & ((u32)(8)))) != ((u32)(0)))));
        (mph = (s16)(((s16)((((s32)(pp_ld_s16((car + 248 /*Car952.mph*/)))) >> 2)))));
        (controller = (s8)(pp_ld_s8((car + 860 /*Car952.controller*/))));
        (appearance = (s32)(((s32)(pp_ld_u32((car + 232 /*Car952.appearance*/))))));
        if ((((s32)(pp_ld_s8((m + 1996 /*Model2056.mode*/)))) == 2))
            (row = (s16)(((s16)((((s32)(pp_ld_s16((m + 1990 /*Model2056.player*/)))) + 1)))));
        else
            (row = (s16)(((s16)(0))));
        (config = (u32)(pp_ld_u32((0x80110D08u + (u32)(pp_ld_u8((m + 8 /*Model2056.car_type*/))) * 4u))));
        (show = (s32)((((appearance & 16)) == 0)));
        if (show)
            (show = (s32)((((s32)(pp_ld_s8((car + 863 /*Car952.hidden*/)))) == 0)));
        if ((!((s32)pp_call_i(0x8008B26Cu, "ii", "model_bounds_calc", 2, pp_ai((u32)(show)), pp_ai((u32)(v))))))
            return;
        ((s32)pp_call_i(0x8008D8D8u, "iii", "matrix_scale_apply", 3, pp_ai((u32)(v)), pp_ai((u32)((((s32)(pp_ld_s8((car + 861 /*Car952.render_state*/)))) >= 2))), pp_ai((u32)(((s32)(controller))))));
        if ((((s32)(pp_ld_u16(((m + 1564 /*Model2056.visual_code*/) + (u32)(tire) * 2u)))) == 1))
            {
                (t = (f32)((((f32)(((((s32)(mph)) >> 2)))) * pp_ld_f32(0x80123940u))));
                if ((t > pp_ld_f32(0x8012393Cu)))
                    (t = (f32)(pp_ld_f32(0x8012393Cu)));
                (spring = (f32)((f32)spring + (f32)((((((f32)(((s32)pp_call_i(0x8008B2B4u, "", "func_8008B2B4", 0)))) * t) / 0x1.0000000000000p+15f)))));
            }
        if ((spring < ((f32)(0))))
            (spring = (f32)(((f32)(0))));
        else
            if ((spring > 0x1.0000000000000p-1f))
                (spring = (f32)(0x1.0000000000000p-1f));
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), pp_ld_f32((((config + 112 /*CarConfig.tire_position*/) + (u32)(tire) * 12u) + (u32)(0) * 4u)));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), ((pp_ld_f32(pp_ld_u32(((config + 96 /*CarConfig.radius*/) + (u32)(tire) * 4u))) + pp_ld_f32((((config + 112 /*CarConfig.tire_position*/) + (u32)(tire) * 12u) + (u32)(1) * 4u))) + spring));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), pp_ld_f32((((config + 112 /*CarConfig.tire_position*/) + (u32)(tire) * 12u) + (u32)(2) * 4u)));
        if ((((((s32)(controller)) >= 0) && (((s32)(pp_ld_s8((car + 861 /*Car952.render_state*/)))) == 1)) && (((s32)(tire)) == 0)))
            {
                (t = (f32)((((f32)(((((s32)(mph)) >> 2)))) * pp_ld_f32(0x80123944u))));
                if ((((s32)(pp_ld_u16(((m + 1564 /*Model2056.visual_code*/) + (u32)(tire) * 2u)))) == 1))
                    (spring2 = (f32)(((((((((f32)(((s32)pp_call_i(0x8008B2B4u, "", "func_8008B2B4", 0)))) * (0x1.0000000000000p+1f)) / 0x1.0000000000000p+15f)) - 0x1.0000000000000p+0f)) * t)));
                else
                    if ((((s32)(pp_ld_u16(((m + 1564 /*Model2056.visual_code*/) + (u32)(tire) * 2u)))) == 8))
                        (spring2 = (f32)(((f32)(0))));
                    else
                        (spring2 = (f32)((((((((((f32)(((s32)pp_call_i(0x8008B2B4u, "", "func_8008B2B4", 0)))) * (0x1.0000000000000p+1f)) / 0x1.0000000000000p+15f)) - 0x1.0000000000000p+0f)) * t) * 0x1.0000000000000p-2f)));
                pp_st_f32(((0x80150B70u + (u32)(controller) * 152u) + 144 /*Control152.spring_save*/), ((pp_ld_f32(((0x80150B70u + (u32)(controller) * 152u) + 144 /*Control152.spring_save*/)) * 0x1.8000000000000p-1f) + spring2));
            }
        (vel = (f32)(pp_ld_f32((((m + 1080 /*Model2056.tires*/) + (u32)(tire) * 92u) + 64 /*Tire92.angular_velocity*/))));
        (lastpos = (f32)(pp_ld_f32((v + 12 /*Visual.angle*/))));
        if ((vel > 0x1.0000000000000p+6f))
            (lastpos = (f32)((f32)lastpos + (f32)(pp_ld_f32(0x80123948u))));
        else
            (lastpos = (f32)((f32)lastpos + (f32)((vel * ((pp_ld_f32(0x801543CCu) - pp_ld_f32((v + 16 /*Visual.time*/))))))));
        pp_st_f32((v + 12 /*Visual.angle*/), lastpos);
        pp_st_f32((v + 16 /*Visual.time*/), pp_ld_f32(0x801543CCu));
        pp_st_f32(((_fp + 48) + (u32)(0) * 4u), (-lastpos));
        pp_st_f32(((_fp + 48) + (u32)(1) * 4u), (((((s32)(tire)) < 2)) ? (-pp_ld_f32((m + 944 /*Model2056.steering*/))) : ((f32)(0))));
        pp_st_f32(((_fp + 48) + (u32)(2) * 4u), ((f32)(0)));
        if ((((s32)(tire)) == 0))
            {
                (index = (s16)(((s16)(pp_ld_s8((m + 15 /*Model2056.body_type*/))))));
                if ((vel > 0x1.0000000000000p+6f))
                    {
                        if ((((!pp_ld_s8(0x80156994u)) && (((s32)(pp_ld_s8(0x8015978Cu))) >= 0)) && (((s32)(pp_ld_s8(0x8015978Cu))) < 6)))
                            (index = (s16)(((s16)(0))));
                        else
                            (index = (s16)(((s16)(pp_ld_u8((0x80123264u + (u32)(index) * 1u))))));
                    }
                else
                    {
                        (index = (s16)((s32)index + (s32)(3)));
                        if ((((!pp_ld_s8(0x80156994u)) && (((s32)(pp_ld_s8(0x8015978Cu))) >= 0)) && (((s32)(pp_ld_s8(0x8015978Cu))) < 6)))
                            (index = (s16)(((s16)(16))));
                    }
                pp_call_v(0x8008D870u, "iii", "func_8008D870", 3, pp_ai((u32)(pp_ld_s16((v + 6 /*Visual.object*/)))), pp_ai((u32)(pp_ld_s32((0x80143F68u + (u32)(index) * 4u)))), pp_ai((u32)((-1))));
            }
        pp_call_v(0x8008D764u, "ii", "euler_to_matrix", 2, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 48))));
        if ((((s32)(tire)) >= 2))
            (scale = (f32)(pp_ld_f32(((0x801113E0u + (u32)(row) * 52u) + (u32)(pp_ld_u8((m + 8 /*Model2056.car_type*/))) * 4u))));
        else
            (scale = (f32)(pp_ld_f32(((0x801112DCu + (u32)(row) * 52u) + (u32)(pp_ld_u8((m + 8 /*Model2056.car_type*/))) * 4u))));
        if ((scale != 0x1.0000000000000p+0f))
            pp_call_v(0x8008B32Cu, "iif", "func_8008B32C", 3, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 12))), pp_af(scale));
        pp_call_v(0x8008D6FCu, "iii", "func_8008D6FC", 3, pp_ai((u32)(pp_ld_s16((v + 6 /*Visual.object*/)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))));
        if (lucent)
            ({ u32 _t1 = ((0x8012E700u + (u32)(pp_ld_s16((v + 6 /*Visual.object*/))) * 68u) + 0 /*Object68.flags*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) ^ (u32)(2147483648u))); });
        else
            ({ u32 _t2 = ((0x8012E700u + (u32)(pp_ld_s16((v + 6 /*Visual.object*/))) * 68u) + 0 /*Object68.flags*/); pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) & (u32)(2147483647u))); });
    }
}

PPRet pp_thunk_anim_state_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_anim_state_update((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_anim_state_update = { "anim_state_update", 0x8008D93Cu, "ii", 'v', 32, pp_thunk_anim_state_update, 'g' };
