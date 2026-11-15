/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F6928
 *   ROM addr : 0x800F6928   size: 400 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F6928.c (byte-matched; lock src/blob/func_800F6928.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F6928.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F6928(f32 value);

/* func_800F6928 @ 0x800F6928: mechanically ported by port.py */
void pp_func_800F6928(f32 value)
{
    {
        s32 i;
        f32 a;
        f32 b;
        f32 d;
        (i = (s32)(0));
        while (((value > pp_ld_f32(((0x80114750u + (u32)(i) * 8u) + 0 /*.x*/))) && (pp_ld_f32(((0x80114750u + (u32)(i) * 8u) + 0 /*.x*/)) < 0x1.f400000000000p+14f)))
            {
                (i++);
            }
        if ((i > 0))
            {
                (d = (f32)((pp_ld_f32(((0x80114750u + (u32)(i) * 8u) + 0 /*.x*/)) - pp_ld_f32(((0x80114750u + (u32)((i - 1)) * 8u) + 0 /*.x*/)))));
                (b = (f32)((pp_ld_f32(((0x80114750u + (u32)(i) * 8u) + 4 /*.y*/)) - pp_ld_f32(((0x80114750u + (u32)((i - 1)) * 8u) + 4 /*.y*/)))));
                (a = (f32)((value - pp_ld_f32(((0x80114750u + (u32)((i - 1)) * 8u) + 0 /*.x*/)))));
                (value = (f32)(((a * b) / d)));
                (value = (f32)((f32)value + (f32)(pp_ld_f32(((0x80114750u + (u32)((i - 1)) * 8u) + 4 /*.y*/)))));
            }
        pp_st_f32(0x80114744u, value);
        if ((value > 0x0.0p+0f))
            {
                ({ u32 _t1 = 0x80149B88u; pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) | (u32)(((u32)(16))))); });
                pp_call_v(0x8008A644u, "i", "func_8008A644", 1, pp_ai((u32)(pp_f2i_u16(value))));
            }
        else
            {
                ({ u32 _t2 = 0x80149B88u; pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) & (u32)(((u32)((~16)))))); });
            }
    }
}

PPRet pp_thunk_func_800F6928(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F6928((f32)a[0].v.f);
    return r;
}
const PPPortInfo pp_info_func_800F6928 = { "func_800F6928", 0x800F6928u, "f", 'v', 32, pp_thunk_func_800F6928, 'g' };
