/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800ADCE0
 *   ROM addr : 0x800ADCE0   size: 120 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/dot_run_decode/group.c (byte-matched; lock src/blob/groups/dot_run_decode/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800ADCE0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800ADCE0(u32 input, s32 count, u32 front, u32 marker);

/* func_800ADCE0 @ 0x800ADCE0: mechanically ported by port.py */
void pp_func_800ADCE0(u32 input, s32 count, u32 front, u32 marker)
{
    {
        u32 back = (u32)(((u32)(((u32)(front) + (u32)(count) * 2u)) - (u32)(1) * 2u));
        u32 value;
        s32 run;
        while ((count > 0))
            {
                (value = (u32)((((((u32)(pp_ld_u8((input + (u32)(0) * 1u)))) << 8)) + ((u32)(pp_ld_u8((input + (u32)(1) * 1u)))))));
                (input += (u32)(2) * 1u);
                (run = (s32)(((s32)((value >> 13)))));
                (value = (u32)((u32)value & (u32)(((u32)(8191)))));
                (count = (s32)(((count - run) - 1)));
                do
                    {
                        (run--);
                        if ((value == marker))
                            {
                                pp_st_u16(({ u32 _o = front; front += 2u; _o; }), ((u16)((value++))));
                            }
                        else
                            {
                                pp_st_u16(({ u32 _o = back; back -= 2u; _o; }), ((u16)((value++))));
                            }
                    }
                while ((run >= 0));
            }
    }
}

PPRet pp_thunk_func_800ADCE0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800ADCE0((u32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800ADCE0 = { "func_800ADCE0", 0x800ADCE0u, "iiii", 'v', 32, pp_thunk_func_800ADCE0, 'g' };
