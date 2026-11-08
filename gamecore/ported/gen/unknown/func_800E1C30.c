/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E1C30
 *   ROM addr : 0x800E1C30   size: 848 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E1C30.c (byte-matched; lock src/blob/func_800E1C30.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E1C30.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E1C30(u32 m);

/* func_800E1C30 @ 0x800E1C30: mechanically ported by port.py */
void pp_func_800E1C30(u32 m)
{
    PP_FRAME(_fp, 16);
    {
        f32 temp;
        f32 blend;
        s32 row;
        if (pp_ld_s8((m + 1449 /*Model2056.no_thrust*/)))
            {
                (temp = (f32)((((pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(2) * 12u) + (u32)(2) * 4u)) + pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(3) * 12u) + (u32)(2) * 4u)))) * ((f32)(0x1.0000000000000p-1)))));
                if ((temp > ((f32)(0))))
                    {
                        if ((pp_ld_s32(((m + 1556 /*Model2056.road*/) + (u32)(1) * 4u)) == 8))
                            pp_st_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(2) * 12u) + (u32)(2) * 4u), ((f32)(0)));
                        else
                            {
                                (blend = (f32)(pp_ld_f32((pp_ld_u32((m + 4 /*Model2056.parameters*/)) + 0 /*Parameters.rear_force_blend*/))));
                                pp_st_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(2) * 12u) + (u32)(2) * 4u), ((pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(2) * 12u) + (u32)(2) * 4u)) * blend) + (temp * ((((f32)(0x1.0000000000000p+0)) - blend)))));
                            }
                        if ((pp_ld_s32(((m + 1556 /*Model2056.road*/) + (u32)(0) * 4u)) == 8))
                            pp_st_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(3) * 12u) + (u32)(2) * 4u), ((f32)(0)));
                        else
                            {
                                (blend = (f32)(pp_ld_f32((pp_ld_u32((m + 4 /*Model2056.parameters*/)) + 0 /*Parameters.rear_force_blend*/))));
                                pp_st_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(3) * 12u) + (u32)(2) * 4u), ((pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(3) * 12u) + (u32)(2) * 4u)) * blend) + (temp * ((((f32)(0x1.0000000000000p+0)) - blend)))));
                            }
                    }
            }
        {
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u), (pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(0) * 12u) + (u32)(0) * 4u)) + pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(1) * 12u) + (u32)(0) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u), (pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(0) * 12u) + (u32)(1) * 4u)) + pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(1) * 12u) + (u32)(1) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u), (pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(0) * 12u) + (u32)(2) * 4u)) + pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(1) * 12u) + (u32)(2) * 4u))));
        }
        ;
        {
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u), (pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(2) * 12u) + (u32)(0) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u), (pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(2) * 12u) + (u32)(1) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u), (pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(2) * 12u) + (u32)(2) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u))));
        }
        ;
        {
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u), (pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(3) * 12u) + (u32)(0) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u), (pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(3) * 12u) + (u32)(1) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u), (pp_ld_f32((((m + 100 /*Model2056.tire_force*/) + (u32)(3) * 12u) + (u32)(2) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u))));
        }
        ;
        pp_st_f32(((m + 724 /*Model2056.world_gravity*/) + (u32)(1) * 4u), ((pp_ld_f32((m + 1472 /*Model2056.mass*/)) * pp_ld_f32(0x80142764u)) * ((f32)((-0x1.0000000000000p+0)))));
        if ((((s32)(pp_ld_s16((m + 1016 /*Model2056.gear*/)))) && (pp_ld_f32(((m + 560 /*Model2056.position*/) + (u32)(0) * 4u)) <= pp_ld_f32(((m + 572 /*Model2056.previous_position*/) + (u32)(0) * 4u)))))
            {
                if ((((s32)(pp_ld_s8((m + 1996 /*Model2056.mode*/)))) == 2))
                    (row = (s32)((((s32)(pp_ld_s16((m + 1990 /*Model2056.player*/)))) + 1)));
                else
                    (row = (s32)(0));
                ({ u32 _t1 = ((m + 724 /*Model2056.world_gravity*/) + (u32)(1) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(pp_ld_f32((0x80114178u + (u32)(pp_ld_s8(((0x8011128Cu + (u32)(row) * 13u) + (u32)(pp_ld_u8((m + 8 /*Model2056.car_type*/))) * 1u))) * 4u))))); });
            }
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((m + 724 /*Model2056.world_gravity*/))), pp_ai((u32)((m + 520 /*Model2056.gravity*/))), pp_ai((u32)((m + 748 /*Model2056.basis*/))));
        {
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u), (pp_ld_f32(((m + 520 /*Model2056.gravity*/) + (u32)(0) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u), (pp_ld_f32(((m + 520 /*Model2056.gravity*/) + (u32)(1) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u), (pp_ld_f32(((m + 520 /*Model2056.gravity*/) + (u32)(2) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u))));
        }
        ;
        {
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u), (pp_ld_f32(((m + 88 /*Model2056.drag*/) + (u32)(0) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u), (pp_ld_f32(((m + 88 /*Model2056.drag*/) + (u32)(1) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u), (pp_ld_f32(((m + 88 /*Model2056.drag*/) + (u32)(2) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u))));
        }
        ;
        {
            pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32((((m + 196 /*Model2056.body_force*/) + (u32)(0) * 12u) + (u32)(0) * 4u)) + pp_ld_f32((((m + 196 /*Model2056.body_force*/) + (u32)(1) * 12u) + (u32)(0) * 4u))));
            pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32((((m + 196 /*Model2056.body_force*/) + (u32)(0) * 12u) + (u32)(1) * 4u)) + pp_ld_f32((((m + 196 /*Model2056.body_force*/) + (u32)(1) * 12u) + (u32)(1) * 4u))));
            pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32((((m + 196 /*Model2056.body_force*/) + (u32)(0) * 12u) + (u32)(2) * 4u)) + pp_ld_f32((((m + 196 /*Model2056.body_force*/) + (u32)(1) * 12u) + (u32)(2) * 4u))));
        }
        ;
        {
            pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32((((m + 196 /*Model2056.body_force*/) + (u32)(2) * 12u) + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))));
            pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32((((m + 196 /*Model2056.body_force*/) + (u32)(2) * 12u) + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))));
            pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32((((m + 196 /*Model2056.body_force*/) + (u32)(2) * 12u) + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))));
        }
        ;
        {
            pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32((((m + 196 /*Model2056.body_force*/) + (u32)(3) * 12u) + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))));
            pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32((((m + 196 /*Model2056.body_force*/) + (u32)(3) * 12u) + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))));
            pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32((((m + 196 /*Model2056.body_force*/) + (u32)(3) * 12u) + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))));
        }
        ;
        {
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u))));
        }
        ;
        pp_st_f32((m + 1616 /*Model2056.contact_magnitude*/), pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((_fp + 0)))));
        {
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u), (pp_ld_f32(((m + 292 /*Model2056.center_force*/) + (u32)(0) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(0) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u), (pp_ld_f32(((m + 292 /*Model2056.center_force*/) + (u32)(1) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(1) * 4u))));
            pp_st_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u), (pp_ld_f32(((m + 292 /*Model2056.center_force*/) + (u32)(2) * 4u)) + pp_ld_f32(((m + 16 /*Model2056.force*/) + (u32)(2) * 4u))));
        }
        ;
    }
}

PPRet pp_thunk_func_800E1C30(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E1C30((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E1C30 = { "func_800E1C30", 0x800E1C30u, "i", 'v', 32, pp_thunk_func_800E1C30, 'g' };
