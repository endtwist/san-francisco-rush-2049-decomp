/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E32CC
 *   ROM addr : 0x800E32CC   size: 356 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E32CC.c (byte-matched; lock src/blob/func_800E32CC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E32CC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E32CC(u32 m);

/* func_800E32CC @ 0x800E32CC: mechanically ported by port.py */
void pp_func_800E32CC(u32 m)
{
    {
        f32 rearload;
        if (pp_ld_s8((m + 10 /*Model2056.autotrans*/)))
            pp_call_v(0x800E31D4u, "i", "func_800E31D4", 1, pp_ai((u32)(m)));
        pp_call_v(0x800E2F00u, "i", "func_800E2F00", 1, pp_ai((u32)(m)));
        pp_call_v(0x800E2C70u, "i", "func_800E2C70", 1, pp_ai((u32)(m)));
        pp_st_f32((m + 1052 /*Model2056.dwangvel*/), (((pp_ld_f32((((m + 1072 /*Model2056.tires*/) + (u32)(2) * 92u) + 72 /*Tire92.angvel*/)) + pp_ld_f32((((m + 1072 /*Model2056.tires*/) + (u32)(3) * 92u) + 72 /*Tire92.angvel*/)))) * ((f32)(0x1.0000000000000p-1))));
        pp_call_v(0x800E2AC4u, "i", "func_800E2AC4", 1, pp_ai((u32)(m)));
        (rearload = (f32)((pp_ld_f32((((m + 100 /*Model2056.tireforce*/) + (u32)(2) * 12u) + (u32)(1) * 4u)) + pp_ld_f32((((m + 100 /*Model2056.tireforce*/) + (u32)(3) * 12u) + (u32)(1) * 4u)))));
        if (((!pp_ld_s8((m + 1448 /*Model2056.magicdif*/))) || (rearload < ((f32)(500)))))
            {
                ({ u32 _t1 = ((m + 948 /*Model2056.torque*/) + (u32)(2) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)((pp_ld_f32((m + 1040 /*Model2056.dwtorque*/)) * ((f32)(0x1.0000000000000p-1)))))); });
                ({ u32 _t2 = ((m + 948 /*Model2056.torque*/) + (u32)(3) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)((pp_ld_f32((m + 1040 /*Model2056.dwtorque*/)) * ((f32)(0x1.0000000000000p-1)))))); });
            }
        else
            if ((pp_ld_f32((((m + 100 /*Model2056.tireforce*/) + (u32)(2) * 12u) + (u32)(1) * 4u)) <= ((f32)(0))))
                {
                    pp_st_f32(((m + 948 /*Model2056.torque*/) + (u32)(2) * 4u), ((f32)(0)));
                    ({ u32 _t3 = ((m + 948 /*Model2056.torque*/) + (u32)(3) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(pp_ld_f32((m + 1040 /*Model2056.dwtorque*/))))); });
                }
            else
                if ((pp_ld_f32((((m + 100 /*Model2056.tireforce*/) + (u32)(3) * 12u) + (u32)(1) * 4u)) <= ((f32)(0))))
                    {
                        pp_st_f32(((m + 948 /*Model2056.torque*/) + (u32)(3) * 4u), ((f32)(0)));
                        ({ u32 _t4 = ((m + 948 /*Model2056.torque*/) + (u32)(2) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) + (f32)(pp_ld_f32((m + 1040 /*Model2056.dwtorque*/))))); });
                    }
                else
                    {
                        ({ u32 _t5 = ((m + 948 /*Model2056.torque*/) + (u32)(2) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) + (f32)((((pp_ld_f32((m + 1040 /*Model2056.dwtorque*/)) * pp_ld_f32((((m + 100 /*Model2056.tireforce*/) + (u32)(2) * 12u) + (u32)(1) * 4u)))) / rearload)))); });
                        ({ u32 _t6 = ((m + 948 /*Model2056.torque*/) + (u32)(3) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) + (f32)((((pp_ld_f32((m + 1040 /*Model2056.dwtorque*/)) * pp_ld_f32((((m + 100 /*Model2056.tireforce*/) + (u32)(3) * 12u) + (u32)(1) * 4u)))) / rearload)))); });
                    }
        pp_st_f32((((m + 1072 /*Model2056.tires*/) + (u32)(2) * 92u) + 20 /*Tire92.invmi*/), (pp_ld_f32((m + 1048 /*Model2056.efdwinvmi*/)) * ((f32)(2))));
        pp_st_f32((((m + 1072 /*Model2056.tires*/) + (u32)(3) * 92u) + 20 /*Tire92.invmi*/), (pp_ld_f32((m + 1048 /*Model2056.efdwinvmi*/)) * ((f32)(2))));
    }
}

PPRet pp_thunk_func_800E32CC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E32CC((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E32CC = { "func_800E32CC", 0x800E32CCu, "i", 'v', 32, pp_thunk_func_800E32CC, 'g' };
