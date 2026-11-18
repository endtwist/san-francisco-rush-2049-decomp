/*
 * frame_callbacks_run — runs the registered per-frame callbacks.
 *
 * If the callback table has not been initialised (s8 0x801147C4 is 0) it calls frame_callbacks_init, then calls
 * every nonzero entry of the callback pointer table 0x801551E8..0x80155210 (ten entries) in order.
 *
 * ROM: 0x800C9528 (104 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_frame_callbacks_run(void);

void pp_frame_callbacks_run(void)
{
    {
        u32 p;
        if (LD(frame_callbacks.initialized) == 0)
            {
                frame_callbacks_init();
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

PPRet pp_thunk_frame_callbacks_run(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_frame_callbacks_run();
    return r;
}
const PPPortInfo pp_info_frame_callbacks_run = { "frame_callbacks_run", 0x800C9528u, "", 'v', 32, pp_thunk_frame_callbacks_run, 'g' };
