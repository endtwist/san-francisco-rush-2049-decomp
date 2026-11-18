/*
 * hw_ai_halt — MusyX hardware layer: sets the AI pause flag (0x80038291) so
 * the AI thread ignores further events.
 *
 * ROM: 0x80014D1C (20 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hw_ai_halt(void);

void pp_hw_ai_halt(void)
{
    {
        ST(g_hw.ai_paused, 1);
    }
}

PPRet pp_thunk_hw_ai_halt(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_ai_halt();
    return r;
}
const PPPortInfo pp_info_hw_ai_halt = { "hw_ai_halt", 0x80014D1Cu, "", 'v', 32, pp_thunk_hw_ai_halt, 'g' };
