/*
 * input_init_flag_get — runs the registered per-frame callbacks.
 *
 * If the callback table has not been initialised (s8 0x801147C4 is 0) it calls frame_callbacks_init, then calls
 * every nonzero entry of the callback pointer table 0x801551E8..0x80155210 (ten entries) in order.
 *
 * ROM: 0x800C9528 (104 bytes)
 */
#include "pp_rt.h"

void pp_input_init_flag_get(void);

void pp_input_init_flag_get(void)
{
    {
        u32 p;
        if (pp_ld_s8(0x801147C4u) == 0)
            {
                pp_call_v(0x800B73E4u, "", "frame_callbacks_init", 0);
            }
        p = 0x801551E8u;
        do
            {
                if (pp_ld_u32(p) != 0)
                    {
                        pp_call_v(pp_ld_u32(p), "", "indirect", 0);
                    }
                ({ u32 _o = p; p += 4u; _o; });
            }
        while (p != 0x80155210u);
    }
}

PPRet pp_thunk_input_init_flag_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_input_init_flag_get();
    return r;
}
const PPPortInfo pp_info_input_init_flag_get = { "input_init_flag_get", 0x800C9528u, "", 'v', 32, pp_thunk_input_init_flag_get, 'g' };
