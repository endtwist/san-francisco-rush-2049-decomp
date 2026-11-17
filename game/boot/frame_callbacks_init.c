/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : frame_callbacks_init
 *   ROM addr : 0x800B73E4   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_func_800B7438/group.c (byte-matched; lock src/blob/groups/codex_func_800B7438/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/boot/frame_callbacks_init.c (see docs/058). */
#include "pp_rt.h"

void pp_frame_callbacks_init(void);

/* frame_callbacks_init @ 0x800B73E4: mechanically ported by port.py */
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
