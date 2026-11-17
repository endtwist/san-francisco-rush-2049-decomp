/*
 * results_order_build — builds the finishing order of the players for the results screen.
 *
 * First formats each of the four cars' times into digits (time_to_digits, the race time for finished cars). Then fills the 6-entry order table 0x80142DB4 with -1 and orders the cars by place (byte +238 of the
 * race records at 0x80152818): human players first at the end of the table, then the active remaining cars, from the last entry backwards.
 *
 * ROM: 0x80105B74 (564 bytes)
 */
#include "pp_rt.h"

s32 pp_results_order_build(s32 arg0);

s32 pp_results_order_build(s32 arg0)
{
    PP_FRAME(_fp, 16);
    {
        s32 k;
        s16 i;
        s16 j;
        s16 idx;
        s16 num;
        for (k = 0; k < 4; k++)
            {
                (s32)pp_call_i(0x800D2128u, "fii", "time_to_digits", 3, pp_af(pp_ld_s8(0x80152818u + (u32)k * 952u + 239 /*.finished*/) == 1 ? pp_ld_f32(0x80152818u + (u32)k * 952u + 240 /*.time*/) : pp_ld_f32(0x801543CCu)), pp_ai(0x801439D8u + (u32)k * 8u), pp_ai(102));
            }
        for (i = 0; i < 6; i++)
            {
                pp_st_s8(0x80142DB4u + (u32)i * 1u, -1);
            }
        num = pp_ld_s8(0x80152744u);
        for (i = 0; i < num; i++)
            {
                idx = 0;
                for (j = 0; j < num; j++)
                    {
                        idx = pp_ld_s16(0x8014A250u + (u32)j * 2056u + 1990 /*.slot*/);
                        if (i == pp_ld_s8(0x80152818u + (u32)idx * 952u + 238 /*.place*/))
                            {
                                break;
                            }
                    }
                pp_st_s16(_fp + 0 + (u32)i * 2u, idx);
            }
        i = 0;
        for (j = 0; j < pp_ld_s16(0x80153FD2u); j++)
            {
                pp_st_s8(0x80142DB4u + (u32)(num - j - 1) * 1u, (s8)pp_ld_u8(0x8014A118u + (u32)j * 76u + 0 /*.slot*/));
            }
        for (; i < num; i++)
            {
                idx = pp_ld_s16(_fp + 0 + (u32)i * 2u);
                if (pp_ld_s8(0x8014A250u + (u32)idx * 2056u + 1996 /*.active*/) == 1)
                    {
                        pp_st_s8(0x80142DB4u + (u32)(num - j++ - 1) * 1u, (s8)idx);
                    }
                if (j == num)
                    {
                        break;
                    }
            }
        pp_st_s16(0x80142D70u, 1);
        return 1;
    }
}

PPRet pp_thunk_results_order_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_results_order_build((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_results_order_build = { "results_order_build", 0x80105B74u, "i", 'i', 32, pp_thunk_results_order_build, 'g' };
