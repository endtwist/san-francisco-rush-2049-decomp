/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D1004
 *   ROM addr : 0x800D1004   size: 440 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D1004.c (byte-matched; lock src/blob/func_800D1004.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D1004.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D1004(u32 car);

/* func_800D1004 @ 0x800D1004: mechanically ported by port.py */
void pp_func_800D1004(u32 car)
{
    {
        pp_st_f32((car + 1004 /*Car.x1004*/), 0x0.0p+0f);
        pp_st_f32((car + 952 /*Car.x952*/), 0x0.0p+0f);
        pp_st_f32((car + 948 /*Car.x948*/), 0x0.0p+0f);
        pp_st_f32((car + 956 /*Car.x956*/), 0x1.9000000000000p+5f);
        pp_st_f32((car + 960 /*Car.x960*/), 0x1.9000000000000p+5f);
        pp_st_f32((car + 1588 /*Car.x1588*/), pp_ld_f32(0x80124160u));
        pp_st_f32((car + 984 /*Car.x984*/), 0x1.8000000000000p+1f);
        pp_st_f32((car + 1624 /*Car.x1624*/), 0x0.0p+0f);
        pp_st_f32((car + 1612 /*Car.x1612*/), pp_ld_f32(0x80124164u));
        pp_st_u8((car + 1602 /*Car.x1602*/), ((u8)(0)));
        pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(0) * 12u) + (u32)(2) * 4u), pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(0) * 12u) + (u32)(1) * 4u), pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(0) * 12u) + (u32)(0) * 4u), 0x0.0p+0f)));
        pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(1) * 12u) + (u32)(2) * 4u), pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(1) * 12u) + (u32)(1) * 4u), pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(1) * 12u) + (u32)(0) * 4u), 0x0.0p+0f)));
        pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(2) * 12u) + (u32)(2) * 4u), pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(2) * 12u) + (u32)(1) * 4u), pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(2) * 12u) + (u32)(0) * 4u), 0x0.0p+0f)));
        pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(3) * 12u) + (u32)(2) * 4u), pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(3) * 12u) + (u32)(1) * 4u), pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(3) * 12u) + (u32)(0) * 4u), 0x0.0p+0f)));
        pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(5) * 12u) + (u32)(2) * 4u), pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(5) * 12u) + (u32)(1) * 4u), pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(5) * 12u) + (u32)(0) * 4u), 0x0.0p+0f)));
        pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(4) * 12u) + (u32)(2) * 4u), pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(4) * 12u) + (u32)(1) * 4u), pp_st_f32((((car + 16 /*Car.vectors*/) + (u32)(4) * 12u) + (u32)(0) * 4u), 0x0.0p+0f)));
        pp_st_f32((car + 1032 /*Car.x1032*/), 0x0.0p+0f);
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(0x8011418Cu)), pp_ai((u32)((car + 748 /*Car.matrix*/))));
        if (pp_ld_s8(0x801427A1u))
            {
                f32 diagonal = (f32)(pp_ld_f32(0x80124168u));
                pp_st_f32(((car + 748 /*Car.matrix*/) + (u32)(0) * 4u), diagonal);
                pp_st_f32(((car + 748 /*Car.matrix*/) + (u32)(4) * 4u), diagonal);
                pp_st_f32(((car + 748 /*Car.matrix*/) + (u32)(8) * 4u), diagonal);
            }
        pp_call_v(0x800D0BA0u, "i", "track_info_display", 1, pp_ai((u32)(car)));
        pp_call_v(0x800CF374u, "i", "menu_control_settings", 1, pp_ai((u32)(car)));
        pp_call_v(0x800D0810u, "i", "func_800D0810", 1, pp_ai((u32)(car)));
        pp_st_u8((car + 1600 /*Car.x1600*/), ((u8)(0)));
        pp_st_s16(((0x80152818u + (u32)(pp_ld_s16((car + 1990 /*Car.index1990*/))) * 952u) + 902 /*Player952.x902*/), ((s16)(800)));
        pp_st_u8(((0x80152818u + (u32)(pp_ld_s16((car + 1990 /*Car.index1990*/))) * 952u) + 928 /*Player952.x928*/), ((u8)(0)));
        pp_st_u8(((0x80152818u + (u32)(pp_ld_s16((car + 1990 /*Car.index1990*/))) * 952u) + 930 /*Player952.x930*/), ((u8)(0)));
        pp_st_u32(((0x80152818u + (u32)(pp_ld_s16((car + 1990 /*Car.index1990*/))) * 952u) + 908 /*Player952.x908*/), ((u32)(0)));
        pp_st_f32(((0x80152818u + (u32)(pp_ld_s16((car + 1990 /*Car.index1990*/))) * 952u) + 944 /*Player952.x944*/), 0x0.0p+0f);
        pp_st_f32(((0x80152818u + (u32)(pp_ld_s16((car + 1990 /*Car.index1990*/))) * 952u) + 948 /*Player952.x948*/), 0x0.0p+0f);
        pp_st_u8(((0x80152818u + (u32)(pp_ld_s16((car + 1990 /*Car.index1990*/))) * 952u) + 856 /*Player952.x856*/), ((u8)(0)));
        pp_st_f32((car + 1616 /*Car.x1616*/), 0x0.0p+0f);
        pp_st_s16((car + 1628 /*Car.x1628*/), ((s16)(3)));
    }
}

PPRet pp_thunk_func_800D1004(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D1004((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D1004 = { "func_800D1004", 0x800D1004u, "i", 'v', 32, pp_thunk_func_800D1004, 'g' };
