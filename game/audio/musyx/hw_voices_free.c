/*
 * hw_voices_free — MusyX hardware layer: frees the two frame command
 * buffers, the voice records and the work area through the free callback
 * (0x8003801C).
 *
 * ROM: 0x8001144C (116 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hw_voices_free(void);

void pp_hw_voices_free(void)
{
    {
        pp_call_v(LD(g_hw.free_fn), "i", "indirect", 1, pp_ai(LD(g_hw.sfd_buffer0)));
        pp_call_v(LD(g_hw.free_fn), "i", "indirect", 1, pp_ai(LD(g_hw.sfd_buffer1)));
        pp_call_v(LD(g_hw.free_fn), "i", "indirect", 1, pp_ai(LD(g_hw.voice_block)));
        pp_call_v(LD(g_hw.free_fn), "i", "indirect", 1, pp_ai(LD(g_hw.work_buffer)));
    }
}

PPRet pp_thunk_hw_voices_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_voices_free();
    return r;
}
const PPPortInfo pp_info_hw_voices_free = { "hw_voices_free", 0x8001144Cu, "", 'v', 32, pp_thunk_hw_voices_free, 'g' };
