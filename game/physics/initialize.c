/*
 * initialize — resets a car's dynamic state for a new run.
 *
 * Takes the car. Zeroes velocities, forces and several scalar fields, loads a
 * few constants from 0x80124160-0x80124168, builds the identity orientation at
 * car+748 (when the byte at 0x801427A1 is set the diagonal is scaled by the
 * constant at 0x80124168), then calls carsetup, init_road and init_collision.
 * Finally it resets fields of the car's race record (0x80152818 + slot*952: +902
 * is set to 800, the others to 0).
 *
 * ROM: 0x800D1004 (440 bytes)
 */
#include "pp_rt.h"

void pp_initialize(u32 car);

void pp_initialize(u32 car)
{
    {
        pp_st_f32(car + 1004 /*Car.x1004*/, 0.0f);
        pp_st_f32(car + 952 /*Car.x952*/, 0.0f);
        pp_st_f32(car + 948 /*Car.x948*/, 0.0f);
        pp_st_f32(car + 956 /*Car.x956*/, 5.0e1f);
        pp_st_f32(car + 960 /*Car.x960*/, 5.0e1f);
        pp_st_f32(car + 1588 /*Car.x1588*/, pp_ld_f32(0x80124160u));
        pp_st_f32(car + 984 /*Car.x984*/, 3.0f);
        pp_st_f32(car + 1624 /*Car.x1624*/, 0.0f);
        pp_st_f32(car + 1612 /*Car.x1612*/, pp_ld_f32(0x80124164u));
        pp_st_u8(car + 1602 /*Car.x1602*/, 0);
        pp_st_f32(car + 16 /*Car.vectors*/ + 0 * 12u + 2 * 4u, pp_st_f32(car + 16 /*Car.vectors*/ + 0 * 12u + 1 * 4u, pp_st_f32(car + 16 /*Car.vectors*/ + 0 * 12u + 0 * 4u, 0.0f)));
        pp_st_f32(car + 16 /*Car.vectors*/ + 1 * 12u + 2 * 4u, pp_st_f32(car + 16 /*Car.vectors*/ + 1 * 12u + 1 * 4u, pp_st_f32(car + 16 /*Car.vectors*/ + 1 * 12u + 0 * 4u, 0.0f)));
        pp_st_f32(car + 16 /*Car.vectors*/ + 2 * 12u + 2 * 4u, pp_st_f32(car + 16 /*Car.vectors*/ + 2 * 12u + 1 * 4u, pp_st_f32(car + 16 /*Car.vectors*/ + 2 * 12u + 0 * 4u, 0.0f)));
        pp_st_f32(car + 16 /*Car.vectors*/ + 3 * 12u + 2 * 4u, pp_st_f32(car + 16 /*Car.vectors*/ + 3 * 12u + 1 * 4u, pp_st_f32(car + 16 /*Car.vectors*/ + 3 * 12u + 0 * 4u, 0.0f)));
        pp_st_f32(car + 16 /*Car.vectors*/ + 5 * 12u + 2 * 4u, pp_st_f32(car + 16 /*Car.vectors*/ + 5 * 12u + 1 * 4u, pp_st_f32(car + 16 /*Car.vectors*/ + 5 * 12u + 0 * 4u, 0.0f)));
        pp_st_f32(car + 16 /*Car.vectors*/ + 4 * 12u + 2 * 4u, pp_st_f32(car + 16 /*Car.vectors*/ + 4 * 12u + 1 * 4u, pp_st_f32(car + 16 /*Car.vectors*/ + 4 * 12u + 0 * 4u, 0.0f)));
        pp_st_f32(car + 1032 /*Car.x1032*/, 0.0f);
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(0x8011418Cu), pp_ai(car + 748 /*Car.matrix*/));
        if (pp_ld_s8(0x801427A1u))
            {
                f32 diagonal = pp_ld_f32(0x80124168u);
                pp_st_f32(car + 748 /*Car.matrix*/ + 0 * 4u, diagonal);
                pp_st_f32(car + 748 /*Car.matrix*/ + 4 * 4u, diagonal);
                pp_st_f32(car + 748 /*Car.matrix*/ + 8 * 4u, diagonal);
            }
        pp_call_v(0x800D0BA0u, "i", "carsetup", 1, pp_ai(car));
        pp_call_v(0x800CF374u, "i", "init_road", 1, pp_ai(car));
        pp_call_v(0x800D0810u, "i", "init_collision", 1, pp_ai(car));
        pp_st_u8(car + 1600 /*Car.x1600*/, 0);
        pp_st_s16(0x80152818u + (u32)pp_ld_s16(car + 1990 /*Car.index1990*/) * 952u + 902 /*Player952.x902*/, 800);
        pp_st_u8(0x80152818u + (u32)pp_ld_s16(car + 1990 /*Car.index1990*/) * 952u + 928 /*Player952.x928*/, 0);
        pp_st_u8(0x80152818u + (u32)pp_ld_s16(car + 1990 /*Car.index1990*/) * 952u + 930 /*Player952.x930*/, 0);
        pp_st_u32(0x80152818u + (u32)pp_ld_s16(car + 1990 /*Car.index1990*/) * 952u + 908 /*Player952.x908*/, 0);
        pp_st_f32(0x80152818u + (u32)pp_ld_s16(car + 1990 /*Car.index1990*/) * 952u + 944 /*Player952.x944*/, 0.0f);
        pp_st_f32(0x80152818u + (u32)pp_ld_s16(car + 1990 /*Car.index1990*/) * 952u + 948 /*Player952.x948*/, 0.0f);
        pp_st_u8(0x80152818u + (u32)pp_ld_s16(car + 1990 /*Car.index1990*/) * 952u + 856 /*Player952.x856*/, 0);
        pp_st_f32(car + 1616 /*Car.x1616*/, 0.0f);
        pp_st_s16(car + 1628 /*Car.x1628*/, 3);
    }
}

PPRet pp_thunk_initialize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_initialize(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_initialize = { "initialize", 0x800D1004u, "i", 'v', 32, pp_thunk_initialize, 'g' };
