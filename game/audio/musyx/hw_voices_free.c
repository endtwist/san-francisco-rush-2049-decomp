/*
 * hw_voices_free — MusyX hardware layer: frees the two frame command
 * buffers, the voice records and the work area through the free callback
 * (0x8003801C).
 *
 * ROM: 0x8001144C (116 bytes)
 * dc-direct: 0x8010FCC0=render/heap_free_locked_tail.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"

void pp_hw_voices_free(void);

void pp_hw_voices_free(void)
{
    mx_free(hw.sfd_buffer0);
    mx_free(hw.sfd_buffer1);
    mx_free(nat_map_n64(hw.voice_block));
    mx_free(hw.work_buffer);
}

PPRet pp_thunk_hw_voices_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_voices_free();
    return r;
}
const PPPortInfo pp_info_hw_voices_free = { "hw_voices_free", 0x8001144Cu, "", 'v', 32, pp_thunk_hw_voices_free, 'g' };
