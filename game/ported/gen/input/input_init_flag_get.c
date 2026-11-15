/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : input_init_flag_get
 *   ROM addr : 0x800C9528   size: 104 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/input_init_flag_get.c (byte-matched; lock src/blob/input_init_flag_get.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/input_init_flag_get.c (see docs/058). */
#include "pp_rt.h"

void pp_input_init_flag_get(void);

/* input_init_flag_get @ 0x800C9528: mechanically ported by port.py */
void pp_input_init_flag_get(void)
{
    {
        u32 p;
        if ((((s32)(pp_ld_s8(0x801147C4u))) == 0))
            {
                pp_call_v(0x800B73E4u, "", "func_800B73E4", 0);
            }
        (p = (u32)(((u32)(0x801551E8u))));
        do
            {
                if ((pp_ld_u32(p) != ((u32)(0))))
                    {
                        pp_call_v((u32)(pp_ld_u32(p)), "", "indirect", 0);
                    }
                ({ u32 _o = p; p += 4u; _o; });
            }
        while ((p != ((u32)(0x80155210u))));
    }
}

PPRet pp_thunk_input_init_flag_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_input_init_flag_get();
    return r;
}
const PPPortInfo pp_info_input_init_flag_get = { "input_init_flag_get", 0x800C9528u, "", 'v', 32, pp_thunk_input_init_flag_get, 'g' };
