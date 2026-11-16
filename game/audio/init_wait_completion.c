/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : init_wait_completion
 *   ROM addr : 0x800A4C54   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/init_wait_completion.c (byte-matched; lock src/blob/init_wait_completion.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/init_wait_completion.c (see docs/058). */
#include "pp_rt.h"

void pp_init_wait_completion(void);

/* init_wait_completion @ 0x800A4C54: mechanically ported by port.py */
void pp_init_wait_completion(void)
{
    {
        pp_call_v(0x800A4B6Cu, "", "wheel_params_set", 0);
        pp_call_v(0x80096238u, "i", "func_80096238", 1, pp_ai((u32)(pp_ld_s32(0x80151A6Cu))));
        ((s32)pp_call_i(0x80020274u, "", "func_80020274", 0));
        if ((((s32)pp_call_i(0x800202C4u, "", "func_800202c4", 0)) == 0))
            {
                do
                    {
                        pp_spin();   /* ROM: jal func_800202C4 / beq back until the audio thread idles every voice (docs/118) */
                    }
                while ((((s32)pp_call_i(0x800202C4u, "", "func_800202c4", 0)) == 0));
            }
    }
}

PPRet pp_thunk_init_wait_completion(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_init_wait_completion();
    return r;
}
const PPPortInfo pp_info_init_wait_completion = { "init_wait_completion", 0x800A4C54u, "", 'v', 32, pp_thunk_init_wait_completion, 'g' };
