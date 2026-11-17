/*
 * frame_callbacks_init — clears the table of per-frame callbacks on first use.
 *
 * When the byte at 0x801147C4 is 0 it sets it to 1 and zeroes the ten word slots at 0x801551E8.
 *
 * ROM: 0x800B73E4 (84 bytes)
 */
#include "pp_rt.h"

void pp_frame_callbacks_init(void);

/* frame_callbacks_init @ 0x800B73E4 */
void pp_frame_callbacks_init(void)
{
    {
        s32 i;
        if (pp_ld_s8(0x801147C4u) == 0)
            {
                pp_st_s8(0x801147C4u, 1);
                for (i = 0; i < 10; i++)
                    pp_st_s32(0x801551E8u + (u32)i * 4u, 0);
            }
    }
}

PPRet pp_thunk_frame_callbacks_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_frame_callbacks_init();
    return r;
}
const PPPortInfo pp_info_frame_callbacks_init = { "frame_callbacks_init", 0x800B73E4u, "", 'v', 32, pp_thunk_frame_callbacks_init, 'g' };
