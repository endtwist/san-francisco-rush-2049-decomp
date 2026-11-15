/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B0580
 *   ROM addr : 0x800B0580   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800B0580.c (byte-matched; lock src/blob/func_800B0580.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B0580.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B0580(void);

/* func_800B0580 @ 0x800B0580: mechanically ported by port.py */
void pp_func_800B0580(void)
{
    {
        u32 n;
        while ((pp_ld_u32((0x80155220u + 16 /*Pool.head*/)) != ((u32)(0))))
            {
                (n = (u32)(pp_ld_u32((0x80155220u + 16 /*Pool.head*/))));
                pp_call_v(0x8008D0C0u, "i", "func_8008D0C0", 1, pp_ai((u32)(pp_ld_u32((n + 12 /*Node.data*/)))));
                pp_call_v(0x800AFA84u, "ii", "func_800AFA84", 2, pp_ai((u32)(0x80155220u)), pp_ai((u32)(n)));
            }
        {
            pp_st_u32((0x80155220u + 12 /*Pool.mem*/), ((u32)(0x80155B30u)));
            pp_st_s32((0x80155220u + 4 /*Pool.count*/), (100));
            pp_st_s32((0x80155220u + 8 /*Pool.size*/), (36));
            pp_st_u8((0x80155220u + 0 /*Pool.flag*/), ((u8)((1))));
        }
        ;
        pp_call_v(0x800B04D0u, "i", "pool_linked_list_init", 1, pp_ai((u32)(0x80155220u)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x80155290u)))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(2208)))));
    }
}

PPRet pp_thunk_func_800B0580(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B0580();
    return r;
}
const PPPortInfo pp_info_func_800B0580 = { "func_800B0580", 0x800B0580u, "", 'v', 32, pp_thunk_func_800B0580, 'g' };
